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
 *   ours   plancc NAME.PLNC -> assembly text -> nd500-as -> an a.out object
 *
 * Both objects are loaded, each alone, by the loader of ndlink (src/ndlink/link.c): the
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
 *   each really ends and the loader takes that length (src/ndlink/link.c,
 *   AOUT_TEXT_END_SYMBOL), so no byte is allowed for here.
 *
 * WHY THIS IS ALSO THE COMPARISON OF THE FINAL DOMAIN FILE
 *
 *   A domain is header + program segment + data segment + link information. ndlink fed
 *   with the REAL compiler's object writes the real domain byte for byte except the link
 *   information (BUGS.md N14; src/ndlink/tests, the oracle cases). The loader used here is
 *   that same code. So with the same library files after it:
 *     program segment   our bytes are the real ones exactly when the program areas match
 *                       here (the library modules follow at the same address, because
 *                       the lengths match, and the fields point at the same things);
 *     data segment      the same with the data areas;
 *     header            holds the two sizes, the start address and the trap area address,
 *                       all of which follow from the lengths and the start address
 *                       compared here;
 *     link information  not written by ndlink for any object (N14) - open for both.
 *   A probe that matches here therefore gives the real domain in all regions but the
 *   link information; real domains are 6 MB each and are not kept as golden files.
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
 *   is open.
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
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "link.h"
#include "nrf.h"

#define NOT_RUN 77

/* ------------------------------------------------------------------------------------ */
/* Small helpers                                                                         */
/* ------------------------------------------------------------------------------------ */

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

/* A whole file. Returns the bytes with a closing zero (to be freed), or NULL. */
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

static int write_file(const char *path, const uint8_t *bytes, size_t len)
{
    FILE *f = fopen(path, "wb");
    int   ok;
    if (f == NULL)
        return -1;
    ok = fwrite(bytes, 1, len, f) == len;
    if (fclose(f) != 0)
        ok = 0;
    return ok ? 0 : -1;
}

/* ------------------------------------------------------------------------------------ */
/* One side: an object, loaded                                                           */
/* ------------------------------------------------------------------------------------ */

/* What an address field points at, in a form that can be compared between the sides. */
typedef struct {
    char     area;        /* 'P' or 'D': the area the FIELD lies in                       */
    uint32_t offset;      /* its offset in that area, counted from the start of the file's
                             own bytes (the load address taken off)                       */
    unsigned nbytes;
    char     target;      /* 'P' / 'D': an offset in this file's program / data area;
                             'S': a symbol outside the file                               */
    uint32_t value;       /* 'P', 'D': the offset. 'S': the number added to the symbol    */
    char     name[260];   /* 'S': the name                                                */
    int      raw_kind;    /* NDL_FIELD_... as the loader gave it                          */
} field;

typedef struct {
    char     name[260];
    char     area;        /* 'P' or 'D' */
    uint32_t offset;
} global;

typedef struct {
    ndl_linker *linker;
    uint8_t    *prog, *data;      /* copies of the file's own bytes                       */
    uint32_t    prog_len, data_len;
    uint32_t    prog_base, data_base;   /* the addresses they were loaded at              */
    field      *fields;
    size_t      nfields, capfields;
    global     *globals;
    size_t      nglobals;
    int         has_start;
    uint32_t    start;            /* offset of the main start address in the program area */
    int         broken;           /* out of memory while noting fields                    */
} side;

static void note(void *ctx, const ndl_field *f)
{
    side  *s = (side *)ctx;
    field *x;
    if (s->nfields == s->capfields) {
        size_t want = s->capfields ? s->capfields * 2 : 256;
        field *nf   = (field *)realloc(s->fields, want * sizeof *nf);
        if (nf == NULL) {
            s->broken = 1;
            return;
        }
        s->fields    = nf;
        s->capfields = want;
    }
    x = &s->fields[s->nfields++];
    memset(x, 0, sizeof *x);
    x->area     = f->area;
    x->offset   = f->offset;        /* still an offset in the segment; fixed in finish() */
    x->nbytes   = f->nbytes;
    x->raw_kind = f->kind;
    x->value    = f->addend;
    if (f->kind == NDL_FIELD_SYMBOL) {
        unsigned n = f->name_len < sizeof x->name - 1 ? f->name_len : (unsigned)sizeof x->name - 1;
        memcpy(x->name, f->name, n);
        x->name[n] = 0;
    }
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* Load one object file alone. Returns 0, or -1 with a message printed. */
static int load_side(side *s, const char *path, const char *who)
{
    size_t      len = 0, i;
    uint8_t    *buf = read_file(path, &len);
    ndl_domain  seg;
    int         rc;

    memset(s, 0, sizeof *s);
    if (buf == NULL) {
        printf("    cannot read %s\n", path);
        return -1;
    }
    s->linker = ndl_create(NULL, NULL);
    if (s->linker == NULL) {
        free(buf);
        return -1;
    }
    s->prog_base = ndl_program_address(s->linker);
    s->data_base = ndl_data_address(s->linker);
    ndl_watch_fields(s->linker, note, s);
    /* An nd500-as object starts with its magic number; anything else is NRF. Our objects
     * count as PLANC, as the real compiler's modules say of themselves in BEG. */
    if (len >= 4 && buf[0] == 0 && buf[1] == 0 && buf[2] == 1 && buf[3] == 9)
        rc = ndl_load_aout(s->linker, who, buf, len, NRF_LANG_PLANC);
    else
        rc = ndl_load(s->linker, who, buf, len, NDL_LOAD);
    if (rc != 0 || s->broken) {
        printf("    the loader refused the %s object: %s\n", who,
               s->broken ? "out of memory" : ndl_error(s->linker));
        free(buf);
        return -1;
    }
    ndl_segments(s->linker, &seg);
    s->prog_len = ndl_program_address(s->linker) - s->prog_base;
    s->data_len = ndl_data_address(s->linker) - s->data_base;
    s->prog     = (uint8_t *)calloc(1, s->prog_len + 8);
    s->data     = (uint8_t *)calloc(1, s->data_len + 8);
    if (s->prog == NULL || s->data == NULL) {
        free(buf);
        return -1;
    }
    /* bytes never loaded are zero in the loader's segments, and stay zero here */
    for (i = 0; i < s->prog_len; i++)
        if (NDL_OFFSET_OF(s->prog_base) + i < seg.program_size)
            s->prog[i] = seg.program[NDL_OFFSET_OF(s->prog_base) + i];
    for (i = 0; i < s->data_len; i++)
        if (NDL_OFFSET_OF(s->data_base) + i < seg.data_size)
            s->data[i] = seg.data[NDL_OFFSET_OF(s->data_base) + i];

    /* The fields: what each points at. */
    for (i = 0; i < s->nfields; i++) {
        field         *x    = &s->fields[i];
        const uint8_t *area = x->area == 'P' ? s->prog : s->data;
        uint32_t       base = x->area == 'P' ? s->prog_base : s->data_base;
        uint32_t       alen = x->area == 'P' ? s->prog_len : s->data_len;

        x->offset -= NDL_OFFSET_OF(base);
        if (x->raw_kind == NDL_FIELD_PROGRAM || x->raw_kind == NDL_FIELD_DATA) {
            if (x->nbytes != 4 || x->offset + 4 > alen) {
                printf("    %s object: an address field at %c %loB lies outside its area\n",
                       who, x->area, (unsigned long)x->offset);
                free(buf);
                return -1;
            }
            x->target = x->raw_kind == NDL_FIELD_PROGRAM ? 'P' : 'D';
            x->value  = be32(area + x->offset) -
                        (x->target == 'P' ? s->prog_base : s->data_base);
        } else {
            /* a symbol: one the file defines itself is an address inside the file */
            size_t         k;
            const uint8_t *nm;
            unsigned       nl;
            int            defined, is_data;
            uint32_t       value;
            x->target = 'S';
            for (k = 0; ndl_symbol_at(s->linker, k, &nm, &nl, &defined, &is_data, &value); k++) {
                if (!defined || nl != strlen(x->name) || memcmp(nm, x->name, nl) != 0)
                    continue;
                x->target = is_data ? 'D' : 'P';
                x->value  = value + x->value - (is_data ? s->data_base : s->prog_base);
                x->name[0] = 0;
                break;
            }
        }
    }

    /* The names the file defines, and the start address. */
    {
        size_t         k, n = 0;
        const uint8_t *nm;
        unsigned       nl;
        int            defined, is_data;
        uint32_t       value;
        for (k = 0; ndl_symbol_at(s->linker, k, &nm, &nl, &defined, &is_data, &value); k++)
            n += defined ? 1u : 0u;
        s->globals = (global *)calloc(n + 1, sizeof *s->globals);
        if (s->globals == NULL) {
            free(buf);
            return -1;
        }
        for (k = 0; ndl_symbol_at(s->linker, k, &nm, &nl, &defined, &is_data, &value); k++) {
            global *g;
            if (!defined)
                continue;
            g = &s->globals[s->nglobals++];
            if (nl > sizeof g->name - 1)
                nl = (unsigned)sizeof g->name - 1;
            memcpy(g->name, nm, nl);
            g->area   = is_data ? 'D' : 'P';
            g->offset = value - (is_data ? s->data_base : s->prog_base);
        }
        s->has_start = ndl_start_address(s->linker, &value);
        if (s->has_start)
            s->start = value - s->prog_base;
    }
    free(buf);      /* the loader keeps no pointer into the file after a load */
    return 0;
}

static void free_side(side *s)
{
    if (s->linker)
        ndl_destroy(s->linker);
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
        if (s->fields[i].area == area && s->fields[i].offset == offset)
            return &s->fields[i];
    return NULL;
}

/* ------------------------------------------------------------------------------------ */
/* The real compiler's listing: which source line a place belongs to                     */
/* ------------------------------------------------------------------------------------ */

typedef struct {
    char     area;      /* 'P' or 'D' */
    uint32_t offset;    /* in the area of the whole file */
    int      line;
} list_place;

typedef struct {
    char       *text;       /* the listing */
    list_place *places;
    size_t      nplaces;
    char      **source;     /* source[n] = text of source line n, or NULL */
    int         nsource;
} listing;

/*
 * The listing has two kinds of line (docs/be-nd500/code-patterns.md section 0):
 *
 *     "     5            p =: g"                       source line 5
 *     "                   5    6B: (LDI,2) W MOVE ..." an NRF group that belongs to
 *                                                      source line 5, loaded at 6B
 *
 * The address is the one of the mode the object is in: (PMO program, (DMO data, and after
 * (FMO a place that is being patched, which is not a new place. Each module counts its
 * addresses from 0 again ((BEG); the modules of a file follow each other in the areas,
 * the data of each starting on a multiple of four (link.h, NDL_DATA_ALIGNMENT).
 */
static void read_listing(listing *L, const char *path)
{
    size_t   len = 0, cap = 0;
    char    *p, *text = (char *)read_file(path, &len);
    char     mode = 'D';
    uint32_t base_p = 0, base_d = 0, last_p = 0, last_d = 0;
    int      modules = 0;

    memset(L, 0, sizeof *L);
    if (text == NULL)
        return;
    L->text    = text;
    L->nsource = 0;
    for (p = text; *p;) {
        char *eol = strchr(p, '\n'), *q = p, *digits;
        long  first;
        if (eol) {
            *eol = 0;
            if (eol > p && eol[-1] == '\r')     /* the listing has CR LF line ends */
                eol[-1] = 0;
        }
        while (*q == ' ')
            q++;
        digits = q;
        first  = strtol(q, &q, 10);
        if (q != digits && (*q == ' ' || *q == 0)) {
            char *r = q, *addr;
            unsigned long a;
            while (*r == ' ')
                r++;
            addr = r;
            a    = strtoul(r, &r, 8);
            if (r != addr && r[0] == 'B' && r[1] == ':' && r[2] == ' ') {
                /* a group line */
                const char *g = r + 3;
                if (strncmp(g, ". ", 2) == 0)
                    g += 2;
                if (strncmp(g, "(BEG", 4) == 0) {
                    if (modules++ > 0) {
                        base_p += last_p;
                        base_d  = (base_d + last_d + 3u) & ~3u;
                    }
                    last_p = last_d = 0;
                    mode   = 'P';
                } else {
                    if (mode == 'P')
                        last_p = (uint32_t)a;
                    else if (mode == 'D')
                        last_d = (uint32_t)a;
                    if (mode != 'F' && strncmp(g, "(PMO", 4) != 0 && strncmp(g, "(DMO", 4) != 0 &&
                        strncmp(g, "(FMO", 4) != 0 && strncmp(g, "(END", 4) != 0) {
                        if (L->nplaces == cap) {
                            cap       = cap ? cap * 2 : 256;
                            L->places = (list_place *)realloc(L->places, cap * sizeof *L->places);
                            if (L->places == NULL) {
                                L->nplaces = 0;
                                return;
                            }
                        }
                        L->places[L->nplaces].area   = mode;
                        L->places[L->nplaces].offset = (mode == 'P' ? base_p : base_d) + (uint32_t)a;
                        L->places[L->nplaces].line   = (int)first;
                        L->nplaces++;
                    }
                    if (strncmp(g, "(PMO", 4) == 0)
                        mode = 'P';
                    else if (strncmp(g, "(DMO", 4) == 0)
                        mode = 'D';
                    else if (strncmp(g, "(FMO", 4) == 0)
                        mode = 'F';
                }
            } else if (first > 0 && first < 100000) {
                /* a source line */
                if (first >= L->nsource) {
                    int    want = (int)first + 64, i;
                    char **ns   = (char **)realloc(L->source, (size_t)want * sizeof *ns);
                    if (ns != NULL) {
                        for (i = L->nsource; i < want; i++)
                            ns[i] = NULL;
                        L->source  = ns;
                        L->nsource = want;
                    }
                }
                if (first < L->nsource) {
                    while (*q == ' ')
                        q++;
                    L->source[first] = q;
                }
            }
        }
        if (!eol)
            break;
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
    size_t   i;
    int      line = 0;
    uint32_t best = 0;
    int      have = 0;
    for (i = 0; i < L->nplaces; i++) {
        const list_place *pl = &L->places[i];
        if (pl->area != area || pl->offset > offset)
            continue;
        if (!have || pl->offset >= best) {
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

static const char *assembler, *disassembler;
static int         have_dis;

typedef struct {
    int      differs;
    uint32_t offset;
    char     why[760];
} verdict;

static void describe(const field *f, char *buf, size_t cap)
{
    if (f == NULL)
        snprintf(buf, cap, "plain bytes");
    else if (f->target == 'S')
        snprintf(buf, cap, "address of %s+%ld", f->name, (long)(int32_t)f->value);
    else
        snprintf(buf, cap, "address of %s %loB", f->target == 'P' ? "program" : "data",
                 (unsigned long)f->value);
}

/* Compare one area (the rules are at the head of this file). */
static void compare_area(const side *real, const side *ours, char area, verdict *v)
{
    const uint8_t *rb = area == 'P' ? real->prog : real->data;
    const uint8_t *ob = area == 'P' ? ours->prog : ours->data;
    uint32_t       rl = area == 'P' ? real->prog_len : real->data_len;
    uint32_t       ol = area == 'P' ? ours->prog_len : ours->data_len;
    uint32_t       i, n = rl < ol ? rl : ol;

    memset(v, 0, sizeof *v);
    for (i = 0; i < n;) {
        const field *rf = field_at(real, area, i), *of = field_at(ours, area, i);
        if (rf || of) {
            char a[300], b[300];
            if (!rf || !of || rf->nbytes != of->nbytes || rf->target != of->target ||
                rf->value != of->value || strcmp(rf->name, of->name) != 0) {
                describe(rf, a, sizeof a);
                describe(of, b, sizeof b);
                v->differs = 1;
                v->offset  = i;
                snprintf(v->why, sizeof v->why, "real: %s; ours: %s", a, b);
                return;
            }
            i += rf->nbytes;
            continue;
        }
        if (rb[i] != ob[i]) {
            v->differs = 1;
            v->offset  = i;
            snprintf(v->why, sizeof v->why, "real: byte %02X; ours: byte %02X", rb[i], ob[i]);
            return;
        }
        i++;
    }
    if (rl == ol)
        return;
    v->differs = 1;
    v->offset  = n;
    snprintf(v->why, sizeof v->why, "real: the area is %lu bytes long; ours: %lu bytes",
             (unsigned long)rl, (unsigned long)ol);
}

/* The start address and the names defined for other files. */
static void compare_names(const side *real, const side *ours, verdict *v)
{
    size_t i, k;
    memset(v, 0, sizeof *v);
    if (real->has_start != ours->has_start || (real->has_start && real->start != ours->start)) {
        v->differs = 1;
        snprintf(v->why, sizeof v->why, "main start address - real: %s %loB; ours: %s %loB",
                 real->has_start ? "program" : "none", (unsigned long)real->start,
                 ours->has_start ? "program" : "none", (unsigned long)ours->start);
        return;
    }
    for (i = 0; i < real->nglobals; i++) {
        const global *g = &real->globals[i];
        for (k = 0; k < ours->nglobals; k++)
            if (strcmp(ours->globals[k].name, g->name) == 0)
                break;
        if (k == ours->nglobals || ours->globals[k].area != g->area ||
            ours->globals[k].offset != g->offset) {
            v->differs = 1;
            if (k == ours->nglobals)
                snprintf(v->why, sizeof v->why, "the real object defines %s (%c %loB); ours "
                         "does not", g->name, g->area, (unsigned long)g->offset);
            else
                snprintf(v->why, sizeof v->why, "%s - real: %c %loB; ours: %c %loB", g->name,
                         g->area, (unsigned long)g->offset, ours->globals[k].area,
                         (unsigned long)ours->globals[k].offset);
            return;
        }
    }
    for (k = 0; k < ours->nglobals; k++) {
        for (i = 0; i < real->nglobals; i++)
            if (strcmp(real->globals[i].name, ours->globals[k].name) == 0)
                break;
        if (i == real->nglobals) {
            v->differs = 1;
            snprintf(v->why, sizeof v->why, "our object defines %s; the real one does not",
                     ours->globals[k].name);
            return;
        }
    }
}

static void show_bytes(const char *who, const uint8_t *b, uint32_t len, uint32_t at)
{
    uint32_t from = at >= 8 ? at - 8 : 0, to = at + 16 < len ? at + 16 : len, i;
    printf("      %s %6loB:", who, (unsigned long)from);
    for (i = from; i < to; i++)
        printf("%s%02X", i == at ? " >" : " ", b[i]);
    printf("\n");
}

/* Print the instructions around `at` out of a disassembly made by nd500-dis from the raw
 * program bytes (lines "HHHHHHHH: bytes  text"). */
static void show_instructions(const char *who, const char *work, const char *tag,
                              const uint8_t *prog, uint32_t len, uint32_t at)
{
    char   path[1100], dis[1100], *text, *p, *lines[6];
    size_t tlen = 0;
    int    n = 0, after = 0, i;

    if (!have_dis) {
        printf("      %s: no instructions shown, nd500-dis was not found\n", who);
        return;
    }
    snprintf(path, sizeof path, "%s.%s.pseg", work, tag);
    snprintf(dis, sizeof dis, "%s.%s.dis", work, tag);
    if (write_file(path, prog, len) != 0 ||
        run("\"%s\" -a -x -noansi \"%s\" > \"%s\" 2>&1", disassembler, path, dis) != 0 ||
        (text = (char *)read_file(dis, &tlen)) == NULL) {
        printf("      %s: nd500-dis gave nothing for %s\n", who, path);
        return;
    }
    /* keep the three lines before the place and print three after it */
    for (p = text; *p;) {
        char         *eol = strchr(p, '\n'), *end;
        unsigned long a;
        if (eol)
            *eol = 0;
        a = strtoul(p, &end, 16);
        if (end == p + 8 && *end == ':') {
            if (a <= at) {
                if (n == 4) {
                    lines[0] = lines[1];
                    lines[1] = lines[2];
                    lines[2] = lines[3];
                    n        = 3;
                }
                lines[n++] = p;
            } else {
                if (after == 0)
                    for (i = 0; i < n; i++)
                        printf("      %s %s%s\n", who, i == n - 1 ? "> " : "  ", lines[i]);
                if (after++ < 3)
                    printf("      %s   %s\n", who, p);
                else
                    break;
            }
        }
        if (!eol)
            break;
        p = eol + 1;
    }
    if (after == 0)
        for (i = 0; i < n; i++)
            printf("      %s %s%s\n", who, i == n - 1 ? "> " : "  ", lines[i]);
    free(text);
}

static void report(const char *name, const char *work, char area, const verdict *v,
                   const side *real, const side *ours, const listing *L)
{
    int line = line_of(L, area, v->offset);
    printf("    %s, %s area, offset %loB (%lu): %s\n", name, area == 'P' ? "program" : "data",
           (unsigned long)v->offset, (unsigned long)v->offset, v->why);
    if (line > 0 && line < L->nsource && L->source[line])
        printf("      source line %d: %s\n", line, L->source[line]);
    else if (line > 0)
        printf("      source line %d\n", line);
    show_bytes("real", area == 'P' ? real->prog : real->data,
               area == 'P' ? real->prog_len : real->data_len, v->offset);
    show_bytes("ours", area == 'P' ? ours->prog : ours->data,
               area == 'P' ? ours->prog_len : ours->data_len, v->offset);
    if (area == 'P') {
        show_instructions("real", work, "real", real->prog, real->prog_len, v->offset);
        show_instructions("ours", work, "ours", ours->prog, ours->prog_len, v->offset);
    }
}

/* ------------------------------------------------------------------------------------ */
/* The lists and the probes                                                              */
/* ------------------------------------------------------------------------------------ */

enum { MATCHES = 1, DIFFERS = 0, BROKEN = -1 };


/* One probe. `detail` 1: print the full report of what differs. *first gets one line that
 * says where the first difference is. */
static int one_probe(const char *probe, int detail, char *first, size_t cap)
{
    const char *name = strrchr(probe, '/');
    char        src[1024], dir[1024], work[1024], golden[1024], list[1024], obj[1100], log[1100];
    side        real, ours;
    listing     L;
    verdict     vd, vp, vn;
    int         result;

    name = name ? name + 1 : probe;
    first[0] = 0;
    snprintf(src, sizeof src, "%s/%s.PLNC", BYTES_PROBE_DIR, probe);
    snprintf(dir, sizeof dir, "%s/%.*s", BYTES_PROBE_DIR, (int)(name - probe), probe);
    snprintf(work, sizeof work, "%s/%s", BYTES_WORK_DIR, name);
    snprintf(golden, sizeof golden, "%s/golden/%s.NRF", BYTES_DATA_DIR, name);
    snprintf(list, sizeof list, "%s/golden/%s.LIST", BYTES_DATA_DIR, name);
    snprintf(obj, sizeof obj, "%s.o", work);

    /* a file the source asks for is looked for beside the probe (the MON-CALL-NAMES file
     * of a MONITOR_CALL with a name) and among the include files of the corpus programs
     * (tests/corpus/include) */
    snprintf(log, sizeof log, "%s.plancc.log", work);
    if (run("\"%s\" -I \"%s\" -I \"%s/../corpus/include\" \"%s\" -o \"%s.s\" > \"%s\" 2>&1",
            BYTES_PLANCC, dir, BYTES_PROBE_DIR, src, work, log) != 0) {
        snprintf(first, cap, "plancc did not compile it (%s)", log);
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
    snprintf(log, sizeof log, "%s.as.log", work);
    if (run("\"%s\" -L -o \"%s\" \"%s.s\" > \"%s\" 2>&1", assembler, obj, work, log) != 0) {
        snprintf(first, cap, "nd500-as failed on the text plancc wrote (%s.s)", work);
        return BROKEN;
    }
    if (load_side(&real, golden, "real") != 0) {
        snprintf(first, cap, "the real object %s could not be loaded", golden);
        free_side(&real);
        return BROKEN;
    }
    if (load_side(&ours, obj, "our") != 0) {
        snprintf(first, cap, "our object %s could not be loaded", obj);
        free_side(&real);
        free_side(&ours);
        return BROKEN;
    }
    read_listing(&L, list);

    compare_area(&real, &ours, 'D', &vd);
    compare_area(&real, &ours, 'P', &vp);
    compare_names(&real, &ours, &vn);
    result = vd.differs || vp.differs || vn.differs ? DIFFERS : MATCHES;
    if (result == DIFFERS) {
        const verdict *v = vd.differs ? &vd : vp.differs ? &vp : &vn;
        char           area = vd.differs ? 'D' : 'P';
        if (vd.differs || vp.differs)
            snprintf(first, cap, "%s %loB, line %d: %s", vd.differs ? "data" : "program",
                     (unsigned long)v->offset, line_of(&L, area, v->offset), v->why);
        else
            snprintf(first, cap, "names: %s", v->why);
        if (detail) {
            if (vd.differs)
                report(name, work, 'D', &vd, &real, &ours, &L);
            if (vp.differs)
                report(name, work, 'P', &vp, &real, &ours, &L);
            if (vn.differs) {
                size_t k;
                printf("    %s, names: %s\n", name, vn.why);
                for (k = 0; k < real.nglobals; k++)
                    printf("      real defines %s = %c %loB\n", real.globals[k].name,
                           real.globals[k].area, (unsigned long)real.globals[k].offset);
                for (k = 0; k < ours.nglobals; k++)
                    printf("      ours defines %s = %c %loB\n", ours.globals[k].name,
                           ours.globals[k].area, (unsigned long)ours.globals[k].offset);
            }
            printf("      sizes - real: program %lu, data %lu; ours: program %lu, data %lu\n",
                   (unsigned long)real.prog_len, (unsigned long)real.data_len,
                   (unsigned long)ours.prog_len, (unsigned long)ours.data_len);
        }
    }
    free_listing(&L);
    free_side(&real);
    free_side(&ours);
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
    size_t      n = strlen(id);
    const char *p = bugs;

    while (p && *p) {
        const char *q = p;
        if (*q == '#') {
            while (*q == '#')
                q++;
            if (*q == ' ' && strncmp(q + 1, id, n) == 0 && strncmp(q + 1 + n, " - ", 3) == 0)
                return 1;
        }
        p = strchr(p, '\n');
        if (p)
            p++;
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
    int         cited = 0;

    while (p && (p = strstr(p, mark)) != NULL) {
        char   id[16];
        size_t n = 0;
        p += sizeof mark - 1;
        if (*p < 'A' || *p > 'Z')
            continue;
        id[n++] = *p++;
        while (*p >= '0' && *p <= '9' && n + 1 < sizeof id)
            id[n++] = *p++;
        id[n] = 0;
        if (n < 2)
            continue;
        cited++;
        if (!bugs_has_entry(bugs, id)) {
            snprintf(why, cap, "it cites BUGS.md %s and BUGS.md has no entry with that "
                     "heading", id);
            return 0;
        }
    }
    if (!cited) {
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
    FILE  *f = fopen(BYTES_BUGS_FILE, "rb");
    char  *text = NULL;
    size_t len = 0, cap = 0, got;

    if (f == NULL)
        return NULL;
    do {
        char *bigger;
        cap = cap ? cap * 2 : 65536;
        bigger = realloc(text, cap + 1);
        if (bigger == NULL) {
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
    char        path[1024], line[1024], first[900];
    const char *detail_env = getenv("BYTES_DETAIL");
    FILE       *f;

    snprintf(path, sizeof path, "%s/%s", BYTES_DATA_DIR, file);
    f = fopen(path, "r");
    if (f == NULL) {
        printf("FAILED  cannot read the list %s\n", path);
        (*failed)++;
        return -1;
    }
    while (fgets(line, sizeof line, f)) {
        char       *rest, *name;
        int         r, detail;
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == 0 || line[0] == '#')
            continue;
        rest = strchr(line, ' ');
        if (rest)
            *rest++ = 0;
        name = strrchr(line, '/');
        name = name ? name + 1 : line;
        if (is_open) {
            char why[200];
            if (!cause_is_written_up(rest ? rest : "", bugs, why, sizeof why)) {
                printf("FAILED  %s: its line in tests/bytes/OPEN is not backed by BUGS.md: %s\n",
                       name, why);
                (*failed)++;
                continue;
            }
        }
        detail = detail_env && (strcmp(detail_env, "all") == 0 || strcmp(detail_env, name) == 0);
        /* a probe that must match and does not: always the full report. Tried without
         * it first, because most probes of that list match. */
        r = one_probe(line, detail, first, sizeof first);
        if (r == BROKEN) {
            printf("FAILED  %s: %s\n", name, first);
            (*failed)++;
        } else if (!is_open && r == MATCHES) {
            printf("match   %s\n", name);
            (*matched)++;
        } else if (!is_open) {
            printf("FAILED  %s: it is in tests/bytes/MATCH and its bytes are not the real "
                   "compiler's\n", name);
            if (!detail)
                one_probe(line, 1, first, sizeof first);
            (*failed)++;
        } else if (r == MATCHES) {
            printf("FAILED  %s: it matches now - move its line from tests/bytes/OPEN to "
                   "tests/bytes/MATCH\n", name);
            (*failed)++;
        } else {
            printf("open    %s: %s\n", name, first);
            (*open)++;
        }
    }
    fclose(f);
    return 0;
}

int main(void)
{
    int   matched = 0, open = 0, failed = 0;
    char *bugs;

    assembler    = getenv("ND500_AS");
    disassembler = getenv("ND500_DIS");
    if (assembler == NULL || assembler[0] == 0)
        assembler = "nd500-as";
    if (disassembler == NULL || disassembler[0] == 0)
        disassembler = "nd500-dis";
    if (run("command -v \"%s\" > /dev/null 2>&1", assembler) != 0) {
        printf("NOT RUN: the nd500-as assembler was not found (on the PATH, or named by\n"
               "ND500_AS). No probe was compared with the real compiler's bytes. NOTHING WAS\n"
               "TESTED and nothing counts as passed.\n");
        return NOT_RUN;
    }
    have_dis = run("command -v \"%s\" > /dev/null 2>&1", disassembler) == 0;

    if (cited_entry_self_check() != 0) {
        printf("FAILED  the check that a cited BUGS.md entry exists gives wrong answers on "
               "its own made-up text\n");
        failed++;
    }
    bugs = read_bugs_file();
    if (bugs == NULL) {
        printf("FAILED  cannot read BUGS.md at the top of the source tree: no cause of "
               "tests/bytes/OPEN can be checked\n");
        return 1;
    }
    run_list("MATCH", 0, bugs, &matched, &open, &failed);
    run_list("OPEN", 1, bugs, &matched, &open, &failed);
    free(bugs);

    printf("%d probes: %d match the real compiler byte for byte, %d open (named in "
           "tests/bytes/OPEN, not passed), %d failed\n",
           matched + open + failed, matched, open, failed);
    return failed ? 1 : 0;
}
