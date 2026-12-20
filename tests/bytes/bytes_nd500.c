/*
 * bytes_nd500.c - are the bytes our compiler makes for the ND-500 the bytes the real
 * PLANC-500 G makes for the same source?
 *
 * For every probe named in tests/bytes/MATCH and tests/bytes/OPEN:
 *
 *   real   tests/bytes/golden/NAME.NRF - the object the real compiler wrote, as the oracle
 *          left it (tools/oracle/planc500-oracle.sh); never edited by hand. NAME.LIST
 *          beside it is the real compiler's code listing; it is only used to name the
 *          source line in a message.
 *   ours   planc NAME.PLNC -> assembly text -> nd500-as -> an a.out object
 *
 * Both objects are loaded, each alone, by the loader of ndlink (src/ndtools/ndlink/link.c): the
 * same code that links them into a domain. That gives for each side the program bytes and
 * the data bytes of the file's modules as they would lie in a domain that starts with
 * this file (program from byte 4 of segment 1, data from byte 4 of segment 1, LM 10962).
 * Then the two sides are compared: the data area, the program area, the start address and
 * the names the file defines for other files.
 *
 * HOW A BYTE IS COMPARED - and why that is exact
 *
 *   A byte that is not part of an address field: the two bytes must be equal.
 *
 *   An address field (four bytes the loader fills in). The two object formats write such
 *   a field differently - NRF as an APA, ADA, REF or DRF group, sometimes changed later
 *   by FMO + ADI; nd500-as as bytes plus a relocation record - so the bytes in the files
 *   cannot be compared. The loader tells this test where every field is and what kind of
 *   address it holds (link.h, ndl_watch_fields), and the fields are compared by WHAT THEY
 *   POINT AT:
 *
 *     kind PROGRAM   the offset in the program area of this file. Taken from the loaded
 *                    bytes, minus the address the area was loaded at. Both sides are
 *                    loaded at the same address, so equal offsets are equal targets.
 *     kind DATA      the same for the data area.
 *     kind SYMBOL    a symbol the file itself defines is turned into PROGRAM or DATA and
 *                    its offset (the loader has its value); a symbol that lies outside
 *                    the file is compared by NAME and by the number added to it. Our
 *                    object writes the library routine #X as "ndlib_X" (nd500-as reads
 *                    # as a comment); the loader gives both as "#X".
 *
 *   Two fields are the same when they start at the same offset, have the same length,
 *   the same kind and the same target. A field on one side where the other has plain
 *   bytes is a difference, even if the loaded bytes happen to be equal: the program
 *   would break as soon as it is loaded at another address.
 *
 *   That is exact because a domain is nothing but these bytes with the load addresses
 *   added to the fields: two files that pass give the same domain bytes wherever they
 *   are loaded and whatever the outside symbols turn out to be.
 *
 *   Length. The two areas must have the same length, to the byte. nd500-as rounds the
 *   text and the data of an object up to an even number of bytes; our object says where
 *   each really ends and the loader takes that length (src/ndtools/ndlink/link.c,
 *   AOUT_TEXT_END_SYMBOL), so no byte is allowed for here.
 *
 * WHY THIS IS ALSO THE COMPARISON OF THE FINAL DOMAIN FILE
 *
 *   A domain is header + program segment + data segment + link information. ndlink fed
 *   with the REAL compiler's object writes the real domain file byte for byte, the link
 *   information too: the test ndlink_oracle (src/ndtools/ndlink/tests/test_oracle.c) links every
 *   real object of tests/bytes/golden that has a real domain and compares the WHOLE file
 *   with the real one, kept packed in tests/ndlink/whole (205 probes). The loader used
 *   here is that same code. So with the same library files after it:
 *     program segment   our bytes are the real ones exactly when the program areas match
 *                       here (the library modules follow at the same address, because
 *                       the lengths match, and the fields point at the same things);
 *     data segment      the same with the data areas;
 *     header            holds the two sizes, the start address and the trap area address,
 *                       all of which follow from the lengths and the start address
 *                       compared here;
 *     link information  the real linker's for the real object (ndlink_oracle). For OUR
 *                       object the names, values and the size of the list follow from
 *                       the exported names compared here; one bit field per entry and the
 *                       bytes behind the list follow from the ORDER of references and
 *                       definitions in the object, which is not compared (BUGS.md N18).
 *   A probe that matches here therefore gives the real domain in all regions but, as far
 *   as N18 goes, the link information.
 *
 * THE TWO LISTS
 *
 *   tests/bytes/MATCH   probes that must match. One that does not: the test FAILS.
 *   tests/bytes/OPEN    probes that do not match yet, each with its causes as BUGS.md
 *                       numbers. One that matches: the test FAILS until the line is moved
 *                       to MATCH - so the list cannot go stale. An open probe is never
 *                       counted as passed. Every number a line cites ("BUGS.md C8", any
 *                       letter) is looked up in BUGS.md; a line that cites none, or one
 *                       that has no entry there, FAILS (cause_is_written_up below).
 *
 *   There is no count of differences that is allowed. A probe matches completely or it
 *   is open. A probe that is open because of a WRITTEN difference - one that is kept on
 *   purpose - states the exact places in its line ("[places: ...]") and is then held to
 *   them, byte for byte: see "the exact places of a written difference" below. It is
 *   printed as "written" and counted with the open ones, never as passed.
 *
 * WHAT IT NEEDS
 *
 *   The nd500-as assembler, on the PATH or named by ND500_AS. Without it the test prints
 *   NOT RUN and exits with 77, which ctest shows as "Skipped"; nothing counts as passed.
 *   nd500-dis (on the PATH or named by ND500_DIS) is used to print the instructions at a
 *   difference; without it the message says so and shows the bytes only.
 *
 *   BYTES_DETAIL=all, or the name of one probe, prints the full report for open probes
 *   too (for a failed probe it is always printed).
 *
 * Exit status: 0 nothing failed, 1 something failed, 77 not run.
 */
#ifndef _WIN32
/* strict C99 hides fork and setenv, which runcmd.h needs */
#define _POSIX_C_SOURCE 200809L
#endif

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "link.h"
#include "nrf.h"
#include "runcmd.h"
#include "nd500objs.h"

#define NOT_RUN 77

/* The day $DATE gives (BUGS.md B6): every probe is compiled as if on 2026-01-02 12:00 UTC,
 * the day the real objects of probes with $DATE were made on (the emulator's clock fixed
 * with ND500X_PIN_CLOCK=1767355200; tests/oracle/pre/DT01). The same in domains_nd500.c
 * and lengths_nd500.c. */
#define PROBE_DATE "SOURCE_DATE_EPOCH=1767355200"

/* ------------------------------------------------------------------------------------ */
/* Small helpers                                                                         */
/* ------------------------------------------------------------------------------------ */

/* A whole file. Returns the bytes with a closing zero (to be freed), or NULL. */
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

static int write_file(const char *path, const uint8_t *bytes, size_t len)
{
    FILE *f = fopen(path, "wb");
    int ok;
    if (f == NULL)
    {
        return -1;
    }
    ok = fwrite(bytes, 1, len, f) == len;
    if (fclose(f) != 0)
    {
        ok = 0;
    }
    return ok ? 0 : -1;
}

/* ------------------------------------------------------------------------------------ */
/* One side: an object, loaded                                                           */
/* ------------------------------------------------------------------------------------ */

/* What an address field points at, in a form that can be compared between the sides. */
typedef struct
{
    char area;       /* 'P' or 'D': the area the FIELD lies in                       */
    uint32_t offset; /* its offset in that area, counted from the start of the file's
                             own bytes (the load address taken off)                       */
    unsigned nbytes;
    char target;    /* 'P' / 'D': an offset in this file's program / data area;
                             'S': a symbol outside the file                               */
    uint32_t value; /* 'P', 'D': the offset. 'S': the number added to the symbol    */
    char name[260]; /* 'S': the name                                                */
    int raw_kind;   /* NDL_FIELD_... as the loader gave it                          */
} field;

typedef struct
{
    char name[260];
    char area; /* 'P' or 'D' */
    uint32_t offset;
} global;

typedef struct
{
    ndl_linker *linker;
    uint8_t *prog; /* copies of the file's own bytes: the program area */
    uint8_t *data; /* and the data area */
    uint32_t prog_len;
    uint32_t data_len;
    uint32_t prog_base; /* the addresses they were loaded at */
    uint32_t data_base;
    field *fields;
    size_t nfields;
    size_t capfields;
    global *globals;
    size_t nglobals;
    int has_start;
    uint32_t start; /* offset of the main start address in the program area */
    int broken;     /* out of memory while noting fields                    */
} side;

static void note(void *ctx, const ndl_field *f)
{
    side *s = (side *)ctx;
    field *x;
    if (s->nfields == s->capfields)
    {
        size_t want = s->capfields ? s->capfields * 2 : 256;
        field *nf = (field *)realloc(s->fields, want * sizeof *nf);
        if (nf == NULL)
        {
            s->broken = 1;
            return;
        }
        s->fields = nf;
        s->capfields = want;
    }
    x = &s->fields[s->nfields++];
    memset(x, 0, sizeof *x);
    x->area = f->area;
    x->offset = f->offset; /* still an offset in the segment; fixed in finish() */
    x->nbytes = f->nbytes;
    x->raw_kind = f->kind;
    x->value = f->addend;
    if (f->kind == NDL_FIELD_SYMBOL)
    {
        unsigned n = f->name_len < sizeof x->name - 1 ? f->name_len : (unsigned)sizeof x->name - 1;
        memcpy(x->name, f->name, n);
        x->name[n] = 0;
    }
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* The fields of a loaded side: what each points at. Returns 0, or -1 with a message printed. */
static int resolve_fields(side *s, const char *who)
{
    size_t i;
    for (i = 0; i < s->nfields; i++)
    {
        field *x = &s->fields[i];
        const uint8_t *area = x->area == 'P' ? s->prog : s->data;
        uint32_t base = x->area == 'P' ? s->prog_base : s->data_base;
        uint32_t alen = x->area == 'P' ? s->prog_len : s->data_len;

        x->offset -= NDL_OFFSET_OF(base);
        if (x->raw_kind == NDL_FIELD_PROGRAM || x->raw_kind == NDL_FIELD_DATA)
        {
            if (x->nbytes != 4 || x->offset + 4 > alen)
            {
                printf("    %s object: an address field at %c %" PRIo64 "B lies outside its area\n",
                       who, x->area, (uint64_t)x->offset);
                return -1;
            }
            x->target = x->raw_kind == NDL_FIELD_PROGRAM ? 'P' : 'D';
            x->value = be32(area + x->offset) - (x->target == 'P' ? s->prog_base : s->data_base);
        }
        else
        {
            /* a symbol: one the file defines itself is an address inside the file */
            size_t k;
            const uint8_t *nm;
            unsigned nl;
            int defined;
            int is_data;
            uint32_t value;
            x->target = 'S';
            for (k = 0; ndl_symbol_at(s->linker, k, &nm, &nl, &defined, &is_data, &value); k++)
            {
                if (!defined || nl != strlen(x->name) || memcmp(nm, x->name, nl) != 0)
                {
                    continue;
                }
                x->target = is_data ? 'D' : 'P';
                x->value = value + x->value - (is_data ? s->data_base : s->prog_base);
                x->name[0] = 0;
                break;
            }
        }
    }
    return 0;
}

/* The names the file defines, and the start address. Returns 0, or -1 when out of memory. */
static int collect_globals(side *s)
{
    size_t k;
    size_t n = 0;
    const uint8_t *nm;
    unsigned nl;
    int defined;
    int is_data;
    uint32_t value;
    for (k = 0; ndl_symbol_at(s->linker, k, &nm, &nl, &defined, &is_data, &value); k++)
    {
        n += defined ? 1u : 0u;
    }
    s->globals = (global *)calloc(n + 1, sizeof *s->globals);
    if (s->globals == NULL)
    {
        return -1;
    }
    for (k = 0; ndl_symbol_at(s->linker, k, &nm, &nl, &defined, &is_data, &value); k++)
    {
        global *g;
        if (!defined)
        {
            continue;
        }
        g = &s->globals[s->nglobals++];
        if (nl > sizeof g->name - 1)
        {
            nl = (unsigned)sizeof g->name - 1;
        }
        memcpy(g->name, nm, nl);
        g->area = is_data ? 'D' : 'P';
        g->offset = value - (is_data ? s->data_base : s->prog_base);
    }
    s->has_start = ndl_start_address(s->linker, &value);
    if (s->has_start)
    {
        s->start = value - s->prog_base;
    }
    return 0;
}

/* Load the object files of one side, in the order given, into one loader and nothing else:
 * the real compiler's one object, or our objects, one per module (tests/common/nd500objs.h).
 * The loader moves the data address up to a whole word before each of our objects, as the
 * real linker does before each module of the real object (NDL_DATA_ALIGNMENT), so the two
 * sides lie alike. Returns 0, or -1 with a message printed. */
static int load_side(side *s, const char *const *paths, unsigned npaths, const char *who)
{
    size_t len = 0;
    size_t i;
    uint8_t *buf = NULL;
    ndl_domain seg;
    unsigned k;

    memset(s, 0, sizeof *s);
    s->linker = ndl_create(NULL, NULL);
    if (s->linker == NULL)
    {
        return -1;
    }
    s->prog_base = ndl_program_address(s->linker);
    s->data_base = ndl_data_address(s->linker);
    ndl_watch_fields(s->linker, note, s);
    for (k = 0; k < npaths; k++)
    {
        int rc;
        buf = read_file(paths[k], &len);
        if (buf == NULL)
        {
            printf("    cannot read %s\n", paths[k]);
            return -1;
        }
        /* An nd500-as object starts with its magic number; anything else is NRF. Our
         * objects count as PLANC, as the real compiler's modules say of themselves in BEG. */
        if (len >= 4 && buf[0] == 0 && buf[1] == 0 && buf[2] == 1 && buf[3] == 9)
        {
            rc = ndl_load_aout(s->linker, who, buf, len, NRF_LANG_PLANC);
        }
        else
        {
            rc = ndl_load(s->linker, who, buf, len, NDL_LOAD);
        }
        if (rc != 0 || s->broken)
        {
            printf("    the loader refused the %s object %s: %s\n", who, paths[k],
                   s->broken ? "out of memory" : ndl_error(s->linker));
            free(buf);
            return -1;
        }
        if (k + 1 < npaths)
        {
            free(buf); /* the loader keeps no pointer into the file after a load */
            buf = NULL;
        }
    }
    ndl_segments(s->linker, &seg);
    s->prog_len = ndl_program_address(s->linker) - s->prog_base;
    s->data_len = ndl_data_address(s->linker) - s->data_base;
    s->prog = (uint8_t *)calloc(1, s->prog_len + 8);
    s->data = (uint8_t *)calloc(1, s->data_len + 8);
    if (s->prog == NULL || s->data == NULL)
    {
        free(buf);
        return -1;
    }
    /* bytes never loaded are zero in the loader's segments, and stay zero here */
    for (i = 0; i < s->prog_len; i++)
    {
        if (NDL_OFFSET_OF(s->prog_base) + i < seg.program_size)
        {
            s->prog[i] = seg.program[NDL_OFFSET_OF(s->prog_base) + i];
        }
    }
    for (i = 0; i < s->data_len; i++)
    {
        if (NDL_OFFSET_OF(s->data_base) + i < seg.data_size)
        {
            s->data[i] = seg.data[NDL_OFFSET_OF(s->data_base) + i];
        }
    }

    if (resolve_fields(s, who) != 0 || collect_globals(s) != 0)
    {
        free(buf);
        return -1;
    }
    free(buf); /* the loader keeps no pointer into the file after a load */
    return 0;
}

static void free_side(side *s)
{
    if (s->linker)
    {
        ndl_destroy(s->linker);
    }
    free(s->prog);
    free(s->data);
    free(s->fields);
    free(s->globals);
    memset(s, 0, sizeof *s);
}

static const field *field_at(const side *s, char area, uint32_t offset)
{
    size_t i;
    /* the last one noted counts: a place may be loaded twice (NRF goes back with FMO) */
    for (i = s->nfields; i-- > 0;)
    {
        if (s->fields[i].area == area && s->fields[i].offset == offset)
        {
            return &s->fields[i];
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------------------------ */
/* The real compiler's listing: which source line a place belongs to                     */
/* ------------------------------------------------------------------------------------ */

typedef struct
{
    char area;       /* 'P' or 'D' */
    uint32_t offset; /* in the area of the whole file */
    int line;
} list_place;

typedef struct
{
    char *text; /* the listing */
    list_place *places;
    size_t nplaces;
    char **source; /* source[n] = text of source line n, or NULL */
    int nsource;
} listing;

/*
 * The listing has two kinds of line (docs/be-nd500/code-patterns.md section 0):
 *
 *     "     5            p =: g"                       source line 5
 *     "                   5    6B: (LDI,2) W MOVE ..." an NRF group that belongs to
 *                                                      source line 5, loaded at 6B
 *
 * THE FORMAT, FIELD BY FIELD. Both kinds of line start with the source line number as a
 * decimal number (blanks in front). A source line then has its text; a group line has a
 * second number, the load address in OCTAL with a "B" behind it (the manual's way to write
 * octal), then ": ", then an optional ". " and the group as the linker's own LIST shows it:
 * "(" and the three-letter NRF control name (nrf.h, enum nrf_control: BEG, PMO, DMO, FMO,
 * END, LDI, LDN ...) and its numeric field. The lines have CR LF ends. It is no format
 * the linker reads; it is the compiler's listing, which only tells this test which source
 * line a place belongs to. NDInsight has no document for it (docs/ndlink/measurements.md
 * section 17.1: none for listings).
 *
 * The address is the one of the mode the object is in: (PMO program, (DMO data, and after
 * (FMO a place that is being patched, which is not a new place. Each module counts its
 * addresses from 0 again ((BEG); the modules of a file follow each other in the areas,
 * the data of each starting on a multiple of four (link.h, NDL_DATA_ALIGNMENT).
 */
static void read_listing(listing *L, const char *path)
{
    size_t len = 0;
    size_t cap = 0;
    char *p;
    char *text = (char *)read_file(path, &len);
    char mode = 'D';
    uint32_t base_p = 0;
    uint32_t base_d = 0;
    uint32_t last_p = 0;
    uint32_t last_d = 0;
    int modules = 0;

    memset(L, 0, sizeof *L);
    if (text == NULL)
    {
        return;
    }
    L->text = text;
    L->nsource = 0;
    for (p = text; *p;)
    {
        char *eol = strchr(p, '\n');
        char *q = p;
        char *digits;
        int64_t first;
        if (eol)
        {
            *eol = 0;
            if (eol > p && eol[-1] == '\r') /* the listing has CR LF line ends */
            {
                eol[-1] = 0;
            }
        }
        while (*q == ' ')
        {
            q++;
        }
        digits = q;
        first = (int64_t)strtol(q, &q, 10);
        if (q != digits && (*q == ' ' || *q == 0))
        {
            char *r = q;
            char *addr;
            uint64_t a;
            while (*r == ' ')
            {
                r++;
            }
            addr = r;
            a = (uint64_t)strtoul(r, &r, 8);
            if (r != addr && r[0] == 'B' && r[1] == ':' && r[2] == ' ')
            {
                /* a group line */
                const char *g = r + 3;
                if (strncmp(g, ". ", 2) == 0)
                {
                    g += 2;
                }
                if (strncmp(g, "(BEG", 4) == 0)
                {
                    if (modules++ > 0)
                    {
                        base_p += last_p;
                        base_d = (base_d + last_d + (NDL_DATA_ALIGNMENT - 1u)) &
                                 ~(uint32_t)(NDL_DATA_ALIGNMENT - 1u); /* up to a multiple of 4 */
                    }
                    last_p = last_d = 0;
                    mode = 'P';
                }
                else
                {
                    if (mode == 'P')
                    {
                        last_p = (uint32_t)a;
                    }
                    else if (mode == 'D')
                    {
                        last_d = (uint32_t)a;
                    }
                    if (mode != 'F' && strncmp(g, "(PMO", 4) != 0 && strncmp(g, "(DMO", 4) != 0 &&
                        strncmp(g, "(FMO", 4) != 0 && strncmp(g, "(END", 4) != 0)
                    {
                        if (L->nplaces == cap)
                        {
                            list_place *grown;

                            cap = cap ? cap * 2 : 256;
                            grown = (list_place *)realloc(L->places, cap * sizeof *L->places);
                            if (grown == NULL)
                            {
                                free(L->places);
                                L->places = NULL;
                                L->nplaces = 0;
                                return;
                            }
                            L->places = grown;
                        }
                        L->places[L->nplaces].area = mode;
                        L->places[L->nplaces].offset =
                            (mode == 'P' ? base_p : base_d) + (uint32_t)a;
                        L->places[L->nplaces].line = (int)first;
                        L->nplaces++;
                    }
                    if (strncmp(g, "(PMO", 4) == 0)
                    {
                        mode = 'P';
                    }
                    else if (strncmp(g, "(DMO", 4) == 0)
                    {
                        mode = 'D';
                    }
                    else if (strncmp(g, "(FMO", 4) == 0)
                    {
                        mode = 'F';
                    }
                }
            }
            else if (first > 0 && first < 100000)
            {
                /* a source line */
                if (first >= L->nsource)
                {
                    int want = (int)first + 64;
                    int i;
                    char **ns = (char **)realloc(L->source, (size_t)want * sizeof *ns);
                    if (ns != NULL)
                    {
                        for (i = L->nsource; i < want; i++)
                        {
                            ns[i] = NULL;
                        }
                        L->source = ns;
                        L->nsource = want;
                    }
                }
                if (first < L->nsource)
                {
                    while (*q == ' ')
                    {
                        q++;
                    }
                    L->source[first] = q;
                }
            }
        }
        if (!eol)
        {
            break;
        }
        p = eol + 1;
    }
}

static void free_listing(listing *L)
{
    free(L->text);
    free(L->places);
    free(L->source);
    memset(L, 0, sizeof *L);
}

/* The source line the byte at `offset` of `area` belongs to, or 0. */
static int line_of(const listing *L, char area, uint32_t offset)
{
    size_t i;
    int line = 0;
    uint32_t best = 0;
    int have = 0;
    for (i = 0; i < L->nplaces; i++)
    {
        const list_place *pl = &L->places[i];
        if (pl->area != area || pl->offset > offset)
        {
            continue;
        }
        if (!have || pl->offset >= best)
        {
            best = pl->offset;
            line = pl->line;
            have = 1;
        }
    }
    return line;
}

/* ------------------------------------------------------------------------------------ */
/* Comparing                                                                             */
/* ------------------------------------------------------------------------------------ */

static const char *assembler;
static const char *disassembler;
static int have_dis;

typedef struct
{
    int differs;
    uint32_t offset;
    char why[760];
} verdict;

static void describe(const field *f, char *buf, size_t cap)
{
    if (f == NULL)
    {
        snprintf(buf, cap, "plain bytes");
    }
    else if (f->target == 'S')
    {
        snprintf(buf, cap, "address of %s+%" PRId64, f->name, (int64_t)(int32_t)f->value);
    }
    else
    {
        snprintf(buf, cap, "address of %s %" PRIo64 "B", f->target == 'P' ? "program" : "data",
                 (uint64_t)f->value);
    }
}

/* Compare one area (the rules are at the head of this file).
 * Stops at the FIRST place that differs and says where. It never counts differing
 * bytes: one instruction of another length moves everything after it, so a count says
 * nothing about how many instructions are wrong (measured on the first five probes,
 * 2026-10-12). Fix the first difference, run again. */
static void compare_area(const side *real, const side *ours, char area, verdict *v)
{
    const uint8_t *rb = area == 'P' ? real->prog : real->data;
    const uint8_t *ob = area == 'P' ? ours->prog : ours->data;
    uint32_t rl = area == 'P' ? real->prog_len : real->data_len;
    uint32_t ol = area == 'P' ? ours->prog_len : ours->data_len;
    uint32_t i;
    uint32_t n = rl < ol ? rl : ol;

    memset(v, 0, sizeof *v);
    for (i = 0; i < n;)
    {
        const field *rf = field_at(real, area, i);
        const field *of = field_at(ours, area, i);
        if (rf || of)
        {
            char a[300];
            char b[300];
            if (!rf || !of || rf->nbytes != of->nbytes || rf->target != of->target ||
                rf->value != of->value || strcmp(rf->name, of->name) != 0)
            {
                describe(rf, a, sizeof a);
                describe(of, b, sizeof b);
                v->differs = 1;
                v->offset = i;
                snprintf(v->why, sizeof v->why, "real: %s; ours: %s", a, b);
                return;
            }
            i += rf->nbytes;
            continue;
        }
        if (rb[i] != ob[i])
        {
            v->differs = 1;
            v->offset = i;
            snprintf(v->why, sizeof v->why, "real: byte %02X; ours: byte %02X", rb[i], ob[i]);
            return;
        }
        i++;
    }
    if (rl == ol)
    {
        return;
    }
    v->differs = 1;
    v->offset = n;
    snprintf(v->why, sizeof v->why,
             "real: the area is %" PRIu64 " bytes long; ours: %" PRIu64 " bytes", (uint64_t)rl,
             (uint64_t)ol);
}

/* The start address and the names defined for other files. */
static void compare_names(const side *real, const side *ours, verdict *v)
{
    size_t i;
    size_t k;
    memset(v, 0, sizeof *v);
    if (real->has_start != ours->has_start || (real->has_start && real->start != ours->start))
    {
        v->differs = 1;
        snprintf(v->why, sizeof v->why,
                 "main start address - real: %s %" PRIo64 "B; ours: %s %" PRIo64 "B",
                 real->has_start ? "program" : "none", (uint64_t)real->start,
                 ours->has_start ? "program" : "none", (uint64_t)ours->start);
        return;
    }
    for (i = 0; i < real->nglobals; i++)
    {
        const global *g = &real->globals[i];
        for (k = 0; k < ours->nglobals; k++)
        {
            if (strcmp(ours->globals[k].name, g->name) == 0)
            {
                break;
            }
        }
        if (k == ours->nglobals || ours->globals[k].area != g->area ||
            ours->globals[k].offset != g->offset)
        {
            v->differs = 1;
            if (k == ours->nglobals)
            {
                snprintf(v->why, sizeof v->why,
                         "the real object defines %s (%c %" PRIo64 "B); ours "
                         "does not",
                         g->name, g->area, (uint64_t)g->offset);
            }
            else
            {
                snprintf(v->why, sizeof v->why, "%s - real: %c %" PRIo64 "B; ours: %c %" PRIo64 "B",
                         g->name, g->area, (uint64_t)g->offset, ours->globals[k].area,
                         (uint64_t)ours->globals[k].offset);
            }
            return;
        }
    }
    for (k = 0; k < ours->nglobals; k++)
    {
        for (i = 0; i < real->nglobals; i++)
        {
            if (strcmp(real->globals[i].name, ours->globals[k].name) == 0)
            {
                break;
            }
        }
        if (i == real->nglobals)
        {
            v->differs = 1;
            snprintf(v->why, sizeof v->why, "our object defines %s; the real one does not",
                     ours->globals[k].name);
            return;
        }
    }
}

static void show_bytes(const char *who, const uint8_t *b, uint32_t len, uint32_t at)
{
    uint32_t from = at >= 8 ? at - 8 : 0;
    uint32_t to = at + 16 < len ? at + 16 : len;
    uint32_t i;
    printf("      %s %6" PRIo64 "B:", who, (uint64_t)from);
    for (i = from; i < to; i++)
    {
        printf("%s%02X", i == at ? " >" : " ", b[i]);
    }
    printf("\n");
}

/* Print the instructions around `at` out of a disassembly made by nd500-dis from the raw
 * program bytes (lines "HHHHHHHH: bytes  text"). */
static void show_instructions(const char *who, const char *work, const char *tag,
                              const uint8_t *prog, uint32_t len, uint32_t at)
{
    char path[1100];
    char dis[1100];
    char *text;
    char *p;
    char *lines[6];
    const char *dis_argv[6];
    size_t tlen = 0;
    int n = 0;
    int after = 0;
    int i;

    if (!have_dis)
    {
        printf("      %s: no instructions shown, nd500-dis was not found\n", who);
        return;
    }
    snprintf(path, sizeof path, "%s.%s.pseg", work, tag);
    snprintf(dis, sizeof dis, "%s.%s.dis", work, tag);
    text = NULL;
    dis_argv[0] = disassembler;
    dis_argv[1] = "-a";
    dis_argv[2] = "-x";
    dis_argv[3] = "-noansi";
    dis_argv[4] = path;
    dis_argv[5] = NULL;
    if (write_file(path, prog, len) == 0 && runcmd_to_log(dis_argv, dis, NULL) == 0)
    {
        text = (char *)read_file(dis, &tlen);
    }
    if (text == NULL)
    {
        printf("      %s: nd500-dis gave nothing for %s\n", who, path);
        return;
    }
    /* keep the three lines before the place and print three after it */
    for (p = text; *p;)
    {
        char *eol = strchr(p, '\n');
        char *end;
        uint64_t a;
        if (eol)
        {
            *eol = 0;
        }
        a = (uint64_t)strtoul(p, &end, 16);
        if (end == p + 8 && *end == ':')
        {
            if (a <= at)
            {
                if (n == 4)
                {
                    lines[0] = lines[1];
                    lines[1] = lines[2];
                    lines[2] = lines[3];
                    n = 3;
                }
                lines[n++] = p;
            }
            else
            {
                if (after == 0)
                {
                    for (i = 0; i < n; i++)
                    {
                        printf("      %s %s%s\n", who, i == n - 1 ? "> " : "  ", lines[i]);
                    }
                }
                if (after++ < 3)
                {
                    printf("      %s   %s\n", who, p);
                }
                else
                {
                    break;
                }
            }
        }
        if (!eol)
        {
            break;
        }
        p = eol + 1;
    }
    if (after == 0)
    {
        for (i = 0; i < n; i++)
        {
            printf("      %s %s%s\n", who, i == n - 1 ? "> " : "  ", lines[i]);
        }
    }
    free(text);
}

static void report(const char *name, const char *work, char area, const verdict *v,
                   const side *real, const side *ours, const listing *L)
{
    int line = line_of(L, area, v->offset);
    printf("    %s, %s area, offset %" PRIo64 "B (%" PRIu64 "): %s\n", name,
           area == 'P' ? "program" : "data", (uint64_t)v->offset, (uint64_t)v->offset, v->why);
    if (line > 0 && line < L->nsource && L->source[line])
    {
        printf("      source line %d: %s\n", line, L->source[line]);
    }
    else if (line > 0)
    {
        printf("      source line %d\n", line);
    }
    show_bytes("real", area == 'P' ? real->prog : real->data,
               area == 'P' ? real->prog_len : real->data_len, v->offset);
    show_bytes("ours", area == 'P' ? ours->prog : ours->data,
               area == 'P' ? ours->prog_len : ours->data_len, v->offset);
    if (area == 'P')
    {
        show_instructions("real", work, "real", real->prog, real->prog_len, v->offset);
        show_instructions("ours", work, "ours", ours->prog, ours->prog_len, v->offset);
    }
}

/* ------------------------------------------------------------------------------------ */
/* A written difference holds at exact places                                            */
/* ------------------------------------------------------------------------------------ */

/*
 * THE EXACT PLACES OF A WRITTEN DIFFERENCE
 *
 * Rule: the line of a probe in tests/bytes/OPEN may end with a list of the places where
 *   our object is ALLOWED to differ from the real one:
 *
 *       [places: P2146B -/E5CE00FF C8; P37040B 44/48 C8; D15340B 0000/0004 C8]
 *
 *   One entry per place, separated by ';': the area (P program, D data) and the offset
 *   IN THE REAL OBJECT, octal with a closing B; the real bytes there and our bytes in
 *   their stead, in hexadecimal, '-' for none; the BUGS.md entry that is the cause. "At
 *   P2146B -/E5CE00FF" reads: in front of the real byte at 2146B ours has four bytes the
 *   real object has not.
 *   A line with such a list is checked to the byte. The two areas are laid over each
 *   other with the stated places taken out, and then
 *     - every stated place must be there exactly as stated: the real object has the
 *       real bytes at that offset, ours has our bytes at the place that corresponds;
 *     - every other byte must be equal, and every address field must point at the same
 *       thing - a place in the program or data area counted through the stated places
 *       (a real target t is our t plus the bytes ours has more in front of t);
 *     - the start address and the names the file defines are compared the same way.
 *   Anything else - one byte that differs and is not stated, a stated place that is no
 *   longer there, a place in the middle of an address field - FAILS the test.
 * Why: a probe that is open because of a difference the owner has decided to keep (the
 *   real compiler's program can go wrong there and ours follows the manual: BUGS.md C8,
 *   C9, C12, A2) was "open" as a whole: anything else that went wrong in it was hidden
 *   behind the one written difference. The chat client has five such instructions in
 *   17 399 bytes; without this it could differ anywhere and still be only "open".
 * What a place is: a jump over a stated place has another distance, and that byte is a
 *   place too and must be stated with its own bytes - it follows from the cause, and
 *   stating it is what makes the comparison exact. An address field is never stated for
 *   that reason: its target is counted through the places.
 *   An address field that points somewhere else on purpose - a word of a CASE table
 *   that goes to an instruction only ours has (probe be/CS08: our RET) - is stated by
 *   what it points at: "D2340B >P110B/>P110B C12" reads: the field at data 2340B points
 *   at program 110B of the real object, and ours points at program 110B OF OURS.
 * Limit: inside a stated place the bytes are compared as they are loaded at the
 *   addresses this test loads at; whether they are address fields there is not
 *   compared. A target that lies INSIDE the real bytes of a place (not at their start)
 *   cannot be counted through and fails. There is no count that is allowed: a line
 *   without a list is open as before, a line with a list holds exactly or fails.
 */
typedef struct
{
    char area;       /* 'P' or 'D' */
    uint32_t offset; /* in the real area */
    uint8_t real[40];
    uint8_t ours[40];
    unsigned nreal;
    unsigned nours;
    int is_field; /* the place is an address field, stated by what it
                                       points at: >P110B/>P110B */
    char rarea;   /* is_field: the area each side points into */
    char oarea;
    uint32_t rtarget; /* is_field: the offset there - the real side in the
                                  real object, our side IN OURS */
    uint32_t otarget;
    char bugs[16]; /* "C8" */
} place;

#define MAX_PLACES 400

static int hex_bytes(const char **pp, uint8_t *out, unsigned cap, unsigned *n)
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
        int hi;
        int lo;
        int c = (unsigned char)p[0];
        int d = (unsigned char)p[1];
        hi = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        lo = d >= '0' && d <= '9' ? d - '0' : d >= 'A' && d <= 'F' ? d - 'A' + 10 : -1;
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

/* Reads the list of places of one open line. Returns the number of places (0: the line
 * has no list), or -1 with the reason in `why`. */
static int parse_places(const char *cause, place *pl, int cap, char *why, size_t wcap)
{
    static const char mark[] = "[places:";
    const char *p = strstr(cause, mark);
    int n = 0;

    if (p == NULL)
    {
        return 0;
    }
    p += sizeof mark - 1;
    for (;;)
    {
        place *x;
        char *end;
        unsigned k = 0;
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
        if (*p == '>')
        {
            /* an address field: >P110B/>P110B - what the real field points at (an offset
             * of the real object) and what ours points at (an offset of OURS) */
            char *e2;
            x->is_field = 1;
            x->rarea = p[1];
            x->rtarget = (uint32_t)strtoul(p + 2, &end, 8);
            if ((x->rarea != 'P' && x->rarea != 'D') || end == p + 2 || end[0] != 'B' ||
                end[1] != '/' || end[2] != '>' || (end[3] != 'P' && end[3] != 'D'))
            {
                snprintf(why, wcap,
                         "place %d (%c%" PRIo64 "B): an address field is stated as "
                         ">P110B/>P110B",
                         n + 1, x->area, (uint64_t)x->offset);
                return -1;
            }
            x->oarea = end[3];
            x->otarget = (uint32_t)strtoul(end + 4, &e2, 8);
            if (e2 == end + 4 || e2[0] != 'B' || e2[1] != ' ')
            {
                snprintf(why, wcap,
                         "place %d (%c%" PRIo64 "B): an address field is stated as "
                         ">P110B/>P110B",
                         n + 1, x->area, (uint64_t)x->offset);
                return -1;
            }
            x->nreal = x->nours = 4;
            p = e2 + 1;
        }
        else if (!hex_bytes(&p, x->real, sizeof x->real, &x->nreal) || *p != '/' ||
                 (p++, !hex_bytes(&p, x->ours, sizeof x->ours, &x->nours)) || *p != ' ' ||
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
        for (k = (unsigned)n; k-- > 0;) /* the place of the same area in front of it */
        {
            if (pl[k].area == x->area)
            {
                break;
            }
        }
        if (k < (unsigned)n && (pl[k].offset + pl[k].nreal > x->offset ||
                                (pl[k].offset == x->offset && pl[k].nreal == 0)))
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

/* Where the real offset `t` of `area` lies in our area, counted through the places.
 * Returns 0 when t lies inside the real bytes of a place (not at their start). */
static int through_places(const place *pl, int n, char area, uint32_t t, uint32_t *ours)
{
    int64_t delta = 0;
    int i;
    for (i = 0; i < n; i++)
    {
        const place *x = &pl[i];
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

/* One area compared through the places. Every difference that is not a stated place is
 * printed (the first 40); returns their number, and counts the places that were found
 * as stated in *held. */
static int compare_area_places(const char *name, const side *real, const side *ours, char area,
                               const place *pl, int n, int *held)
{
    const uint8_t *rb = area == 'P' ? real->prog : real->data;
    const uint8_t *ob = area == 'P' ? ours->prog : ours->data;
    uint32_t rl = area == 'P' ? real->prog_len : real->data_len;
    uint32_t ol = area == 'P' ? ours->prog_len : ours->data_len;
    uint32_t ri = 0;
    uint32_t oi = 0;
    int k = 0;
    int bad = 0;

#define UNSTATED(...)                                                                              \
    do                                                                                             \
    {                                                                                              \
        if (bad++ < 40)                                                                            \
        {                                                                                          \
            printf("    %s, %s area: ", name, area == 'P' ? "program" : "data");                   \
            printf(__VA_ARGS__);                                                                   \
            printf("\n");                                                                          \
        }                                                                                          \
    } while (0)

    while (k < n && pl[k].area != area)
    {
        k++;
    }
    for (;;)
    {
        const field *rf;
        const field *of;
        if (k < n && pl[k].offset == ri)
        {
            const place *x = &pl[k];
            if (x->is_field)
            {
                const field *a = field_at(real, area, ri);
                const field *b = field_at(ours, area, oi);
                if (!a || !b || a->nbytes != 4 || b->nbytes != 4 || a->target != x->rarea ||
                    a->value != x->rtarget || b->target != x->oarea || b->value != x->otarget)
                {
                    UNSTATED("the place %c%" PRIo64 "B is stated as an address field of %c%" PRIo64
                             "B "
                             "against %c%" PRIo64 "B of ours, and the two objects do not have "
                             "that there",
                             area, (uint64_t)x->offset, x->rarea, (uint64_t)x->rtarget, x->oarea,
                             (uint64_t)x->otarget);
                }
                else
                {
                    (*held)++;
                }
            }
            else if (ri + x->nreal > rl || memcmp(rb + ri, x->real, x->nreal) != 0)
            {
                UNSTATED("the place %c%" PRIo64 "B is stated with real bytes the real object does "
                         "not have there",
                         area, (uint64_t)x->offset);
            }
            else if (oi + x->nours > ol || memcmp(ob + oi, x->ours, x->nours) != 0)
            {
                UNSTATED("the place %c%" PRIo64 "B is stated with bytes of ours that ours does not "
                         "have there (our offset %" PRIo64 "B)",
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
            UNSTATED("the place %c%" PRIo64 "B lies inside an address field or behind the end",
                     area, (uint64_t)pl[k].offset);
            for (k++; k < n && pl[k].area != area; k++)
                ;
            continue;
        }
        rf = field_at(real, area, ri);
        of = field_at(ours, area, oi);
        if (rf || of)
        {
            char a[300];
            char b[300];
            uint32_t want = 0;
            int same = rf && of && rf->nbytes == of->nbytes && rf->target == of->target &&
                       strcmp(rf->name, of->name) == 0;
            if (same && rf->target == 'S')
            {
                same = rf->value == of->value;
            }
            else if (same)
            {
                same = through_places(pl, n, rf->target, rf->value, &want) && want == of->value;
            }
            if (!same)
            {
                describe(rf, a, sizeof a);
                describe(of, b, sizeof b);
                UNSTATED("%c%" PRIo64 "B (ours %" PRIo64
                         "B) real: %s; ours: %s - not what the stated places "
                         "give",
                         area, (uint64_t)ri, (uint64_t)oi, a, b);
            }
            ri += rf ? rf->nbytes : of->nbytes;
            oi += of ? of->nbytes : rf->nbytes;
            continue;
        }
        if (rb[ri] != ob[oi])
        {
            UNSTATED("%c%" PRIo64 "B %02X/%02X (ours at %" PRIo64 "B) is not a stated place", area,
                     (uint64_t)ri, rb[ri], ob[oi], (uint64_t)oi);
        }
        ri++;
        oi++;
    }
    for (; k < n; k++)
    {
        if (pl[k].area == area)
        {
            UNSTATED("the place %c%" PRIo64 "B was not reached: it lies behind the end of the area",
                     area, (uint64_t)pl[k].offset);
        }
    }
    if (ri != rl || oi != ol)
    {
        UNSTATED("the lengths do not follow from the stated places: real %" PRIu64 " bytes, ours "
                 "%" PRIu64 ", and the places account for %" PRIu64 " of the real and %" PRIu64
                 " of ours",
                 (uint64_t)rl, (uint64_t)ol, (uint64_t)ri, (uint64_t)oi);
    }
#undef UNSTATED
    return bad;
}

/* The start address and the names, counted through the places. Returns the number of
 * differences (each printed). */
static int compare_names_places(const char *name, const side *real, const side *ours,
                                const place *pl, int n)
{
    size_t i;
    size_t k;
    uint32_t want;
    int bad = 0;

    if (real->has_start != ours->has_start ||
        (real->has_start &&
         (!through_places(pl, n, 'P', real->start, &want) || want != ours->start)))
    {
        printf("    %s: the main start address is not what the stated places give\n", name);
        bad++;
    }
    for (i = 0; i < real->nglobals; i++)
    {
        const global *g = &real->globals[i];
        for (k = 0; k < ours->nglobals; k++)
        {
            if (strcmp(ours->globals[k].name, g->name) == 0)
            {
                break;
            }
        }
        if (k == ours->nglobals || ours->globals[k].area != g->area ||
            !through_places(pl, n, g->area, g->offset, &want) || want != ours->globals[k].offset)
        {
            printf("    %s: the name %s is not defined where the stated places give\n", name,
                   g->name);
            bad++;
        }
    }
    if (real->nglobals != ours->nglobals)
    {
        printf("    %s: the two objects do not define the same number of names\n", name);
        bad++;
    }
    return bad;
}

/* The rule above tried on made-up places, so that a change that makes the check accept
 * everything is seen. Returns 0 when it behaves. */
static int places_self_check(void)
{
    place pl[8];
    char why[200];
    uint32_t t = 0;
    int n = parse_places("x (BUGS.md C8) [places: P10B -/E5CE00FF C8; P20B 44/48 C8; "
                         "D4B 0102/- A2]",
                         pl, 8, why, sizeof why);

    if (n != 3 || pl[0].area != 'P' || pl[0].offset != 8 || pl[0].nreal != 0 || pl[0].nours != 4 ||
        pl[0].ours[3] != 0xFF || strcmp(pl[0].bugs, "C8") != 0 || pl[1].offset != 16 ||
        pl[1].real[0] != 0x44 || pl[1].ours[0] != 0x48 || pl[2].area != 'D' || pl[2].nreal != 2 ||
        pl[2].nours != 0 || strcmp(pl[2].bugs, "A2") != 0)
    {
        return 1;
    }
    /* in front of the insert, at it, behind it; at and behind a replaced byte; data */
    if (!through_places(pl, n, 'P', 7, &t) || t != 7 || !through_places(pl, n, 'P', 8, &t) ||
        t != 12 || !through_places(pl, n, 'P', 16, &t) || t != 20 ||
        !through_places(pl, n, 'P', 17, &t) || t != 21 || !through_places(pl, n, 'D', 4, &t) ||
        t != 4 || through_places(pl, n, 'D', 5, &t) || !through_places(pl, n, 'D', 6, &t) || t != 4)
    {
        return 1;
    }
    /* an address field stated by what it points at */
    if (parse_places("[places: D2340B >P110B/>P111B C12]", pl, 8, why, sizeof why) != 1 ||
        !pl[0].is_field || pl[0].rarea != 'P' || pl[0].rtarget != 72 || pl[0].otarget != 73 ||
        parse_places("[places: D2340B >P110B/P111B C12]", pl, 8, why, sizeof why) != -1)
    {
        return 1;
    }
    if (parse_places("no list", pl, 8, why, sizeof why) != 0 ||
        parse_places("[places: ]", pl, 8, why, sizeof why) != -1 ||
        parse_places("[places: P10B 44/48]", pl, 8, why, sizeof why) != -1 ||
        parse_places("[places: P10B -/- C8]", pl, 8, why, sizeof why) != -1 ||
        parse_places("[places: P19B 44/48 C8]", pl, 8, why, sizeof why) != -1 ||
        parse_places("[places: P20B 44/48 C8; P10B 44/48 C8]", pl, 8, why, sizeof why) != -1 ||
        parse_places("[places: P10B 44/48 C8", pl, 8, why, sizeof why) != -1)
    {
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------------------------ */
/* The lists and the probes                                                              */
/* ------------------------------------------------------------------------------------ */

enum
{
    MATCHES = 1,
    DIFFERS = 0,
    BROKEN = -1,
    AS_STATED = 2, /* differs at the stated places and nowhere else */
    NOT_AS_STATED = -2
}; /* has a list of places and does not hold to it */

/*
 * NDCHAT'S CURRENT SOURCES
 *
 * tests/corpus/ndchat holds ndchat's five programs as they are now (its README names the
 * commit). Their base names are those of the older copies in tests/corpus/ndinsight, whose
 * real objects are tests/bytes/golden/NAME.NRF, so their real objects lie in a folder of
 * their own, tests/bytes/golden/ndchat. Their $INCLUDE files are their own too: first
 * include/500 (the ND-500 VTKEY:DEFS), then include. Each must match, as a line of MATCH
 * must. The real objects were made by PLANC-500 G with 0 diagnostics (BUGS.md nd100 D52,
 * the ND-500 paragraph).
 */
typedef struct
{
    const char *src_dir;    /* the folder of NAME.PLNC                    */
    const char *include1;   /* the first -I                               */
    const char *include2;   /* the second -I                              */
    const char *golden_dir; /* the folder of the real NAME.NRF, NAME.LIST */
} probe_set;

static const probe_set ndchat_set = {BYTES_NDCHAT_DIR, BYTES_NDCHAT_DIR "/include/500",
                                     BYTES_NDCHAT_DIR "/include", BYTES_DATA_DIR "/golden/ndchat"};
static const char *const ndchat_probe[] = {"CHAT", "CHATARR", "CHATLIB", "CHATUI", "KEYPROB"};

/* The set the probe being built belongs to; NULL: a probe of MATCH or OPEN. */
static const probe_set *g_set;

/* Our objects of the probe being built, one per module, in the order of the modules
 * (tests/common/nd500objs.h). Static: 64 names of 1400 bytes are too many for the stack. */
static char our_objs[ND500_MAX_OBJECTS][ND500_OBJECT_PATH];
static unsigned our_nobjs;


/* The file names of one probe. */
typedef struct
{
    const char *name;
    char work[1024];
    char golden[1024];
    char list[1024];
    char obj[1100];
} probe_paths;

/* The two objects of a probe, the real compiler's listing and the three verdicts. */
typedef struct
{
    side real;
    side ours;
    listing L;
    verdict vd;
    verdict vp;
    verdict vn;
} probe_cmp;

/* Compiles the probe with planc and assembles the text with nd500-as. Returns 0, or BROKEN
 * with *first set. */
static int build_probe_object(const char *probe, const probe_paths *pp, char *first, size_t cap)
{
    char src[1024];
    char dir[1024];
    char log[1100];
    int as_rc;
    char corpus_include[1100];
    char as_input[1100];
    const char *planc_argv[9];
    char failed_text[ND500_OBJECT_PATH + 100];

    snprintf(src, sizeof src, "%s/%s.PLNC", BYTES_PROBE_DIR, probe);
    snprintf(dir, sizeof dir, "%s/%.*s", BYTES_PROBE_DIR, (int)(pp->name - probe), probe);

    /* a file the source asks for is looked for beside the probe (the MON-CALL-NAMES file
     * of a MONITOR_CALL with a name) and among the include files of the corpus programs
     * (tests/corpus/include) */
    snprintf(log, sizeof log, "%s.planc.log", pp->work);
    snprintf(corpus_include, sizeof corpus_include, "%s/../corpus/include", BYTES_PROBE_DIR);
    snprintf(as_input, sizeof as_input, "%s.s", pp->work);
    if (g_set != NULL)
    {
        snprintf(src, sizeof src, "%s/%s.PLNC", g_set->src_dir, probe);
        snprintf(dir, sizeof dir, "%s", g_set->include1);
        snprintf(corpus_include, sizeof corpus_include, "%s", g_set->include2);
    }
    planc_argv[0] = BYTES_PLANCC;
    planc_argv[1] = "-I";
    planc_argv[2] = dir;
    planc_argv[3] = "-I";
    planc_argv[4] = corpus_include;
    planc_argv[5] = src;
    planc_argv[6] = "-o";
    planc_argv[7] = as_input;
    planc_argv[8] = NULL;
    if (runcmd_to_log(planc_argv, log, PROBE_DATE) != 0)
    {
        snprintf(first, cap, "planc did not compile it (%s)", log);
        return BROKEN;
    }
    /*
     * nd500-as IS CALLED WITH -L
     *
     * Rule: every object of our compiler is assembled with "nd500-as -L".
     * Why: without -L the assembler leaves every symbol whose name starts with a capital
     *   L out of the symbol table - a GLOBAL one too (symtab.c of pcc-nd500: "name[0] ==
     *   'L' && !savelabels"). An exported data-element or routine with such a name was
     *   then not defined for any other object, with no message.
     * Evidence: probe be/BE43 (LONGDATANA, LONGROUTIN were missing from our object, the
     *   real one defines both); three lines assembled both ways,
     *   docs/be-nd500/byte-differences.md section 5.
     * Limit: with -L the jump labels Ln of the compiler's own text are kept too, as
     *   symbols that are not global; ndlink does not enter those. Whoever assembles the
     *   compiler's text by hand must give -L as well (BUGS.md C6).
     */
    snprintf(log, sizeof log, "%s.as.log", pp->work);
    /* one text per module, one object each: tests/common/nd500objs.h */
    as_rc = nd500_assemble_all(assembler, as_input, log, our_objs, &our_nobjs, failed_text,
                               sizeof failed_text);
    if (as_rc == -1)
    {
        nd500_cut_mark(first, cap, snprintf(first, cap, "planc's texts: %s", failed_text));
        return BROKEN;
    }
    if (as_rc != 0)
    {
        /* The status and the first line nd500-as wrote: a failure seen once under load and
         * not again (BUGS.md P8) left no message, so its cause is not known. as_rc is the
         * raw wait status on Linux (exit 3 is 768), the exit code on Windows. */
        char said[200] = "no message";
        FILE *lf = fopen(log, "r");
        if (lf != NULL)
        {
            if (fgets(said, sizeof said, lf) != NULL)
            {
                said[strcspn(said, "\r\n")] = '\0';
            }
            fclose(lf);
        }
        nd500_cut_mark(first, cap,
                       snprintf(first, cap,
                                "nd500-as failed on the text planc wrote (%s; status %d: %s)",
                                failed_text, as_rc, said));
        return BROKEN;
    }
    return 0;
}

/* Prints the names of both objects and the sizes: what a difference in the names shows. */
static void report_names_difference(const char *name, const probe_cmp *c)
{
    size_t k;
    printf("    %s, names: %s\n", name, c->vn.why);
    for (k = 0; k < c->real.nglobals; k++)
    {
        printf("      real defines %s = %c %" PRIo64 "B\n", c->real.globals[k].name,
               c->real.globals[k].area, (uint64_t)c->real.globals[k].offset);
    }
    for (k = 0; k < c->ours.nglobals; k++)
    {
        printf("      ours defines %s = %c %" PRIo64 "B\n", c->ours.globals[k].name,
               c->ours.globals[k].area, (uint64_t)c->ours.globals[k].offset);
    }
}

/* Sets *first to the line that says where the first difference is, and with `detail` prints
 * the full report of what differs. */
static void describe_difference(const probe_paths *pp, int detail, probe_cmp *c, char *first,
                                size_t cap)
{
    const char *name = pp->name;
    const verdict *v = c->vd.differs ? &c->vd : c->vp.differs ? &c->vp : &c->vn;
    char area = c->vd.differs ? 'D' : 'P';
    if (c->vd.differs || c->vp.differs)
    {
        snprintf(first, cap, "%s %" PRIo64 "B, line %d: %s", c->vd.differs ? "data" : "program",
                 (uint64_t)v->offset, line_of(&c->L, area, v->offset), v->why);
    }
    else
    {
        snprintf(first, cap, "names: %s", v->why);
    }
    if (detail)
    {
        if (c->vd.differs)
        {
            report(name, pp->work, 'D', &c->vd, &c->real, &c->ours, &c->L);
        }
        if (c->vp.differs)
        {
            report(name, pp->work, 'P', &c->vp, &c->real, &c->ours, &c->L);
        }
        if (c->vn.differs)
        {
            report_names_difference(name, c);
        }
        printf("      sizes - real: program %" PRIu64 ", data %" PRIu64 "; ours: program %" PRIu64
               ", data %" PRIu64 "\n",
               (uint64_t)c->real.prog_len, (uint64_t)c->real.data_len, (uint64_t)c->ours.prog_len,
               (uint64_t)c->ours.data_len);
    }
}

/* One probe. `detail` 1: print the full report of what differs. *first gets one line that
 * says where the first difference is. `pl`, `npl`: the places its line in OPEN states
 * (npl 0: none) - then the answer is AS_STATED or NOT_AS_STATED, and what is not as
 * stated is always printed. */
static int one_probe(const char *probe, int detail, char *first, size_t cap, const place *pl,
                     int npl)
{
    const char *name = strrchr(probe, '/');
    probe_paths pp;
    probe_cmp c;
    int result;

    name = name ? name + 1 : probe;
    first[0] = 0;
    pp.name = name;
    /* a name is one file name, at most 255 bytes on the hosts this runs on; the bound
     * lets the compiler see that the paths fit (-Werror=format-truncation in CI) */
    snprintf(pp.work, sizeof pp.work, "%s/%.255s", BYTES_WORK_DIR, name);
    snprintf(pp.golden, sizeof pp.golden, "%s/golden/%.255s.NRF", BYTES_DATA_DIR, name);
    snprintf(pp.list, sizeof pp.list, "%s/golden/%.255s.LIST", BYTES_DATA_DIR, name);
    if (g_set != NULL)
    {
        /* the work files get a prefix too: the MATCH probes of the same names use them */
        snprintf(pp.work, sizeof pp.work, "%s/NC-%.255s", BYTES_WORK_DIR, name);
        snprintf(pp.golden, sizeof pp.golden, "%s/%.255s.NRF", g_set->golden_dir, name);
        snprintf(pp.list, sizeof pp.list, "%s/%.255s.LIST", g_set->golden_dir, name);
    }
    snprintf(pp.obj, sizeof pp.obj, "%s.o", pp.work);

    if (build_probe_object(probe, &pp, first, cap) != 0)
    {
        return BROKEN;
    }
    {
        const char *real_path[1];
        real_path[0] = pp.golden;
        if (load_side(&c.real, real_path, 1, "real") != 0)
        {
            snprintf(first, cap, "the real object %s could not be loaded", pp.golden);
            free_side(&c.real);
            return BROKEN;
        }
    }
    {
        const char *paths[ND500_MAX_OBJECTS];
        unsigned k;
        for (k = 0; k < our_nobjs; k++)
        {
            paths[k] = our_objs[k];
        }
        if (load_side(&c.ours, paths, our_nobjs, "our") != 0)
        {
            our_nobjs = 0; /* marks the failure for the block below */
        }
    }
    if (our_nobjs == 0)
    {
        snprintf(first, cap, "our object %s could not be loaded", pp.obj);
        free_side(&c.real);
        free_side(&c.ours);
        return BROKEN;
    }
    read_listing(&c.L, pp.list);

    if (npl > 0)
    {
        int held = 0;
        int bad;
        bad = compare_area_places(name, &c.real, &c.ours, 'D', pl, npl, &held);
        bad += compare_area_places(name, &c.real, &c.ours, 'P', pl, npl, &held);
        bad += compare_names_places(name, &c.real, &c.ours, pl, npl);
        snprintf(first, cap, "%d of %d stated places are as stated; %d other difference%s", held,
                 npl, bad, bad == 1 ? "" : "s");
        if (detail)
        { /* the two instruction lists, for whoever reads the places */
            show_instructions("real", pp.work, "real", c.real.prog, c.real.prog_len, 0);
            show_instructions("ours", pp.work, "ours", c.ours.prog, c.ours.prog_len, 0);
        }
        free_listing(&c.L);
        free_side(&c.real);
        free_side(&c.ours);
        return bad == 0 && held == npl ? AS_STATED : NOT_AS_STATED;
    }

    compare_area(&c.real, &c.ours, 'D', &c.vd);
    compare_area(&c.real, &c.ours, 'P', &c.vp);
    compare_names(&c.real, &c.ours, &c.vn);
    result = c.vd.differs || c.vp.differs || c.vn.differs ? DIFFERS : MATCHES;
    if (result == DIFFERS)
    {
        describe_difference(&pp, detail, &c, first, cap);
    }
    free_listing(&c.L);
    free_side(&c.real);
    free_side(&c.ours);
    return result;
}

/*
 * A CITED ENTRY MUST EXIST
 *
 * Rule: every "BUGS.md Xn" in the cause text of a line of tests/bytes/OPEN (X any capital
 *   letter, n a number) must be the heading of an entry in BUGS.md - a line that starts
 *   with one or more '#', a blank, then "Xn - ". A line must cite at least one.
 * Why: the open list is only honest while each cause it names is written up. Until
 *   2026-10-12 the test only looked for the text "BUGS.md C", so a line could name an
 *   entry that was closed or never written, and a cause filed under another letter was
 *   refused (BUGS.md A13, closed by this).
 * Limit: it checks that the entry is there, not that it is the true cause of the probe's
 *   difference - that is the business of whoever writes the line.
 */

/* Is there an entry "Xn" in the text of BUGS.md? `id` is the letter and the digits. */
static int bugs_has_entry(const char *bugs, const char *id)
{
    size_t n = strlen(id);
    const char *p = bugs;

    while (p && *p)
    {
        const char *q = p;
        if (*q == '#')
        {
            while (*q == '#')
            {
                q++;
            }
            if (*q == ' ' && strncmp(q + 1, id, n) == 0 && strncmp(q + 1 + n, " - ", 3) == 0)
            {
                return 1;
            }
        }
        p = strchr(p, '\n');
        if (p)
        {
            p++;
        }
    }
    return 0;
}

/* Checks the cause text of one open line against the text of BUGS.md. Returns 1 when it
 * cites at least one entry and every entry it cites exists; else 0 with the reason in
 * `why`. */
static int cause_is_written_up(const char *cause, const char *bugs, char *why, size_t cap)
{
    static const char mark[] = "BUGS.md ";
    const char *p = cause;
    int cited = 0;

    while (p && (p = strstr(p, mark)) != NULL)
    {
        char id[16];
        size_t n = 0;
        p += sizeof mark - 1;
        if (*p < 'A' || *p > 'Z')
        {
            continue;
        }
        id[n++] = *p++;
        while (*p >= '0' && *p <= '9' && n + 1 < sizeof id)
        {
            id[n++] = *p++;
        }
        id[n] = 0;
        if (n < 2)
        {
            continue;
        }
        cited++;
        if (!bugs_has_entry(bugs, id))
        {
            snprintf(why, cap,
                     "it cites BUGS.md %s and BUGS.md has no entry with that "
                     "heading",
                     id);
            return 0;
        }
    }
    if (!cited)
    {
        snprintf(why, cap, "it names no cause (BUGS.md Xn)");
        return 0;
    }
    return 1;
}

/* The rule above, tried on a made-up BUGS.md: so that a change that makes the check
 * accept everything is seen. Returns 0 when it behaves. */
static int cited_entry_self_check(void)
{
    static const char bugs[] = "# Known\n\n## B1 - one\n\ntext C9 - no\n### C7 - two\n"
                               "### C70 - three\n";
    char why[200];

    return !(cause_is_written_up("x (BUGS.md C7)", bugs, why, sizeof why) == 1 &&
             cause_is_written_up("x (BUGS.md B1) and (BUGS.md C70)", bugs, why, sizeof why) == 1 &&
             cause_is_written_up("x (BUGS.md C9)", bugs, why, sizeof why) == 0 &&
             cause_is_written_up("x (BUGS.md C7) y (BUGS.md C8)", bugs, why, sizeof why) == 0 &&
             cause_is_written_up("x (BUGS.md C)", bugs, why, sizeof why) == 0 &&
             cause_is_written_up("no cause at all", bugs, why, sizeof why) == 0);
}

/* The whole text of BUGS.md with a closing zero, or NULL. The caller frees it. */
static char *read_bugs_file(void)
{
    FILE *f = fopen(BYTES_BUGS_FILE, "rb");
    char *text = NULL;
    size_t len = 0;
    size_t cap = 0;
    size_t got;

    if (f == NULL)
    {
        return NULL;
    }
    do
    {
        char *bigger;
        cap = cap ? cap * 2 : 65536;
        bigger = realloc(text, cap + 1);
        if (bigger == NULL)
        {
            free(text);
            fclose(f);
            return NULL;
        }
        text = bigger;
        got = fread(text + len, 1, cap - len, f);
        len += got;
    } while (len == cap);
    fclose(f);
    text[len] = 0;
    return text;
}

/* Runs through one list file. Lines: "dir/NAME" for MATCH, "dir/NAME cause text with
 * (BUGS.md Xn)" for OPEN; empty lines and lines that start with # are skipped. `bugs` is
 * the text of BUGS.md: every entry an open line cites must be in it. */
static int run_list(const char *file, int is_open, const char *bugs, int *matched, int *open,
                    int *failed)
{
    char path[1024];
    char line[16384];
    /* a line with places is long; room for a 1100 byte path and the words round it */
    char first[1300];
    static place places[MAX_PLACES];
    const char *detail_env = getenv("BYTES_DETAIL");
    FILE *f;

    snprintf(path, sizeof path, "%s/%s", BYTES_DATA_DIR, file);
    f = fopen(path, "r");
    if (f == NULL)
    {
        printf("FAILED  cannot read the list %s\n", path);
        (*failed)++;
        return -1;
    }
    while (fgets(line, sizeof line, f))
    {
        char *rest;
        char *name;
        int r;
        int detail;
        int npl = 0;
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == 0 || line[0] == '#')
        {
            continue;
        }
        rest = strchr(line, ' ');
        if (rest)
        {
            *rest++ = 0;
        }
        name = strrchr(line, '/');
        name = name ? name + 1 : line;
        if (is_open)
        {
            char why[200];
            if (!cause_is_written_up(rest ? rest : "", bugs, why, sizeof why))
            {
                printf("FAILED  %s: its line in tests/bytes/OPEN is not backed by BUGS.md: %s\n",
                       name, why);
                (*failed)++;
                continue;
            }
        }
        detail = detail_env && (strcmp(detail_env, "all") == 0 || strcmp(detail_env, name) == 0);
        if (is_open)
        {
            /* the exact places of a written difference, if the line states them */
            char why[200];
            int k;
            npl = parse_places(rest ? rest : "", places, MAX_PLACES, why, sizeof why);
            for (k = 0; k < npl; k++)
            {
                if (!bugs_has_entry(bugs, places[k].bugs))
                {
                    snprintf(why, sizeof why,
                             "the place %c%" PRIo64 "B cites BUGS.md %s and BUGS.md "
                             "has no entry with that heading",
                             places[k].area, (uint64_t)places[k].offset, places[k].bugs);
                    npl = -1;
                    break;
                }
            }
            if (npl < 0)
            {
                printf("FAILED  %s: the list of places in its line of tests/bytes/OPEN "
                       "cannot be used: %s\n",
                       name, why);
                (*failed)++;
                continue;
            }
        }
        /* a probe that must match and does not: always the full report. Tried without
         * it first, because most probes of that list match. */
        r = one_probe(line, detail, first, sizeof first, places, npl);
        if (r == AS_STATED)
        {
            printf("written %s: differs at its %d stated places and nowhere else\n", name, npl);
            (*open)++;
        }
        else if (r == NOT_AS_STATED)
        {
            printf("FAILED  %s: its line in tests/bytes/OPEN states the places where it "
                   "may differ, and it does not hold to them: %s\n",
                   name, first);
            (*failed)++;
        }
        else if (r == BROKEN)
        {
            printf("FAILED  %s: %s\n", name, first);
            (*failed)++;
        }
        else if (!is_open && r == MATCHES)
        {
            printf("match   %s\n", name);
            (*matched)++;
        }
        else if (!is_open)
        {
            printf("FAILED  %s: it is in tests/bytes/MATCH and its bytes are not the real "
                   "compiler's\n",
                   name);
            if (!detail)
            {
                one_probe(line, 1, first, sizeof first, places, 0);
            }
            (*failed)++;
        }
        else if (r == MATCHES)
        {
            printf("FAILED  %s: it matches now - move its line from tests/bytes/OPEN to "
                   "tests/bytes/MATCH\n",
                   name);
            (*failed)++;
        }
        else
        {
            printf("open    %s: %s\n", name, first);
            (*open)++;
        }
    }
    fclose(f);
    return 0;
}

int main(void)
{
    int matched = 0;
    int open = 0;
    int failed = 0;
    char *bugs;

    assembler = getenv("ND500_AS");
    disassembler = getenv("ND500_DIS");
    if (assembler == NULL || assembler[0] == 0)
    {
        assembler = "nd500-as";
    }
    if (disassembler == NULL || disassembler[0] == 0)
    {
        disassembler = "nd500-dis";
    }
    if (!have_program(assembler))
    {
        printf("NOT RUN: the nd500-as assembler was not found (on the PATH, or named by\n"
               "ND500_AS). No probe was compared with the real compiler's bytes. NOTHING WAS\n"
               "TESTED and nothing counts as passed.\n");
        return NOT_RUN;
    }
    have_dis = have_program(disassembler);

    if (cited_entry_self_check() != 0)
    {
        printf("FAILED  the check that a cited BUGS.md entry exists gives wrong answers on "
               "its own made-up text\n");
        failed++;
    }
    if (places_self_check() != 0)
    {
        printf("FAILED  the check of the stated places of a written difference gives wrong "
               "answers on its own made-up list\n");
        failed++;
    }
    bugs = read_bugs_file();
    if (bugs == NULL)
    {
        printf("FAILED  cannot read BUGS.md at the top of the source tree: no cause of "
               "tests/bytes/OPEN can be checked\n");
        return 1;
    }
    run_list("MATCH", 0, bugs, &matched, &open, &failed);
    run_list("OPEN", 1, bugs, &matched, &open, &failed);
    free(bugs);

    /* ndchat's current sources: each must match, as a probe of MATCH */
    g_set = &ndchat_set;
    for (size_t i = 0; i < sizeof ndchat_probe / sizeof ndchat_probe[0]; i++)
    {
        char first[1300];
        const char *detail_env = getenv("BYTES_DETAIL");
        int detail = detail_env && (strcmp(detail_env, "all") == 0 ||
                                    strcmp(detail_env, ndchat_probe[i]) == 0);
        int r = one_probe(ndchat_probe[i], detail, first, sizeof first, NULL, 0);
        if (r == MATCHES)
        {
            printf("match   ndchat %s\n", ndchat_probe[i]);
            matched++;
        }
        else if (r == BROKEN)
        {
            printf("FAILED  ndchat %s: %s\n", ndchat_probe[i], first);
            failed++;
        }
        else
        {
            printf("FAILED  ndchat %s: its bytes are not the real compiler's "
                   "(tests/bytes/golden/ndchat)\n",
                   ndchat_probe[i]);
            if (!detail)
            {
                one_probe(ndchat_probe[i], 1, first, sizeof first, NULL, 0);
            }
            failed++;
        }
    }
    g_set = NULL;

    printf("%d probes: %d match the real compiler byte for byte, %d open (named in "
           "tests/bytes/OPEN, not passed), %d failed\n",
           matched + open + failed, matched, open, failed);
    return failed ? 1 : 0;
}
