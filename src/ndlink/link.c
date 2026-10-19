/*
 * link.c - the loader. See link.h for the idea and nrf.h for the file format.
 *
 * Sources, and how they are cited in the comments:
 *   LM nnnn   ND Linker User Guide and Reference Manual, ND-860289-2 EN, line nnnn of the
 *             Markdown copy in the NDInsight repository (Reference-Manuals/).
 *   NRF.md    NDInsight SINTRAN/File-Formats/NRF-FILE-FORMAT.md.
 *   measured  seen in a real file or in the output of the real ND Linker B01; the evidence
 *             is in docs/ndlink/measurements.md.
 *
 * Rule of this file: a group is either done the way the manual says, or the link stops
 * with a message. Where the manual leaves a point open and no real file settles it, the
 * link stops and BUGS.md names the case.
 */
#include "link.h"
#include "aout.h"
#include "linkinfo.h"
#include "nrf.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------------------------ */
/* Data                                                                                  */
/* ------------------------------------------------------------------------------------ */

/* The three load modes, LM 8087. */
enum mode
{
    MODE_PROGRAM,
    MODE_DATA,
    MODE_FREE
};

/* One segment being built. */
struct area
{
    uint8_t *bytes;   /* the segment from byte 0; bytes never loaded are zero          */
    uint8_t *pending; /* 1 for a byte that waits for a symbol to be defined            */
    size_t cap;       /* bytes allocated in both arrays                                */
    uint32_t top;     /* one past the highest byte any group has touched               */
    uint32_t space;   /* how large the segment may get, NDL_PROGRAM_SPACE / _DATA_SPACE */
    const char *name; /* "program" or "data", for messages                             */
    char letter;      /* 'P' or 'D', as in the real linker's "P01" / "D01"             */
};

/* One name in the symbol table (LM 8098). */
struct symbol
{
    uint8_t *name; /* not a C string: any byte may be in a name (NRF.md 64-65)        */
    unsigned len;
    int live; /* 0 after RMV took it out of the table                            */
    int defined;
    int is_data; /* defined by DDF (1) or by DEF (0); only valid when defined       */
    uint32_t value;
    unsigned waiting; /* references that wait for the definition                         */
    int any_kind;     /* 1 if one of them came out of an nd500-as object (REF_ANY)       */
};

/* For fixup.data_ref: a reference that may be to a program or to a data symbol. */
#define REF_ANY (-1)

/* A reference to a symbol that was not defined when the REF or DRF group was loaded. */
struct fixup
{
    size_t sym;
    struct area *area;
    uint32_t offset; /* byte offset in the segment                                  */
    unsigned nbytes; /* 4, or NL of the reference (LM 8280-8281)                    */
    uint32_t addend; /* the numeric value of the reference (LM 8285)                */
    int data_ref;    /* made by DRF (1) or REF (0), or REF_ANY from an a.out object */
    int open;        /* 1 until it has been filled in                               */
};

struct ndl_linker
{
    FILE *messages;
    FILE *verbose;
    char err[600];

    struct area program;
    struct area data;

    uint32_t pp; /* LM 8093-8095; full ND-500 addresses                     */
    uint32_t dp;
    uint32_t xp;
    enum mode mode;
    struct area *free_area; /* the area XP points into while in free mode              */

    struct symbol *syms;
    size_t nsyms;
    size_t capsyms;
    struct fixup *fixups;
    size_t nfixups;
    size_t capfixups;

    /*
     * THE SYMBOL TABLE AS THE REAL LINKER KEEPS IT
     *
     * `syms` and `fixups` above are what THIS loader works with: which names are defined,
     * which places wait. `table` is the same knowledge in the form ND Linker B01 has it in
     * its memory - one entry per waiting place, one per definition, in blocks that are
     * used again - and it is there for one purpose: the link information area of the
     * domain file is written out of it, and its bytes follow from where every entry lies
     * (linkinfo.h). Every place below that enters, defines or removes a name does the
     * same to `table`, in the same order; nothing is ever read back from it to decide
     * what is loaded.
     */
    lit_table *table;
    unsigned file_segment; /* the segment the domain file is for the real linker     */
    uint8_t *link_info;    /* the area built at close; freed by ndl_destroy          */

    /* The undefined entries in the order the real linker lists them when the domain is
     * closed (ndl_close, "THE LIST OF UNDEFINED ENTRIES AT CLOSE"). Made at close, freed
     * by ndl_destroy. The names point into `table`. */
    struct listed
    {
        const uint8_t *name;
        unsigned len;
        unsigned kind;  /* 07B of the entry: 01H, 03H, 05H or 07H (linkinfo.h)     */
        uint32_t place; /* the full address of the waiting place                   */
    } *listed;
    size_t nlisted;
    size_t caplisted;

    int have_msa; /* a main start address has been seen                      */
    uint32_t msa;
    unsigned msa_language;
    uint32_t language_mask;
    int loaded_modules;
    int closed;

    /* The file being loaded. */
    const char *fname;
    const uint8_t *buf;
    size_t len;

    /* The module being loaded. */
    unsigned mod_language;
    int lib_zone;       /* 1 from BEG until the first group that is not LIB/PMO/DMO */
    int compound_depth; /* MIS CGR0 seen and not yet closed by MIS CGR1            */
    int mis_op;         /* MIS ADD/SUB/MUL/DIV waiting for the next reference, or 0 */
    uint8_t machine;    /* the first non-zero 4th BEG byte (read_beg)              */
    uint8_t os_id;      /* the first non-zero 5th BEG byte                         */
    size_t *mod_libs;   /* symbols named in this module's LIB groups               */
    size_t nmod_libs;
    size_t capmod_libs;

    /* Who is told about every address field that is loaded (ndl_watch_fields). */
    ndl_field_note *note;
    void *note_ctx;
};

/* ------------------------------------------------------------------------------------ */
/* Small helpers                                                                         */
/* ------------------------------------------------------------------------------------ */

static int fail(ndl_linker *l, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(l->err, sizeof l->err, fmt, ap);
    va_end(ap);
    return -1;
}

/* A failure at a place in the current file. */
static int fail_at(ndl_linker *l, size_t offset, const char *fmt, ...)
{
    va_list ap;
    int n;
    n = snprintf(l->err, sizeof l->err, "%s: offset %" PRIX64 "H: ", l->fname ? l->fname : "?",
                 (uint64_t)offset);
    if (n < 0 || (size_t)n >= sizeof l->err)
    {
        return -1;
    }
    va_start(ap, fmt);
    vsnprintf(l->err + n, sizeof l->err - (size_t)n, fmt, ap);
    va_end(ap);
    return -1;
}

const char *ndl_error(const ndl_linker *l)
{
    return l->err;
}

/* A symbol name made printable, into a static buffer. Only for messages. */
static const char *show_name(const uint8_t *name, unsigned len)
{
    static char text[80];
    unsigned i;
    unsigned n = 0;
    for (i = 0; i < len && n + 5 < sizeof text; i++)
    {
        if (name[i] >= 0x20 && name[i] < 0x7F)
        {
            text[n++] = (char)name[i];
        }
        else
        {
            n += (unsigned)snprintf(text + n, sizeof text - n, "\\%03o", name[i]);
        }
    }
    text[n] = '\0';
    return text;
}

/*
 * MSG: "During loading, the ASCII string in the symbolic field is printed on the output
 * device. The character $ (ASCII 36D) is converted to carriage return and line feed."
 * (LM 8398). Here a line ends with a plain new line.
 */
static void print_message(ndl_linker *l, const nrf_group *g)
{
    unsigned k;
    if (l->messages == NULL)
    {
        return;
    }
    for (k = 0; k < g->sl; k++)
    {
        fputc(g->sym[k] == '$' ? '\n' : (g->sym[k] & 0x7F), l->messages);
    }
}

static struct area *current_area(ndl_linker *l)
{
    if (l->mode == MODE_PROGRAM)
    {
        return &l->program;
    }
    if (l->mode == MODE_DATA)
    {
        return &l->data;
    }
    return l->free_area;
}

/* BP: "the same as PP, DP, or XP, depending on the current mode" (LM 8096). */
static uint32_t *current_pointer(ndl_linker *l)
{
    if (l->mode == MODE_PROGRAM)
    {
        return &l->pp;
    }
    if (l->mode == MODE_DATA)
    {
        return &l->dp;
    }
    return &l->xp;
}

/*
 * Find the `n` bytes at address `addr` in the current area and make sure the area has
 * room for them. Sets *area and *offset.
 */
static int locate(ndl_linker *l, size_t at, uint32_t addr, uint32_t n, struct area **area,
                  uint32_t *offset)
{
    struct area *a = current_area(l);
    uint32_t off = NDL_OFFSET_OF(addr);

    /* Only the default segment exists (link.h, NDL_DEFAULT_SEGMENT). An address in any
     * other segment cannot be loaded here, for example after an SLA to an address with
     * other segment bits. */
    if (NDL_SEGMENT_OF(addr) != NDL_DEFAULT_SEGMENT)
    {
        return fail_at(l, at, "load address %" PRIX64 "H is in segment %u; only segment %u is open",
                       (uint64_t)addr, NDL_SEGMENT_OF(addr), NDL_DEFAULT_SEGMENT);
    }
    if (n > a->space || off > a->space - n)
    {
        return fail_at(l, at,
                       "the %s segment grows past the %" PRIu64 " bytes it has in the domain "
                       "file (SET-SEGMENT-SIZE is not in ndlink)",
                       a->name, (uint64_t)a->space);
    }
    if ((size_t)off + n > a->cap)
    {
        size_t want = a->cap ? a->cap : 4096;
        uint8_t *nb;
        uint8_t *np;
        while (want < (size_t)off + n)
        {
            want *= 2;
        }
        nb = (uint8_t *)realloc(a->bytes, want);
        if (nb == NULL)
        {
            return fail(l, "out of memory");
        }
        a->bytes = nb;
        np = (uint8_t *)realloc(a->pending, want);
        if (np == NULL)
        {
            return fail(l, "out of memory");
        }
        a->pending = np;
        memset(a->bytes + a->cap, 0, want - a->cap);
        memset(a->pending + a->cap, 0, want - a->cap);
        a->cap = want;
    }
    if (off + n > a->top)
    {
        a->top = off + n;
    }
    *area = a;
    *offset = off;
    return 0;
}

/*
 * BYTES THAT WAIT FOR A SYMBOL ARE ORDINARY BYTES
 *
 * Rule: a group that loads, adds to or refers over the bytes of a place that waits for an
 *   undefined symbol is carried out like any other; the place keeps the new bytes in a
 *   domain closed with the name still undefined, and a second reference over the same
 *   place gets an entry of its own.
 * Evidence: hand-made files N5A to N5R (tests/ndlink/order, BUGS.md N5), loaded by ND
 *   Linker B01 and compared whole.
 */

/* Store `n` bytes at BP and move BP past them. */
static int load_bytes(ndl_linker *l, size_t at, const uint8_t *src, uint32_t n)
{
    struct area *a;
    uint32_t off;
    uint32_t *bp = current_pointer(l);

    if (n == 0)
    {
        return 0;
    }
    if (locate(l, at, *bp, n, &a, &off) != 0)
    {
        return -1;
    }
    memcpy(a->bytes + off, src, n);
    *bp += n;
    return 0;
}

/* Write `value` into `n` bytes, most significant byte first (ND-500 byte order). */
static void put_be(uint8_t *dst, unsigned n, uint32_t value)
{
    unsigned i;
    for (i = 0; i < n; i++)
    {
        unsigned shift = 8u * (n - 1u - i);
        dst[i] = shift < 32u ? (uint8_t)(value >> shift) : 0u;
    }
}

/* Tell the watcher, if there is one, about an address field (link.h, ndl_watch_fields). */
static void note_field(ndl_linker *l, const struct area *a, uint32_t off, unsigned nbytes, int kind,
                       const uint8_t *name, unsigned name_len, uint32_t addend)
{
    ndl_field f;
    if (l->note == NULL)
    {
        return;
    }
    f.area = a->letter;
    f.offset = off;
    f.nbytes = nbytes;
    f.kind = kind;
    f.name = name;
    f.name_len = name_len;
    f.addend = addend;
    l->note(l->note_ctx, &f);
}

/* Store a four-byte address at BP and move BP past it (APA and ADA). `kind` says which
 * of the two it is, for the watcher. */
static int load_address(ndl_linker *l, size_t at, uint32_t value, int kind)
{
    uint8_t b[4];
    struct area *a = current_area(l);
    uint32_t off = NDL_OFFSET_OF(*current_pointer(l));
    put_be(b, 4, value);
    if (load_bytes(l, at, b, 4) != 0)
    {
        return -1;
    }
    note_field(l, a, off, 4, kind, NULL, 0, 0);
    return 0;
}

/* ------------------------------------------------------------------------------------ */
/* The symbol table                                                                      */
/* ------------------------------------------------------------------------------------ */

/* Two symbols are the same only if the length and every byte agree (NRF.md 64-65). */
static ptrdiff_t find_symbol(const ndl_linker *l, const uint8_t *name, unsigned len)
{
    size_t i;
    for (i = 0; i < l->nsyms; i++)
    {
        const struct symbol *s = &l->syms[i];
        if (s->live && s->len == len && (len == 0 || memcmp(s->name, name, len) == 0))
        {
            return (ptrdiff_t)i;
        }
    }
    return -1;
}

/*
 * PROGRAM SYMBOLS AND DATA SYMBOLS ARE TWO SEPARATE TABLES
 *
 * Rule: DEF and REF work on one name space, DDF and DRF on another. A name defined by DEF
 *   and the same name defined by DDF are two symbols (no "Redefinition" warning); a REF
 *   is satisfied only by a DEF, and a DRF only by a DDF. A REF to a name that only DDF
 *   defines stays undefined (and the other way round), and a later DEF of that name
 *   fills it in.
 * Evidence: hand-made files N6A to N6F and N7C, N7D (tests/ndlink/order), whole domains
 *   from ND Linker B01 compared; "Defined entries" lists AA twice, once P01 and once D01.
 * Not measured: SLA and FMO to a name that both spaces define; they take the first
 *   defined symbol of that name.
 */
/* Find the live symbol of this name in the space `kind` (0 program, 1 data). */
static ptrdiff_t find_symbol_kind(const ndl_linker *l, const uint8_t *name, unsigned len,
                                  int kind)
{
    size_t i;
    for (i = 0; i < l->nsyms; i++)
    {
        const struct symbol *s = &l->syms[i];
        if (s->live && s->is_data == kind && s->len == len &&
            (len == 0 || memcmp(s->name, name, len) == 0))
        {
            return (ptrdiff_t)i;
        }
    }
    return -1;
}

/* Find the first live DEFINED symbol of this name, in either space. */
static ptrdiff_t find_defined(const ndl_linker *l, const uint8_t *name, unsigned len)
{
    size_t i;
    for (i = 0; i < l->nsyms; i++)
    {
        const struct symbol *s = &l->syms[i];
        if (s->live && s->defined && s->len == len &&
            (len == 0 || memcmp(s->name, name, len) == 0))
        {
            return (ptrdiff_t)i;
        }
    }
    return -1;
}

static ptrdiff_t add_symbol(ndl_linker *l, const uint8_t *name, unsigned len, int kind)
{
    struct symbol *s;
    if (l->nsyms == l->capsyms)
    {
        size_t want = l->capsyms ? l->capsyms * 2 : 64;
        struct symbol *ns = (struct symbol *)realloc(l->syms, want * sizeof *ns);
        if (ns == NULL)
        {
            fail(l, "out of memory");
            return -1;
        }
        l->syms = ns;
        l->capsyms = want;
    }
    s = &l->syms[l->nsyms];
    memset(s, 0, sizeof *s);
    s->name = (uint8_t *)malloc(len ? len : 1);
    if (s->name == NULL)
    {
        fail(l, "out of memory");
        return -1;
    }
    if (len)
    {
        memcpy(s->name, name, len);
    }
    s->len = len;
    s->live = 1;
    s->is_data = kind;
    return (ptrdiff_t)l->nsyms++;
}

/* "Referenced but not defined in the symbol table" (LM 8245) - the test for LIB and LBB.
 * True when a reference to the name waits in either space. */
static int wanted(const ndl_linker *l, const uint8_t *name, unsigned len)
{
    size_t i;
    for (i = 0; i < l->nsyms; i++)
    {
        const struct symbol *s = &l->syms[i];
        if (s->live && !s->defined && s->waiting > 0 && s->len == len &&
            (len == 0 || memcmp(s->name, name, len) == 0))
        {
            return 1;
        }
    }
    return 0;
}

/* Fill in one reference: "the sum of the numeric value and the symbol value are inserted"
 * (LM 8285). */
static void fill_reference(struct area *a, uint32_t off, unsigned nbytes, uint32_t addend,
                           uint32_t symbol_value)
{
    put_be(a->bytes + off, nbytes, addend + symbol_value);
}

/*
 * THE DEFINITION ADDS THE SYMBOL VALUE TO THE BYTES THAT ARE IN THE PLACE
 *
 * Rule: when a name is defined, each place that waits for it gets the symbol value ADDED
 *   to the bytes the place holds at that moment (NL bytes, most significant first, a
 *   carry out of the top byte dropped) - not the numeric value of the reference plus the
 *   symbol value. If nothing was loaded over the place the bytes are the numeric value
 *   that refer_to stored, and the two are the same.
 * Evidence: N5A (ADI 5 and LDI 77 over a place: 05 77 00 00 + 08000009 = 0D 77 00 09),
 *   N5C, N5D, N5E, N5F, N5G, N5J, N5O (tests/ndlink/order): the whole domains from ND
 *   Linker B01. In N5O the place was overwritten by the next module (EEH at its first
 *   byte) and the file holds F6 66 00 09.
 */
static void add_to_place(struct area *a, uint32_t off, unsigned nbytes, uint32_t symbol_value)
{
    uint32_t now = 0;
    unsigned i;
    for (i = 0; i < nbytes; i++)
    {
        now = (now << 8) | a->bytes[off + i];
    }
    put_be(a->bytes + off, nbytes, now + symbol_value);
}

/* A place that refers to a symbol: `nbytes` bytes at `off` in area `a`, with the numeric value
 * of the reference in `addend`. */
struct place
{
    struct area *a;
    uint32_t off;
    unsigned nbytes;
    uint32_t addend;
};

static int refer_to(ndl_linker *l, const uint8_t *name, unsigned len, const struct place *pl,
                    int data_ref);

/* DEF and DDF: enter the symbol with its value and fill in the references that waited. */
static int define_symbol(ndl_linker *l, const nrf_group *g, int is_data, uint32_t value)
{
    ptrdiff_t i = find_symbol_kind(l, g->sym, g->sl, is_data);
    struct symbol *s;
    size_t k;

    if (i < 0)
    {
        /* A reference out of an nd500-as object does not say its kind (REF_ANY); it was
         * entered as a program symbol, and a definition of the other kind takes it. */
        size_t j;
        for (j = 0; j < l->nsyms && i < 0; j++)
        {
            const struct symbol *o = &l->syms[j];
            if (o->live && o->any_kind && !o->defined && o->len == g->sl &&
                (g->sl == 0 || memcmp(o->name, g->sym, g->sl) == 0))
            {
                i = (ptrdiff_t)j;
                l->syms[j].is_data = is_data;
            }
        }
    }
    if (i < 0)
    {
        i = add_symbol(l, g->sym, g->sl, is_data);
        if (i < 0)
        {
            return -1;
        }
    }
    s = &l->syms[i];
    if (s->defined)
    {
        /* REDEFINITION. Rule: the first definition stays; the second is ignored, with the
         * warning below. Nothing else happens: no table entry, no pointer change. The
         * number printed is the value the ignored definition would have had, in octal
         * with the letter B. A name defined by DEF and again by DDF is no redefinition
         * (two symbol spaces).
         * Evidence: hand-made files N7A (twice in one module) and N7B (in two modules),
         * tests/ndlink/order: "*** WARNING - Redefinition of AA = 1000000005B ignored."
         * while the first AA at 4B stayed, and a REF AA before the second definition
         * got the first value (N7E). The text is printed by the real linker on the
         * terminal during LOAD. */
        if (l->messages)
        {
            fprintf(l->messages, "*** WARNING - Redefinition of %s = %" PRIo32 "B ignored.\n",
                    show_name(s->name, s->len), value);
        }
        return 0;
    }
    s->defined = 1;
    s->value = value;
    /* The real linker's table: the waiting entries of this name go, the definition comes
     * (linkinfo.c, lit_define). */
    if (lit_define(l->table, s->name, s->len, is_data, value, l->mod_language, s->any_kind) != 0)
    {
        return fail(l, "out of memory");
    }
    s->any_kind = 0;

    for (k = 0; k < l->nfixups && s->waiting > 0; k++)
    {
        struct fixup *f = &l->fixups[k];
        unsigned b;
        if (!f->open || f->sym != (size_t)i)
        {
            continue;
        }
        add_to_place(f->area, f->offset, f->nbytes, value);
        for (b = 0; b < f->nbytes; b++)
        {
            f->area->pending[f->offset + b] = 0;
        }
        f->open = 0;
        s->waiting--;
    }
    return 0;
}

/* REF and DRF (LM 8276-8289, 8313-8315). */
static int reference_symbol(ndl_linker *l, size_t at, const nrf_group *g, int data_ref)
{
    /* "NL=0, the symbol value will occupy the next four bytes. NL<>0, the symbol value
     * will occupy the next N bytes ... inserted in NL bytes" (LM 8280-8285). */
    unsigned nbytes = g->nl ? g->nl : 4u;
    uint32_t *bp = current_pointer(l);
    struct area *a;
    uint32_t off;
    struct place pl;

    if (locate(l, at, *bp, nbytes, &a, &off) != 0)
    {
        return -1;
    }
    pl.a = a;
    pl.off = off;
    pl.nbytes = nbytes;
    pl.addend = (uint32_t)g->value;
    if (refer_to(l, g->sym, g->sl, &pl, data_ref) != 0)
    {
        return -1;
    }
    /* "BP is then incremented by an equivalent number of bytes" (LM 8283). */
    *bp += nbytes;
    return 0;
}

/*
 * MIS ADD, SUB, MUL, DIV for a reference to the DEFINED symbol `s`: the four bytes of the
 * place are replaced, see the rule below. Returns 0, or -1 with the reason in l->err.
 */
static int apply_mis_op(ndl_linker *l, const struct place *pl, const struct symbol *s, int mis_op)
{
    struct area *a = pl->a;
    uint32_t off = pl->off;
    unsigned nbytes = pl->nbytes;

    /*
     * MIS ADD, SUB, MUL, DIV
     *
     * Rule: the MIS group sets an operation that waits for the next REF, LRF or DRF,
     *   whatever groups come in between (a LDI, a free mode, another MIS: the later
     *   MIS replaces the earlier). That reference, if its symbol is DEFINED, does not
     *   store the symbol value: it replaces the four bytes at BP with (the four bytes
     *   at BP) op (the symbol value), as signed 32-bit numbers, wrapping; DIV
     *   truncates toward zero. BP moves four bytes as a REF moves it. The operation is
     *   used up by that one reference. If the symbol is NOT defined the operation is
     *   dropped: the reference is an ordinary one (its numeric value is stored and
     *   the place waits).
     * Evidence: N1A, N1S, N1M, N1D (AA = 08000005, place 00000010: 08000015, F800000B,
     *   80000050, 0), N1H and N1I (place FFFFFFF0, symbol 3: DIV gives FFFFFFFB, MUL
     *   FFFFFFD0), N1Z (a LDI between MIS and REF: still applied), N1Q (MIS ADD then
     *   MIS SUB: SUB), N1Y (the next REF is plain), N1U to N1X (undefined BB, defined
     *   later: 0800000B for all four, the 10H gone), N1F (not in free mode, BP = PP),
     *   tests/ndlink/order, whole domains from ND Linker B01.
     * Not measured: a reference with a numeric field (NL 1 to 3; N1N gave a value
     *   that is not explained), whether the operation lives on into the next module,
     *   and an operation on a reference whose place lies in the other area.
     */
    int32_t loc =
        (int32_t)(((uint32_t)a->bytes[off] << 24) | ((uint32_t)a->bytes[off + 1] << 16) |
                  ((uint32_t)a->bytes[off + 2] << 8) | (uint32_t)a->bytes[off + 3]);
    int32_t v = (int32_t)s->value;
    int64_t r = 0;
    if (nbytes != 4)
    {
        return fail(l, "MIS ADD/SUB/MUL/DIV before a reference with a numeric field of "
                       "1 to 3 bytes; not measured on the real linker (BUGS.md, ndlink N1)");
    }
    switch (mis_op)
    {
    case NRF_MIS_ADD:
        r = (int64_t)loc + v;
        break;
    case NRF_MIS_SUB:
        r = (int64_t)loc - v;
        break;
    case NRF_MIS_MUL:
        r = (int64_t)loc * v;
        break;
    default:
        if (v == 0)
        {
            return fail(l, "MIS DIV by a symbol whose value is 0: the real linker stops "
                           "with '*** ND LINKER abortion ***' (BUGS.md, ndlink N1)");
        }
        r = (int64_t)loc / v;
        break;
    }
    put_be(a->bytes + off, 4, (uint32_t)r);
    return 0;
}

/* A reference to a symbol that is not defined yet: remember the place until it is (symbol
 * number `i`), and enter it in the real linker's table. Returns 0, or -1 with the reason in
 * l->err. */
static int defer_reference(ndl_linker *l, const struct place *pl, ptrdiff_t i, int data_ref,
                           int mis_op)
{
    struct area *a = pl->a;
    uint32_t off = pl->off;
    unsigned nbytes = pl->nbytes;
    uint32_t addend = pl->addend;
    struct symbol *s = &l->syms[i];
    struct fixup *f;
    unsigned b;
    if (l->nfixups == l->capfixups)
    {
        size_t want = l->capfixups ? l->capfixups * 2 : 64;
        struct fixup *nf = (struct fixup *)realloc(l->fixups, want * sizeof *nf);
        if (nf == NULL)
        {
            return fail(l, "out of memory");
        }
        l->fixups = nf;
        l->capfixups = want;
    }
    f = &l->fixups[l->nfixups++];
    f->sym = (size_t)i;
    f->area = a;
    f->offset = off;
    f->nbytes = nbytes;
    f->addend = addend;
    f->data_ref = data_ref;
    f->open = 1;
    s->waiting++;
    /*
     * A WAITING PLACE HOLDS THE NUMBER OF ITS REFERENCE
     *
     * Rule: the numeric value of a reference to a name that is not defined yet is
     *   written into the place at once; the definition later adds the symbol value.
     * Why: that is what ND Linker B01 leaves in a domain closed with the name still
     *   undefined, and such a domain is written (ndl_close).
     * Evidence: tests/ndlink/order/LK02.packed, program byte 5BH: FF FF FF FC where
     *   LK02.NRF has DRF MARR with the number -4 (the address of element 0 of an
     *   array that starts at 1); the places of references without a number are zero.
     * Limit: for a reference out of an nd500-as object the number already stands in
     *   the place (it was read from there), so this writes the same bytes again.
     */
    put_be(a->bytes + off, nbytes, addend);
    for (b = 0; b < nbytes; b++)
    {
        a->pending[off + b] = 1;
    }
    /* The real linker's table: one entry for this place (linkinfo.c, lit_reference).
     * A reference out of an nd500-as object does not say which kind of symbol it
     * wants; it is entered as a reference to a program symbol (BUGS.md, N18). */
    if (data_ref == REF_ANY)
    {
        s->any_kind = 1;
    }
    if (lit_reference_op(l->table, s->name, s->len, data_ref == 1,
                         ((uint32_t)NDL_DEFAULT_SEGMENT << NDL_OFFSET_BITS) | off,
                         a == &l->data, l->mod_language,
                         mis_op != 0 ? (unsigned)(mis_op - NRF_MIS_ADD) : LIT_OPER_NORMAL) != 0)
    {
        return fail(l, "out of memory");
    }
    return 0;
}

/*
 * The `nbytes` bytes at `off` in area `a` refer to the symbol `name`: put
 * addend + symbol value there now if the symbol is defined, or remember the place until
 * it is.
 */
static int refer_to(ndl_linker *l, const uint8_t *name, unsigned len, const struct place *pl,
                    int data_ref)
{
    struct symbol *s;
    ptrdiff_t i;
    int mis_op = l->mis_op; /* used up by this reference, whatever it finds */

    l->mis_op = 0;

    /* REF goes to the program symbols, DRF to the data symbols (see "PROGRAM SYMBOLS AND
     * DATA SYMBOLS ARE TWO SEPARATE TABLES"). A reference that does not say its kind
     * takes whatever is defined under the name, else waits as a program symbol. */
    if (data_ref == REF_ANY)
    {
        i = find_defined(l, name, len);
        if (i < 0)
        {
            i = find_symbol_kind(l, name, len, 0);
        }
    }
    else
    {
        i = find_symbol_kind(l, name, len, data_ref);
    }
    if (i < 0)
    {
        i = add_symbol(l, name, len, data_ref == 1);
        if (i < 0)
        {
            return -1;
        }
    }
    s = &l->syms[i];
    note_field(l, pl->a, pl->off, pl->nbytes, NDL_FIELD_SYMBOL, s->name, s->len, pl->addend);

    if (s->defined && mis_op != 0)
    {
        return apply_mis_op(l, pl, s, mis_op);
    }
    if (s->defined)
    {
        fill_reference(pl->a, pl->off, pl->nbytes, pl->addend, s->value);
        return 0;
    }
    return defer_reference(l, pl, i, data_ref, mis_op);
}

int ndl_symbol_value(const ndl_linker *l, const char *name, uint32_t *value)
{
    ptrdiff_t i = find_defined(l, (const uint8_t *)name, (unsigned)strlen(name));
    if (i < 0 || !l->syms[i].defined)
    {
        return 0;
    }
    *value = l->syms[i].value;
    return 1;
}

uint32_t ndl_program_address(const ndl_linker *l)
{
    return l->pp;
}
uint32_t ndl_data_address(const ndl_linker *l)
{
    return l->dp;
}

/* ------------------------------------------------------------------------------------ */
/* Carrying out one group                                                                */
/* ------------------------------------------------------------------------------------ */

#define GROUP_OK    0
#define GROUP_END   1  /* the group was END: the module is finished */
#define MAX_NESTING 32 /* REP inside REP; far more than any compiler writes */

static int exec_group(ndl_linker *l, size_t pos, size_t *next, int nesting);
static int read_beg(ndl_linker *l, const nrf_group *beg, size_t pos, unsigned *language,
                    unsigned *machine, unsigned *os_id);

/* Languages whose DDF with a numeric field makes a common block (LM 8303-8311). */
static int language_has_common_ddf(unsigned language)
{
    return language == NRF_LANG_C || language == NRF_LANG_COBOL || language == NRF_LANG_FORTRAN ||
           language == NRF_LANG_PASCAL;
}

/*
 * REP: "The subsequent NRF group will be repeated the number of times specified by the
 * numeric value" (LM 8365). The group may be a compound group, MIS CGR0 ... MIS CGR1,
 * which may be nested (LM 8410-8411).
 */
static int exec_repeat(ndl_linker *l, const nrf_group *rep, size_t *next, int nesting)
{
    nrf_group h;
    uint64_t count = rep->uvalue;
    uint64_t i;
    size_t after;

    if (nesting >= MAX_NESTING)
    {
        return fail_at(l, rep->offset, "REP nested more than %d deep", MAX_NESTING);
    }
    /* LM 11005-11007, version B: "REP,0: The following NRF control group is not
     * repeated." Measured on ND Linker B01 (hand-made files N2A, N2B, N2E in
     * tests/ndlink/order): a count of 0 loads the next group (or compound group) ZERO
     * times, and the load goes on behind it; so does REP with NL 0. The count is an
     * UNSIGNED number: REP with the one byte FFH repeats the group 255 times (N2D, the
     * program ends at 404B = 4 + 255 + 1). With count 0 the loops below do not run. */
    if (nrf_read_group(l->buf, l->len, rep->offset + rep->length, &h) != 0)
    {
        return fail_at(l, rep->offset, "the file ends after REP");
    }

    if (h.control == NRF_MIS && h.value == NRF_MIS_CGR0)
    {
        /* Find the MIS CGR1 that closes this compound group. */
        size_t body = h.offset + h.length;
        size_t p = body;
        size_t body_end;
        int depth = 1;
        for (;;)
        {
            nrf_group c;
            if (nrf_read_group(l->buf, l->len, p, &c) != 0)
            {
                return fail_at(l, h.offset, "compound group has no MIS CGR1");
            }
            if (c.control == NRF_END || c.control == NRF_BEG || c.control == NRF_EOF)
            {
                return fail_at(l, c.offset, "%s inside a compound group",
                               nrf_control_name(c.control));
            }
            if (c.control == NRF_MIS && c.value == NRF_MIS_CGR0)
            {
                depth++;
            }
            if (c.control == NRF_MIS && c.value == NRF_MIS_CGR1 && --depth == 0)
            {
                body_end = c.offset;
                after = c.offset + c.length;
                break;
            }
            p = c.offset + c.length;
        }
        for (i = 0; i < count; i++)
        {
            p = body;
            while (p < body_end)
            {
                if (exec_group(l, p, &p, nesting + 1) != GROUP_OK)
                {
                    return -1;
                }
            }
        }
    }
    else
    {
        if (h.control == NRF_BEG || h.control == NRF_END || h.control == NRF_EOF ||
            h.control == NRF_LIB || h.control == NRF_LBB)
        {
            return fail_at(l, h.offset, "REP of a %s group", nrf_control_name(h.control));
        }
        after = h.offset + h.length;
        for (i = 0; i < count; i++)
        {
            if (exec_group(l, h.offset, &after, nesting + 1) != GROUP_OK)
            {
                return -1;
            }
        }
    }
    *next = after;
    return GROUP_OK;
}

/* Remember a symbol named in a LIB group of the module being loaded. */
static int note_lib_symbol(ndl_linker *l, size_t sym)
{
    if (l->nmod_libs == l->capmod_libs)
    {
        size_t want = l->capmod_libs ? l->capmod_libs * 2 : 8;
        size_t *nl = (size_t *)realloc(l->mod_libs, want * sizeof *nl);
        if (nl == NULL)
        {
            return fail(l, "out of memory");
        }
        l->mod_libs = nl;
        l->capmod_libs = want;
    }
    l->mod_libs[l->nmod_libs++] = sym;
    return 0;
}

/*
 * A BEG INSIDE A MODULE
 *
 * Rule: it is accepted and changes the language of the module, nothing else: the
 *   symbols defined behind it carry the new language, the language bit of the
 *   domain header for the new language is set too (the first one's stays), and
 *   no pointer, mode or name is touched. "BEG - END may not be nested" (LM 8216)
 *   is not checked by the real linker.
 * Evidence: F1F, F1Q, F1R, F1S, F1T (tests/ndlink/order). A second BEG with
 *   language 2 gives the same domain as no BEG; with language 1 the symbol behind
 *   it is listed "ffff" instead of "pppp" and header byte 248H has both bits.
 * Not measured: a nested BEG that names a machine or an operating system.
 */
static int exec_nested_beg(ndl_linker *l, const nrf_group *g, size_t pos)
{
    unsigned language;
    unsigned machine;
    unsigned os_id;
    if (read_beg(l, g, pos, &language, &machine, &os_id) != 0)
    {
        return -1;
    }
    if (machine != 0 || os_id != 0)
    {
        return fail_at(l, pos,
                       "a BEG inside a module names a machine or an operating "
                       "system; not measured on the real linker (BUGS.md, ndlink N10)");
    }
    l->mod_language = language;
    l->language_mask |= NRF_LANGUAGE_MASK_BIT(language);
    return GROUP_OK;
}

/* "As MSA is encountered, the current BP indicates the main start address ... If
 * more than one MSA is encountered, a warning message is issued and the first MSA
 * applies." (LM 8239). A numeric value is added to BP (NRF.md 92). The language of
 * the module that gives the MSA becomes the MSA language of the domain (LM 1508). */
static int exec_msa(ndl_linker *l, const nrf_group *g)
{
    if (l->have_msa)
    {
        if (l->messages)
        {
            fprintf(l->messages, "%s: warning: second main start address ignored\n", l->fname);
        }
    }
    else
    {
        l->have_msa = 1;
        l->msa = *current_pointer(l) + (uint32_t)g->value;
        l->msa_language = l->mod_language;
    }
    return GROUP_OK;
}

/* A LIB group inside a module. */
static int exec_lib(ndl_linker *l, const nrf_group *g, size_t pos)
{
    ptrdiff_t i;
    if (!l->lib_zone)
    {
        return fail_at(l, pos,
                       "LIB after other groups; all LIBs must come right after "
                       "BEG (manual, appendix D, LIB)");
    }
    /* A data LIB with a numeric field is a common block of N bytes (LM 8247,
     * 8255-8259). Common blocks are not done. */
    if (l->mode == MODE_DATA && g->nl > 0)
    {
        return fail_at(l, pos,
                       "LIB in data mode with a size: common blocks are not "
                       "done (BUGS.md, ndlink N3)");
    }
    /* Otherwise the LIB only names a symbol the module will define. Measured: every
     * module of PLANC-LIB-F00 has its LIBs in DATA mode with NL 0 (BEG, DMO, LIB ...),
     * a case the table at LM 8251-8259 calls "not used". The real linker treats them
     * as plain conditional symbols: the modules load when the symbol is wanted. */
    i = find_symbol(l, g->sym, g->sl);
    if (i < 0)
    {
        i = add_symbol(l, g->sym, g->sl, l->mode == MODE_DATA);
        if (i < 0)
        {
            return -1;
        }
    }
    return note_lib_symbol(l, (size_t)i) == 0 ? GROUP_OK : -1;
}

/*
 * LRF IS REF
 *
 * (The digest NRF-FILE-FORMAT.md of NDInsight says "stores zero if undefined",
 * with no entry: doc bug 5 of docs/ndinsight-format-review.md. It is wrong for
 * B01.)
 *
 * Rule: an LRF group is carried out as a REF group, whether the symbol is defined
 *   or not: the value goes into the place, or the place waits with the number of
 *   the reference in it (zero, if there is none) and gets an entry of its own in
 *   the table; the load address moves past the place.
 * Why: LM 8293 says "like REF if the symbol is defined", else "a zero is written
 *   in the program segment at (PP)" - and not how many bytes, nor whether the
 *   load address moves. ND Linker B01 has no LRF routine at all: the entry of
 *   LRF in its table of group routines (36D44H in its data segment) leads to
 *   1DF6BH, which sends message 40CH with the text "LRF NRF contol group used"
 *   and then calls the routine of REF (23863H). The zero of the manual is what a
 *   REF leaves in a place that waits.
 * Evidence: tests/ndlink/order/N4A.NRF - DEF AA, LDI 11, LRF AA, LDI 22, LRF BB,
 *   LDI 33 - loaded by B01: the place of LRF AA holds 08000004H, the place of LRF
 *   BB four zero bytes, the program ends at 17B, and the domain is closed with one
 *   undefined entry, "BB" at 12B, exactly as a REF leaves one (N4A.packed;
 *   test_oracle.c compares the whole file).
 * Limit: the message 40CH shows on the terminal, once per LRF group (seen
 *   2026-10-19 in the console text of N4A; the first run missed it). No object or
 *   library looked at holds an LRF group. LRF with a numeric field of 1 to 3
 *   bytes: as REF, see BUGS.md N19.
 */
static int exec_lrf(ndl_linker *l, nrf_group *g, size_t pos)
{
    /* B01 sends its message 40CH for EVERY LRF group, with or without a MIS group in
     * front (probe N4A: two LRF groups, two lines; checked 2026-10-19, it did not show
     * in the first run of N4). */
    if (l->messages)
    {
        fputs("Please report to ND. PUT_NRF: LRF NRF contol group used .\n", l->messages);
    }
    return reference_symbol(l, pos, g, 0);
}

static int exec_rmv(ndl_linker *l, const nrf_group *g, size_t pos)
{
    /* "The symbol name is removed from the symbol table." (LM 8318)
     *
     * The group does not say whether it means the program symbol or the data symbol
     * of that name. Read in the real linker (LINKER-B01 at B0023BE7H) and measured
     * (docs/ndlink/link-information-format.md, measurement S4): it is the kind of the
     * area in use - a data symbol is NOT removed by an RMV given while the program
     * area is in use, and the other way round. */
    int kind = current_area(l) == &l->data;
    ptrdiff_t i = find_symbol_kind(l, g->sym, g->sl, kind);
    if (i >= 0)
    {
        if (l->syms[i].waiting > 0)
        {
            return fail_at(l, pos,
                           "RMV of '%s' while references to it are still "
                           "undefined",
                           show_name(g->sym, g->sl));
        }
        if (!l->syms[i].defined || l->syms[i].is_data == kind)
        {
            l->syms[i].live = 0;
        }
    }
    lit_remove(l->table, g->sym, g->sl, kind);
    return GROUP_OK;
}

static int exec_sla(ndl_linker *l, const nrf_group *g, size_t pos)
{
    /* "If the symbol length <> 0, BP = numeric value + value of the symbol. If the
     * symbol length = 0, BP = numeric value." (LM 8324-8327) */
    uint32_t v = (uint32_t)g->value;
    if (g->sl != 0)
    {
        ptrdiff_t i = find_defined(l, g->sym, g->sl);
        if (i < 0 || !l->syms[i].defined)
        {
            return fail_at(l, pos, "SLA to the undefined symbol '%s'", show_name(g->sym, g->sl));
        }
        v += l->syms[i].value;
    }
    *current_pointer(l) = v;
    return GROUP_OK;
}

static int exec_fmo(ndl_linker *l, const nrf_group *g, size_t pos)
{
    /* "If the symbolic length <> 0, BP = XP = numeric value + value of the symbol. If
     * the symbolic field = 0, BP = XP = BP + numeric value. The information is loaded
     * in the area in use at the time. PP and DP are left unmodified." (LM 8356-8361) */
    uint32_t v;
    if (g->sl != 0)
    {
        ptrdiff_t i = find_defined(l, g->sym, g->sl);
        if (i < 0 || !l->syms[i].defined)
        {
            return fail_at(l, pos, "FMO to the undefined symbol '%s'", show_name(g->sym, g->sl));
        }
        v = l->syms[i].value + (uint32_t)g->value;
    }
    else
    {
        v = *current_pointer(l) + (uint32_t)g->value;
    }
    l->free_area = current_area(l);
    l->xp = v;
    l->mode = MODE_FREE;
    return GROUP_OK;
}

static int exec_adi(ndl_linker *l, const nrf_group *g, size_t pos)
{
    /* "The numeric value is added into the NL next bytes of the current area, the
     * first of which is pointed to by BP. BP is then incremented by NL." (LM 8373)
     * The NL bytes are one number, most significant byte first; a carry out of the top
     * byte is dropped. Checked on TRAP2: ADA stored 08000004H, a later FMO went back
     * to it, ADI added 344H, and the real domain holds 08000348H there. */
    struct area *a;
    uint32_t off;
    unsigned carry = 0;
    unsigned k;
    uint32_t *bp = current_pointer(l);
    if (g->nl == 0)
    {
        return GROUP_OK;
    }
    if (locate(l, pos, *bp, g->nl, &a, &off) != 0)
    {
        return -1;
    }
    for (k = g->nl; k-- > 0;)
    {
        unsigned sum = (unsigned)a->bytes[off + k] + (unsigned)g->num[k] + carry;
        a->bytes[off + k] = (uint8_t)sum;
        carry = sum >> 8;
    }
    *bp += g->nl;
    return GROUP_OK;
}

/* A MIS group: the subcontrol is in the numeric value. */
static int exec_mis(ndl_linker *l, const nrf_group *g, size_t pos)
{
    switch (g->value)
    {
    case NRF_MIS_CGR0:
        /* A compound group that no REP repeats is just its groups, loaded once. */
        l->compound_depth++;
        return GROUP_OK;
    case NRF_MIS_CGR1:
        if (l->compound_depth == 0)
        {
            return fail_at(l, pos, "MIS CGR1 without MIS CGR0");
        }
        l->compound_depth--;
        return GROUP_OK;
    case NRF_MIS_ADD:
    case NRF_MIS_SUB:
    case NRF_MIS_MUL:
    case NRF_MIS_DIV:
        /* LM 8412-8415: the value of the next referenced symbol is added to (taken
         * from, ...) the location at BP. Carried out by the next reference
         * (refer_to, "MIS ADD, SUB, MUL, DIV"). */
        l->mis_op = (int)g->value;
        return GROUP_OK;
    default:
        return fail_at(l, pos, "MIS with unknown subcontrol %" PRId64, (int64_t)g->value);
    }
}

/*
 * Carry out the group at `pos`. Sets *next to where the following group starts.
 * Returns GROUP_OK, GROUP_END, or -1 with the reason in l->err.
 */
/* size exemption: opcode table */
static int exec_group(ndl_linker *l, size_t pos, size_t *next, int nesting)
{
    nrf_group g;

    if (pos >= l->len)
    {
        /* A group is wanted behind the last byte of the file. do_module handles the end
         * of the file itself, for a module of a file with a vector ("A MODULE THAT ENDS
         * WITH THE FILE") and for one without ("A MODULE WITHOUT END, IN A FILE WITHOUT A
         * FAST LOAD VECTOR"), and does not come here; this is a group cut off by the
         * end of the file inside a compound group or after a REP. */
        return fail_at(l, pos,
                       "the file ends where a group is wanted (inside a compound "
                       "group or behind a REP; BUGS.md, ndlink N8)");
    }
    if (nrf_read_group(l->buf, l->len, pos, &g) != 0)
    {
        return fail_at(l, pos, "the file ends inside a %s group", nrf_control_name(g.control));
    }
    *next = pos + g.length;

    /* LIB groups come first: "All LIBs in a module must appear immediately after the BEG.
     * Only DMO and PMO can appear before or among LIBs." (LM 8243) */
    if (g.control != NRF_LIB && g.control != NRF_PMO && g.control != NRF_DMO)
    {
        l->lib_zone = 0;
    }

    switch (g.control)
    {

    case NRF_NUL:
        /* "The Linker ignores this group. The numeric length (NL) must be zero; any other
         * value is illegal." (LM 8147-8149) */
        if (g.nl != 0)
        {
            return fail_at(l, pos, "NUL group with NL %u", g.nl);
        }
        return GROUP_OK;

    case NRF_BEG:
        return exec_nested_beg(l, &g, pos);

    case NRF_END:
        return GROUP_END;

    case NRF_MSA:
        return exec_msa(l, &g);

    case NRF_LIB:
        return exec_lib(l, &g, pos);

    case NRF_DEF:
        /* "NL=0, the symbol name, with the symbol value defined as PP ... NL<>0, the
         * symbol name and the symbol value (= numeric value extended to four bytes)"
         * (LM 8271-8272). */
        return define_symbol(l, &g, 0, g.nl ? (uint32_t)g.value : l->pp);

    case NRF_DDF:
        /* "Same as DEF but applies to data-memory and DP" (LM 8302). With a numeric field
         * it is a common block in C, COBOL, FORTRAN and PASCAL, and in all other languages
         * the number is ignored (LM 8303-8311). */
        if (g.nl > 0 && language_has_common_ddf(l->mod_language))
        {
            return fail_at(l, pos,
                           "DDF with a size in a %s module: common blocks are not "
                           "done (BUGS.md, ndlink N3)",
                           nrf_language_name(l->mod_language));
        }
        return define_symbol(l, &g, 1, l->dp);

    case NRF_REF:
        return reference_symbol(l, pos, &g, 0);

    case NRF_DRF:
        return reference_symbol(l, pos, &g, 1);

    case NRF_LRF:
        return exec_lrf(l, &g, pos);

    case NRF_RMV:
        return exec_rmv(l, &g, pos);

    case NRF_SLA:
        return exec_sla(l, &g, pos);

    case NRF_AJS:
        /* "BP = BP + numeric value." (LM 8332) */
        /* No symbolic field: LM 8331-8332 shows none, and the real PLANC-LIB-F00 has an
         * AJS with NL 1 at 38DCH (61 04) whose next group starts two bytes later (nrf.c,
         * nrf_has_symbol). NDInsight NRF-FILE-FORMAT.md section 3 is wrong here: doc
         * bug 4 of docs/ndinsight-format-review.md. */
        *current_pointer(l) += (uint32_t)g.value;
        return GROUP_OK;

    case NRF_PMO:
        /* "BP = PP = PP + numeric value." (LM 8344) */
        l->pp += (uint32_t)g.value;
        l->mode = MODE_PROGRAM;
        return GROUP_OK;

    case NRF_DMO:
        /* "BP = DP = DP + numeric value." (LM 8350) */
        l->dp += (uint32_t)g.value;
        l->mode = MODE_DATA;
        return GROUP_OK;

    case NRF_FMO:
        return exec_fmo(l, &g, pos);

    case NRF_REP:
        return exec_repeat(l, &g, next, nesting);

    case NRF_LDI:
        /* "The NL trailing bytes are loaded into the current area, starting at (BP). BP is
         * then incremented by NL." (LM 8369) */
        return load_bytes(l, pos, g.num, g.nl);

    case NRF_LDN:
        /* "Load the N bytes following the numeric field." (LM 8419) */
        return load_bytes(l, pos, g.raw, (uint32_t)g.nraw);

    case NRF_ADI:
        return exec_adi(l, &g, pos);

    case NRF_APA:
        /* "The PP value + the numeric value is stored into the next four bytes.
         * BP = BP + 4." (LM 8377-8378) */
        return load_address(l, pos, l->pp + (uint32_t)g.value, NDL_FIELD_PROGRAM);

    case NRF_ADA:
        /* "The DP value + the numeric value is stored into the next four bytes.
         * BP = BP + 4." (LM 8382-8390). The value is a full address with the segment
         * number in it: TRAP2 has ADA -338H while DP is 0800033CH, and the real domain
         * holds 08000004H at that place. */
        return load_address(l, pos, l->dp + (uint32_t)g.value, NDL_FIELD_DATA);

    case NRF_IHB:
        /* "Execution Inhibit. The NRF is incomplete due to compiler errors." (LM 8394)
         * What the real linker writes for such a file has not been measured; ndlink makes
         * no domain from it. */
        return fail_at(l, pos,
                       "IHB: the compiler found errors in this module; no domain "
                       "is made");

    case NRF_EOF:
        return fail_at(l, pos, "EOF inside a module");

    case NRF_DBG:
        /* "Debugging information is written into the debug and link area." (LM 8396) */
        return fail_at(l, pos, "DBG: debug information is not done (BUGS.md, ndlink N9)");

    case NRF_LBB:
        /* "The only NRF groups allowed outside BEG - END pairs are LBB and MSG" (LM 8216);
         * a fast load vector inside a module has no meaning. */
        return fail_at(l, pos, "LBB inside a module");

    case NRF_MSG:
        /* A MSG inside a module is printed when the module is loaded (LM 8398). */
        print_message(l, &g);
        return GROUP_OK;

    case NRF_MIS:
        return exec_mis(l, &g, pos);

    default:
        /* IL1 to IL4: "Illegal control number" (LM 8421-8431). */
        return fail_at(l, pos, "illegal control number %oB", g.control);
    }
}

/* ------------------------------------------------------------------------------------ */
/* Modules                                                                               */
/* ------------------------------------------------------------------------------------ */

/* Move a data address up to the next multiple of NDL_DATA_ALIGNMENT. */
static uint32_t round_up_data(uint32_t address)
{
    return (address + (NDL_DATA_ALIGNMENT - 1u)) & ~(uint32_t)(NDL_DATA_ALIGNMENT - 1u);
}

/* Skip a module without loading it: find the group after its END. */
static int skip_module(ndl_linker *l, size_t pos, size_t *next)
{
    for (;;)
    {
        nrf_group g;
        if (pos >= l->len)
        {
            /* A skipped module that runs to the end of the file is skipped like one with
             * END (measured, tests/ndlink/order F1N: same domain with and without END). */
            *next = pos;
            return 0;
        }
        if (nrf_read_group(l->buf, l->len, pos, &g) != 0)
        {
            return fail_at(l, pos, "the file ends inside a %s group", nrf_control_name(g.control));
        }
        if (g.control == NRF_EOF)
        {
            return fail_at(l, pos, "%s inside a module", nrf_control_name(g.control));
        }
        pos += g.length;
        if (g.control == NRF_END)
        {
            *next = pos;
            return 0;
        }
    }
}

/*
 * The checksum of END. "The numeric length (NL) specifies the size of the checksum in
 * bytes. 0 - no checksum test is performed ... The checksum is calculated by adding the
 * binary byte values from BEG to END ... ignoring overflow." (LM 8220-8227)
 *
 * Which bytes exactly: measured on the seven modules of PLANC-LIB-F00 that carry a
 * two-byte checksum (and on others, measurements.md section 4). The checksum is the sum of
 * every byte from the BEG control byte up to AND INCLUDING the END control byte, without
 * the checksum bytes themselves, cut to NL bytes.
 *
 * It is the PLAIN sum, not its two's complement. The digest NDInsight SINTRAN/File-Formats/
 * NRF-FILE-FORMAT.md section 3 (END row) says "2's complement" and is WRONG here (doc bug
 * 3, docs/ndinsight-format-review.md section 4): 22 of 22 real END groups with NL = 2 hold
 * the plain sum. Example: PLANC-LIB-F00.NRF, BEG at 3895H, END group at 3A07H is 12 80 7F
 * (control byte 12H = END with NL 2, then 807FH); the sum of the bytes 3895H to 3A07H is
 * 807FH, the two's complement would be 7F81H. Only 22 of the 1786 END groups of the 12
 * real libraries have NL = 2; the rest, and all PLANC-500 G objects, have NL = 0 and are
 * not checked (enum nrf_end).
 */
static int check_checksum(ndl_linker *l, size_t beg, const nrf_group *end)
{
    uint64_t sum = 0;
    uint64_t mask;
    size_t p;
    if (end->nl == 0)
    {
        return 0;
    }
    for (p = beg; p <= end->offset; p++)
    {
        sum += l->buf[p];
    }
    mask = ((uint64_t)1 << (8u * end->nl)) - 1u;
    if ((sum & mask) != end->uvalue)
    {
        return fail_at(l, end->offset,
                       "checksum of the module that starts at %" PRIX64 "H is "
                       "%" PRIX64 "H, the END group says %" PRIX64 "H",
                       (uint64_t)beg, (uint64_t)(sum & mask), (uint64_t)end->uvalue);
    }
    return 0;
}

/* lit_end_module() took a name out of the real linker's table: it is gone here too. */
static void local_name_gone(void *ctx, const uint8_t *name, unsigned len, int data_symbol)
{
    ndl_linker *l = (ndl_linker *)ctx;
    ptrdiff_t i = find_symbol_kind(l, name, len, data_symbol);
    if (i >= 0 && l->syms[i].defined && l->syms[i].is_data == data_symbol)
    {
        l->syms[i].live = 0;
    }
}

/*
 * THE NUMERIC BYTES OF BEG
 *
 * LM 8155-8214 names five: real-time priority, language code, address length, target
 * machine, operating system; bytes that are not there count as zero. Measured on ND
 * Linker B01 with hand-made modules (tests/ndlink/order N10A to N10L, BUGS.md N10):
 *
 *   - priority (7 tried), address length (5 tried) and every byte from the sixth on are
 *     accepted and change nothing in the domain; no message.
 *   - the 4th byte goes to the MACHINE byte of the domain header (offset 07H) and the 5th
 *     to the OSID byte (08H). With several modules the FIRST NON-ZERO value of each stays
 *     (5 then 9: 5; 0 then 9: 9; 9 then 0: 9).
 *   - a 4th byte of 32 to 63 changes more: FLAGS becomes 70H, THA 0, and the data part has
 *     size 0 and is not "used". The values 1, 2, 3, 5, 9, 10, 16, 24, 28, 30, 31 and 64,
 *     100, 127, 128, 255 do not. That is not built; such a module is refused by name.
 */
static int read_beg(ndl_linker *l, const nrf_group *beg, size_t pos, unsigned *language,
                    unsigned *machine, unsigned *os_id)
{
    *language = beg->nl > (unsigned)NRF_BEG_NUM_LANGUAGE ? beg->num[NRF_BEG_NUM_LANGUAGE] : 0u;
    *machine = beg->nl > (unsigned)NRF_BEG_NUM_MACHINE ? beg->num[NRF_BEG_NUM_MACHINE] : 0u;
    *os_id = beg->nl > (unsigned)NRF_BEG_NUM_OS ? beg->num[NRF_BEG_NUM_OS] : 0u;
    if (*language > NRF_LANG_BASIC)
    {
        return fail_at(l, pos, "BEG with unknown language code %u", *language);
    }
    if (*machine >= 32u && *machine <= 63u)
    {
        return fail_at(l, pos,
                       "BEG names the target machine %u; the real linker then writes a "
                       "domain with no data part, THA 0 and FLAGS 70H, which is not built "
                       "(BUGS.md, ndlink N10)",
                       *machine);
    }
    return 0;
}

/* The state of one module while do_module loads it. */
struct module_run
{
    size_t p;          /* where the next group starts */
    unsigned language; /* the language code of its BEG */
    int forced;        /* load it whatever its LIB groups say */
    int probing;       /* a library module with no LIB group, not yet accepted */
    unsigned nlibs;    /* how many LIB groups it has */
    const uint8_t *why;/* the first LIB symbol that is wanted, or NULL */
    unsigned why_len;
    nrf_group last;    /* the last group carried out before END */
    int have_last;
    int ended_by_file; /* the file ended where a group should start (module of a vector) */
    int ended_open;    /* the file ended where a group should start (no vector) */
    int skipped;       /* a library module left out at its first unwanted definition */
};

/* Look at the LIB groups first, without loading anything. "If one or more of these
 * symbols are referenced but not defined in the symbol table, the entire module is
 * loaded. Otherwise it is skipped." (LM 8245) */
static void scan_lib_groups(ndl_linker *l, size_t pos, const nrf_group *beg, nrf_group *g,
                            struct module_run *m)
{
    size_t p = pos + beg->length;
    for (;;)
    {
        if (nrf_read_group(l->buf, l->len, p, g) != 0)
        {
            break; /* the loading below reports it */
        }
        if (g->control == NRF_LIB)
        {
            m->nlibs++;
            if (m->why == NULL && wanted(l, g->sym, g->sl))
            {
                m->why = g->sym;
                m->why_len = g->sl;
            }
        }
        else if (g->control != NRF_PMO && g->control != NRF_DMO)
        {
            break;
        }
        p += g->length;
    }
}

/* The message of the verbose log for a module that is going to be loaded. */
static void log_module_load(ndl_linker *l, size_t pos, const struct module_run *m)
{
    if (l->verbose)
    {
        fprintf(l->verbose,
                "%s: module at %" PRIX64 "H loaded at program %" PRIo64 "B, data %" PRIo64 "B: ",
                l->fname, (uint64_t)pos, (uint64_t)NDL_OFFSET_OF(l->pp),
                (uint64_t)NDL_OFFSET_OF(round_up_data(l->dp)));
        if (m->why != NULL)
        {
            fprintf(l->verbose, "%s is referenced and undefined\n", show_name(m->why, m->why_len));
        }
        else
        {
            fprintf(l->verbose, "%s\n",
                    m->forced ? "the fast load vector names it for a wanted symbol"
                              : "it has no LIB group");
        }
    }
}

/* Set the linker to the state a module starts in. */
static void begin_module(ndl_linker *l, unsigned language, unsigned machine, unsigned os_id)
{
    /* The data load address is moved up to a multiple of four before a module is loaded;
     * the program load address is left as it is. See NDL_DATA_ALIGNMENT in link.h. */
    l->dp = round_up_data(l->dp);

    /* Load it. "After a BEG, symbols are by default loaded into the program segment (as
     * if a PMO control number had been loaded)." (LM 8216) */
    l->mod_language = language;
    if (machine != 0 && l->machine == 0)
    {
        l->machine = (uint8_t)machine; /* a module that is left out does not count: not measured */
    }
    if (os_id != 0 && l->os_id == 0)
    {
        l->os_id = (uint8_t)os_id;
    }
    l->mode = MODE_PROGRAM;
    l->lib_zone = 1;
    l->compound_depth = 0;
    l->mis_op = 0; /* whether it lives on into the next module is not measured (N1) */
    l->nmod_libs = 0;
}

/*
 * Carry out the groups of the module from m->p on, up to its END or the end of the file.
 * Returns -1 on an error, else 0; m says how the module ended (END, ended_by_file,
 * ended_open) or that it was left at its first unwanted definition (skipped). *g holds
 * the END group after a normal end.
 */
static int load_module_groups(ndl_linker *l, nrf_group *g, struct module_run *m)
{
    int r;
    for (;;)
    {
        size_t here = m->p;
        /* The file ends where a group should start, in a module the fast load vector
         * sent us to: see "A MODULE THAT ENDS WITH THE FILE" below. (In a file loaded
         * without a vector exec_group stops the link: BUGS.md N8.) */
        if (m->forced && m->p >= l->len && m->have_last)
        {
            m->ended_by_file = 1;
            break;
        }
        /* Without a vector the end of the file ends the module like an END group, but
         * with no checksum test and with the names that start with 1EH left in the table:
         * "A MODULE WITHOUT END, IN A FILE WITHOUT A VECTOR" below. */
        if (!m->forced && m->p >= l->len)
        {
            m->ended_open = 1;
            break;
        }
        if (m->probing && nrf_read_group(l->buf, l->len, m->p, g) == 0 &&
            (g->control == NRF_DEF || g->control == NRF_DDF))
        {
            if (!wanted(l, g->sym, g->sl))
            {
                /* not wanted: stop here (see "SPECIAL-LOAD LIBRARY OF A MODULE THAT HAS
                 * NO LIB GROUP") */
                if (skip_module(l, m->p, &m->p) != 0)
                {
                    return -1;
                }
                m->skipped = 1;
                return 0;
            }
            m->probing = 0;
        }
        r = exec_group(l, m->p, &m->p, 0);
        if (r < 0)
        {
            return -1;
        }
        if (nrf_read_group(l->buf, l->len, here, g) != 0)
        {
            return fail_at(l, here, "group cut short");
        }
        if (r == GROUP_END)
        {
            break;
        }
        m->last = *g;
        m->have_last = 1;
    }
    return 0;
}

/* A module is loaded: count it and say where the next one starts. */
static int module_loaded(ndl_linker *l, const struct module_run *m, int *loaded, size_t *next)
{
    /* The source language mask of the domain: one bit per language, bit 31 for code 0
     * down to bit 22 for code 9 (LM 9040-9055). */
    l->language_mask |= NRF_LANGUAGE_MASK_BIT(m->language);
    l->loaded_modules++;
    *loaded = 1;
    *next = m->p;
    return 0;
}

/*
 * A MODULE THAT ENDS WITH THE FILE
 *
 * Rule: a module the fast load vector names, whose groups run to the last byte of the
 *   file with no END group, is loaded, and then
 *     1. nothing of what END does is done: no checksum, and the names that start with
 *        the byte 1EH stay in the table;
 *     2. THE LOAD ADDRESS OF THE AREA IN USE MOVES ONCE MORE by the number of bytes
 *        the LAST group of the module took in the area: NL for LDI and ADI; NL, or 4
 *        when NL is 0, for REF, DRF and LRF; 4 for APA and ADA; 0 for every other
 *        group (LDN too).
 * Why: this is how ND Linker B01 goes on, and it is no rule anybody wrote down - it
 *   falls out of how its loader is built. The group executor ends EVERY group with
 *   "load address of the mode in use += table[control byte of the group just read]"
 *   (B01 1E0D4-1E0F8; the table of 256 words is at 261B8H of its data segment and
 *   holds exactly the numbers above; the group handlers themselves do not move the
 *   address). The handler of a vector entry (B01 24737-24796) remembers the file
 *   position, goes to the module and reads groups until one answers "end" (status
 *   3): END does (B01 22DA3-22DB3), and so does the read of a control byte behind
 *   the last byte of the file (B01 1D7A4-1D7D4). Then it goes back to the vector and
 *   returns into the executor, which adds the table number for "the group just
 *   read". After an END that is the END, number 0. After the end of the file the
 *   cell (265BCH) still holds the control byte of the module's last group, and the
 *   mode cell (267CEH) the mode the module ended in - so that group's bytes are
 *   counted twice.
 * Evidence: the last module of the real PLANC-LIB-F00 (LIB FREE_P at 3FA9H; the file
 *   ends at 3FDEH behind LDI NL=4 in data mode). Traced under nd500x with a module
 *   "DRF FREE_P" in front: the status 3 at 1D7D2, the position 457H restored, then at
 *   1E0DC the control byte 8CH read back and the data load address stepped from
 *   08000014H to 08000018H; the linker prints "Data:............30B" where the groups
 *   account for 24B. With one END byte added to a copy of the library: 24B.
 *   tests/ndlink/order/N8.packed is the domain B01 wrote; test_oracle.c compares
 *   the whole file.
 * Limit: END also notes the two load addresses as the size of the segments so far
 *   (B01 20033) and clears the mark "inside a vector module" (the cell 2614CH); here
 *   neither happens in B01. What that does to a module loaded AFTER such a one was
 *   not measured - in PLANC-LIB it is the last module and the library is loaded
 *   last. A last group that is REP or MIS (the group "just read" is then one inside
 *   it) and a module without END in a file loaded WITHOUT a vector stay refused
 *   (BUGS.md N8).
 */
static int end_module_with_file(ndl_linker *l, size_t pos, const struct module_run *m)
{
    const nrf_group *last = &m->last;
    uint32_t again = 0;
    size_t k;
    switch (last->control)
    {
    case NRF_REF:
    case NRF_DRF:
    case NRF_LRF:
        again = last->nl ? last->nl : 4u;
        break;
    case NRF_LDI:
    case NRF_ADI:
        again = last->nl;
        break;
    case NRF_APA:
    case NRF_ADA:
        again = 4u;
        break;
    case NRF_REP:
    case NRF_MIS:
        return fail_at(l, last->offset,
                       "the file ends inside a module whose last "
                       "group is %s; not measured on the real linker (BUGS.md, "
                       "ndlink N8)",
                       nrf_control_name(last->control));
    default:
        break;
    }
    for (k = 0; k < l->nmod_libs; k++)
    {
        const struct symbol *s = &l->syms[l->mod_libs[k]];
        if (s->live && !s->defined)
        {
            return fail_at(l, last->offset,
                           "module names '%s' in a LIB group but does "
                           "not define it",
                           show_name(s->name, s->len));
        }
    }
    *current_pointer(l) += again;
    if (l->verbose)
    {
        fprintf(l->verbose,
                "%s: the module at %" PRIX64 "H ends with the file, without END; "
                "the load address in use moved %" PRIu64 " more\n",
                l->fname, (uint64_t)pos, (uint64_t)again);
    }
    return 0;
}

/*
 * Handle the module whose BEG is at `pos`: load it or leave it.
 *
 *   forced    load it whatever its LIB groups say (the fast load vector decided)
 *   type      how the file is being loaded
 *   *loaded   set to 1 if the module was loaded
 *   *next     set to the first byte after its END
 */
static int do_module(ndl_linker *l, size_t pos, int forced, enum ndl_load_type type, int *loaded,
                     size_t *next)
{
    nrf_group beg;
    nrf_group g;
    struct module_run m;
    unsigned machine = 0;
    unsigned os_id = 0;

    *loaded = 0;
    memset(&m, 0, sizeof m);
    m.forced = forced;
    if (nrf_read_group(l->buf, l->len, pos, &beg) != 0 || beg.control != NRF_BEG)
    {
        return fail_at(l, pos, "a module must start with BEG");
    }
    if (read_beg(l, &beg, pos, &m.language, &machine, &os_id) != 0)
    {
        return -1;
    }

    scan_lib_groups(l, pos, &beg, &g, &m);

    if (!forced)
    {
        if (m.nlibs > 0 && m.why == NULL)
        {
            if (l->verbose)
            {
                fprintf(l->verbose,
                        "%s: module at %" PRIX64 "H left out: none of its %u LIB "
                        "symbols is referenced and undefined\n",
                        l->fname, (uint64_t)pos, m.nlibs);
            }
            return skip_module(l, pos + beg.length, next);
        }
        /*
         * SPECIAL-LOAD LIBRARY OF A MODULE THAT HAS NO LIB GROUP
         *
         * Rule: the module is loaded group by group until its first DEF or DDF. If the
         *   name of that definition is wanted (referenced and undefined) the module is
         *   accepted: it is loaded to its END, whatever its later definitions name. If it
         *   is not wanted, the load of the module stops there: what the groups before
         *   that definition did stays (bytes loaded, the load address moved, a REF
         *   entered), nothing from it on is done, and the next module is looked at. A
         *   module with no DEF or DDF at all is loaded whole.
         * Evidence: hand-made libraries LN1 to LN9 behind a module with REF AA
         *   (tests/ndlink/order, BUGS.md N11): LN1 loads the module with DEF AA and the
         *   module with no definition and leaves out the one with DEF BB; LN3 (LDI 11, DEF
         *   BB, LDI 22) loads the 11 only; LN4 (DEF AA, DEF BB) and LN5 (DEF BB, DEF AA)
         *   differ: the first loads both, the second none; a DDF counts (LN6).
         * Not measured: the language bit in the domain header for a module that stopped
         *   at its first definition.
         */
        if (m.nlibs == 0 && type == NDL_LOAD_LIBRARY)
        {
            m.probing = 1;
        }
    }
    log_module_load(l, pos, &m);
    begin_module(l, m.language, machine, os_id);
    m.p = pos + beg.length;
    if (load_module_groups(l, &g, &m) != 0)
    {
        return -1;
    }
    if (m.skipped)
    {
        return module_loaded(l, &m, loaded, next);
    }
    if (l->compound_depth != 0)
    {
        return fail_at(l, g.offset, "module ends inside a compound group");
    }

    /* The comment "A MODULE THAT ENDS WITH THE FILE" is at end_module_with_file. */
    if (m.ended_by_file)
    {
        if (end_module_with_file(l, pos, &m) != 0)
        {
            return -1;
        }
        return module_loaded(l, &m, loaded, next);
    }
    /*
     * A MODULE WITHOUT END, IN A FILE WITHOUT A FAST LOAD VECTOR
     *
     * Rule: the end of the file ends the module like an END group would, except that the
     *   names that start with 1EH stay in the table (a later module can refer to them).
     *   The load addresses do not move more (the last group is not counted twice, as it
     *   is for a vector entry above), the checksum is not tested, and a module that is
     *   left out (no LIB symbol wanted) is left out as with END.
     * Evidence: hand-made files loaded with LOAD and with SPECIAL-LOAD LIBRARY, each next
     *   to the same file with an END group appended; the whole domain files were compared.
     *   Last group LDI, LDN, REF, DRF, APA, REP, a DMO then LDI, DEF and LIB: the real
     *   domains are byte for byte the same with and without END. The one difference is a
     *   defined name 1EH,"QQ" (F1B/R1E): with END a later REF to it stays undefined,
     *   without END it is found, and "Defined entries" lists neither. Not measured: a last
     *   group MIS, and the checksum (a file that ends has no END group to carry one).
     *   tests/ndlink/order F1A to F1P.
     */
    if (m.ended_open)
    {
        return module_loaded(l, &m, loaded, next);
    }
    if (check_checksum(l, pos, &g) != 0)
    {
        return -1;
    }

    /* "If NL=0, the symbol in the LIB must be defined by a DEF or DDF before the end of
     * the module where the LIB occurred." (LM 8249) Measured on ND Linker B01 (hand-made
     * file E1O, tests/ndlink/order): a module with LIB ZZ, no DEF ZZ and an END is loaded
     * without a message, and ZZ stays undefined. Nothing is checked here. */

    /* Names that start with the byte 1EH live for one module only: the real linker takes
     * every defined one out of its table at END (linkinfo.c, lit_end_module). */
    lit_end_module(l->table, local_name_gone, l);

    return module_loaded(l, &m, loaded, next);
}

/* ------------------------------------------------------------------------------------ */
/* Files                                                                                 */
/* ------------------------------------------------------------------------------------ */

/* An LBB group whose symbol is one zero byte: the marks at both ends of the vector
 * (LM 8397, and the worked example at LM 8121-8133). */
static int is_vector_mark(const nrf_group *g)
{
    return g->control == NRF_LBB && g->sl == 1 && g->sym[0] == 0;
}

/*
 * The fast load vector of a library (LM 8397):
 *
 *   "N=0, and S=(NUL) indicates the beginning of the fast load vector. N=-1, and S=(NUL)
 *   indicates the end. The fast load vector is processed in one or more passes. In each
 *   pass, if a symbol is referenced and not defined in the symbol table, the module is
 *   loaded. If an entry has N<>0 and no symbol, the module at address N in the NRF file
 *   is loaded unconditionally during the first pass. If one or more modules are loaded
 *   during one pass, another pass is generated, until all references to symbols occurring
 *   in the fast load vector are satisfied."
 *
 * Measured on ND Linker B01 (measurements.md section 8):
 *
 *   - A symbol is tested when its entry is reached, so a module loaded early in a pass can
 *     make a later entry of the same pass wanted. All 97 real PLANC links fit that, and so
 *     does the hand-made library of the test "measured: fast load vector".
 *   - The linker goes through the file again for every pass, and prints the MSG in front
 *     of the vector once per pass: "PLANC-LIB-F00" once for a link that needs one pass,
 *     "LIB-1" twice for the hand-made library that needs two.
 *
 * Read in LINKER-B01 (the routine of the LBB group, B01 2463D-24796) and measured again on
 * 2026-10-12, which put two earlier statements of this comment right:
 *
 *   WHEN ANOTHER PASS IS MADE. At the end mark B01 counts the undefined entries of the
 *     whole table (2465C-24676). None: the vector is done. Some, and a module was loaded
 *     in this pass (the cell 26154H): the file is read again from its first byte (24694-
 *     246C2). Some, and nothing was loaded: done. So it is not "while a symbol of the
 *     vector is wanted": a link that ends with undefined names nobody defines gets one
 *     pass more, which loads nothing. Seen in the text of B01 for CHATCTST (34 names left
 *     undefined): "PLANC-LIB-F00" twice. The earlier measurements fit both rules.
 *   AN ENTRY WITHOUT A SYMBOL (symbolic length 0) is loaded in the FIRST pass of the file,
 *     whoever refers to what, and not in a later one (2470F-24725: the cell 26184H is
 *     cleared when a file is opened for loading, 19931, and set at the end mark, 24656) -
 *     as LM 8397 says. Measured with three libraries written by hand, each with SPECIAL-
 *     LOAD ... LIBRARY and with LOAD (the same file both ways): tests/ndlink/order NUONE
 *     (start mark, the entry, end mark: the module is loaded), NUTWO (an entry "ZZ"
 *     behind it is still read and its module loaded) and NULAST (the entry behind "ZZ").
 *     An earlier measurement said such a module was not loaded; it could not be repeated
 *     and its file is not kept. (If the table holds the EMPTY name, the entry is treated
 *     like any name: loaded when that name is undefined, 246E1-24735.)
 *   THE MARKS. B01 knows the end of the vector by the NUMBER -1 alone (2464C), and has no
 *     test for the start mark at all: "N=0, S=(NUL)" is to it an entry for a name of one
 *     NUL byte, which nobody refers to. An entry with a NUL name and another number is
 *     therefore passed over like any name that is not wanted.
 *
 * `pos` is the offset of the start mark.
 */
static int load_by_vector(ndl_linker *l, size_t pos, enum ndl_load_type type)
{
    nrf_group g;
    size_t first;
    size_t p;
    size_t k;
    int pass = 0;
    int loaded_in_pass;
    int undefined_left;

    if (nrf_read_group(l->buf, l->len, pos, &g) != 0 || !is_vector_mark(&g) || g.value != 0)
    {
        return fail_at(l, pos, "LBB that is not the start mark of a fast load vector");
    }
    first = pos + g.length;

    do
    {
        pass++;
        if (pass > 1)
        {
            /* The real linker prints the messages in front of the vector on every pass. */
            for (p = 0; p < pos; p += g.length)
            {
                if (nrf_read_group(l->buf, l->len, p, &g) != 0)
                {
                    break;
                }
                if (g.control == NRF_MSG)
                {
                    print_message(l, &g);
                }
            }
        }
        loaded_in_pass = 0;
        for (p = first;; p += g.length)
        {
            int loaded;
            size_t next;
            ptrdiff_t known;
            int nameless;
            if (nrf_read_group(l->buf, l->len, p, &g) != 0 || g.control != NRF_LBB)
            {
                return fail_at(l, p, "fast load vector has no end mark");
            }
            if (g.value == -1)
            {
                break; /* the end mark: the number alone */
            }
            /* An entry without a symbol, when the table does not hold the empty name:
             * its module is loaded in the first pass and passed over in every later one. */
            known = find_symbol(l, g.sym, g.sl);
            nameless = g.sl == 0 &&
                       (known < 0 || (!l->syms[known].defined && l->syms[known].waiting == 0));
            if (nameless ? pass > 1 : !wanted(l, g.sym, g.sl))
            {
                continue;
            }
            if (g.value <= 0 || (uint64_t)g.value >= l->len)
            {
                return fail_at(l, p, "fast load vector entry points outside the file");
            }
            if (do_module(l, (size_t)g.value, 1, type, &loaded, &next) != 0)
            {
                return -1;
            }
            if (!nameless && wanted(l, g.sym, g.sl))
            {
                return fail_at(l, p,
                               "the module at %" PRIX64 "H does not define '%s' as the fast "
                               "load vector says",
                               (uint64_t)g.value, show_name(g.sym, g.sl));
            }
            loaded_in_pass++;
        }
        /* Is any name of the whole table undefined now? Only then, and only if this pass
         * loaded a module, is another pass made. */
        undefined_left = 0;
        for (k = 0; k < l->nfixups; k++)
        {
            if (l->fixups[k].open)
            {
                undefined_left = 1;
                break;
            }
        }
    } while (loaded_in_pass > 0 && undefined_left);
    return 0;
}

int ndl_load(ndl_linker *l, const char *name, const uint8_t *buf, size_t len,
             enum ndl_load_type type)
{
    size_t pos = 0;
    int r = 0;
    int have_state = 0; /* a module was loaded in this file: groups behind its END run in it */

    if (l->closed)
    {
        return fail(l, "the domain is closed");
    }
    l->fname = name;
    l->buf = buf;
    l->len = len;

    /* Outside modules only LBB and MSG may appear (LM 8216), plus the EOF group that ends
     * the file. Measured: PLANC-500 G writes no EOF group at all (TRAP2.NRF ends with its
     * END), and the real linker loads that file, so the end of the bytes ends the file
     * too. */
    while (pos < len && r == 0)
    {
        nrf_group g;
        if (nrf_read_group(buf, len, pos, &g) != 0)
        {
            r = fail_at(l, pos, "the file ends inside a %s group", nrf_control_name(g.control));
            break;
        }
        if (g.control == NRF_BEG)
        {
            int loaded;
            r = do_module(l, pos, 0, type, &loaded, &pos);
            have_state = loaded;
        }
        else if (have_state && g.control != NRF_MSG && g.control != NRF_LBB &&
                 g.control != NRF_EOF && !(g.control == NRF_NUL && g.nl == 0))
        {
            /*
             * GROUPS BEHIND THE END OF A MODULE
             *
             * Rule: the real linker does not stop reading a module's groups at its END.
             *   A group that follows an END (before the next BEG) is carried out as if it
             *   were still inside the module: the mode, the pointers, the language and
             *   the symbol table are as the module left them, and a second END does what
             *   END does (names that start with 1EH go) and nothing more.
             * Evidence: F1V (END END: the same domain as one END), F1W (LDI 99 behind the
             *   END: loaded at the next place), F1X (DEF BB behind it: defined), G1 (a
             *   module in data mode, END, LDI 22, DEF AA, DDF BB: the 22 lands in the data
             *   area, AA at the program counter, BB at the data counter, both with the
             *   language of the module), tests/ndlink/order. LM 8216 says only LBB and MSG
             *   may stand outside BEG - END.
             * Not measured: groups at the start of a file, before any BEG. In DATA mode
             *   the real linker does something else and it is not understood: probe G1
             *   (BEG, DMO, LDI 11, END, LDI 22) puts the 22 into the PROGRAM segment at
             *   the data load address, and moves the data load address; ndlink refuses
             *   (BUGS.md, N12).
             */
            if (l->mode != MODE_PROGRAM)
            {
                r = fail_at(l, pos,
                            "a %s group behind the END of a module that ended in data or "
                            "free mode; the real linker's result is not understood "
                            "(BUGS.md, ndlink N12, probe G1)",
                            nrf_control_name(g.control));
                break;
            }
            r = exec_group(l, pos, &pos, 0);
            if (r == GROUP_END)
            {
                lit_end_module(l->table, local_name_gone, l);
                r = 0;
            }
        }
        else if (g.control == NRF_MSG)
        {
            /* A MSG before the fast load vector is printed (NRF.md 114). The real linker
             * printed "PLANC-LIB-F00" when it loaded the PLANC library. */
            print_message(l, &g);
            pos += g.length;
        }
        else if (g.control == NRF_LBB)
        {
            /* The modules of a file with a vector are reached through the vector only. */
            r = load_by_vector(l, pos, type);
            break;
        }
        else if (g.control == NRF_EOF)
        {
            break;
        }
        else if (g.control == NRF_NUL && g.nl == 0)
        {
            pos += g.length;
        }
        else
        {
            r = fail_at(l, pos, "%s group outside BEG..END", nrf_control_name(g.control));
        }
    }

    l->buf = NULL;
    l->len = 0;
    return r;
}

/* ------------------------------------------------------------------------------------ */
/* a.out objects from nd500-as                                                           */
/* ------------------------------------------------------------------------------------ */

/*
 * The name a symbol of an a.out object has in the symbol table of the link.
 *
 * The run-time library of PLANC names its routines "#UTI4", "#UTBY" and so on. nd500-as
 * reads '#' as the start of a comment, so our compiler writes "ndlib_UTI4" instead
 * (src/be-nd500/emit.c, "NAMES IN THE ASSEMBLY TEXT"). Here "ndlib_" is turned back into
 * "#". Every other name is used as it is.
 *
 * Returns the length, or -1 if the name does not fit a symbolic field (255 bytes,
 * LM 8117).
 */
#define AOUT_LIBRARY_PREFIX "ndlib_"
static int aout_link_name(const char *name, uint8_t out[256])
{
    size_t plen = strlen(AOUT_LIBRARY_PREFIX);
    size_t len = strlen(name);

    if (len > plen && strncmp(name, AOUT_LIBRARY_PREFIX, plen) == 0)
    {
        name += plen;
        len -= plen;
        if (len + 1 > 255)
        {
            return -1;
        }
        out[0] = '#';
        memcpy(out + 1, name, len);
        return (int)(len + 1);
    }
    if (len > 255)
    {
        return -1;
    }
    memcpy(out, name, len);
    return (int)len;
}

/* The name of the symbol that marks the main start address in an object of our compiler
 * (emit.c: "planc_start  the main program (global)"). It does the job of the MSA group of
 * an NRF module (LM 8239) and is not entered in the symbol table. */
#define AOUT_START_SYMBOL "planc_start"

/*
 * THE TRUE LENGTH OF AN OBJECT'S TEXT AND DATA
 *
 * Rule: if an nd500-as object has the local symbols "planc_text_end" and "planc_data_end",
 *   their values are the lengths of its text and data, and only that many bytes are
 *   loaded; the load addresses move by that many.
 * Why: nd500-as rounds the size of each of the two parts up to an even number and adds a
 *   zero byte (pass2.c of pcc-nd500, mk_header: "(SEG_SIZE(T_SEG) + 1) & ~1"; aout.h). The
 *   real compiler's NRF modules have their true, often odd, length. Loaded with the added
 *   byte, the program size in the domain header was one too high (GEN04: 24 where the
 *   real domain says 23), and every module loaded after such an object lay one byte
 *   higher than after the real compiler's module. The header sizes of the object cannot
 *   tell a rounded length from a true even one, so the compiler says where its code and
 *   data end (src/be-nd500/emit.c, nd500_emit) with two labels that are not global: they
 *   stay inside the object and two objects never clash.
 * Evidence: docs/ndlink/measurements.md section 12 (the sizes are rounded); the domain of
 *   tests/oracle/gen/GEN04 against the real one; tests/bytes compares the lengths of both
 *   areas of every probe with the real object.
 * Limit: an object without the two symbols (written by hand, or by another compiler) is
 *   loaded with the sizes of its header, rounded as they are - nothing is guessed from
 *   its last byte. A symbol that says anything but the header size, or one less with a
 *   zero byte there, stops the link. The assembler itself is not changed (BUGS.md C5).
 */
#define AOUT_TEXT_END_SYMBOL "planc_text_end"
#define AOUT_DATA_END_SYMBOL "planc_data_end"

/* Looks for the end symbol `name` of the part with symbol type `type` (AOUT_N_TEXT or
 * AOUT_N_DATA) and sets *length to the true length of the part. Returns 0, or -1. */
static int aout_true_length(ndl_linker *l, const aout_file *f, const char *name, unsigned type,
                            const uint8_t *part, uint32_t size, uint32_t *length)
{
    size_t i;
    *length = size;
    for (i = 0; i < f->nsymbols; i++)
    {
        aout_symbol s;
        if (aout_symbol_at(f, i, &s) != 0 || strcmp(s.name, name) != 0)
        {
            continue;
        }
        if ((s.type & AOUT_N_STAB) != 0)
        {
            continue;
        }
        if ((s.type & AOUT_N_TYPE) != type)
        {
            return fail(l, "%s: the symbol '%s' is not in the part it marks the end of", l->fname,
                        name);
        }
        if (s.value == size)
        {
            return 0;
        }
        if (size > 0 && s.value == size - 1 && part[size - 1] == 0)
        {
            *length = size - 1;
            return 0;
        }
        return fail(l,
                    "%s: '%s' is %" PRIu64 ", the part is %" PRIu64
                    " bytes long in the header; only "
                    "the one zero byte the assembler adds may lie after the end",
                    l->fname, name, (uint64_t)s.value, (uint64_t)size);
    }
    return 0;
}

/*
 * THE KIND OF AN OUTSIDE REFERENCE: "ndref_NAME" AND "nddrf_NAME"
 *
 * Rule: in an nd500-as object a reference to the symbol "ndref_NAME" is the REF group of
 *   NRF (a reference to the PROGRAM symbol NAME) and one to "nddrf_NAME" is the DRF group
 *   (a reference to the DATA symbol NAME). The object never defines a name with one of
 *   the two prefixes, so the assembler leaves every such reference to the linker, by
 *   name - also when the object itself defines NAME. What is left of the name is then
 *   read like any other ("ndlib_X" is "#X").
 * Why: PLANC-500 G writes EVERY use of a name that is exported or imported as a REF or a
 *   DRF group by name, wherever the name is defined - in another file, in a later module
 *   of the same file, later in the same module (a routine declared ahead with "?"), or
 *   earlier. ND Linker B01 keeps one table entry per reference to a name that is not
 *   defined yet and keeps program and data symbols apart (linkinfo.c), so its table - and
 *   with it the link information of the domain - depends on each of these references
 *   being seen, with its kind, at its place in the order of the object. An a.out object
 *   has no kind for an outside name, and the assembler fills a reference to a name the
 *   object defines by itself and tells the linker only "an address in the text" or "in
 *   the data". The two prefixes carry what is missing without a change to the assembler,
 *   as "ndlib_" carries the '#'.
 * Evidence: tests/ndlink/order/LK01.NRF, decoded group by group: module 1 has REF LKPUT,
 *   DRF LKDAT, DRF LKARR, REF LKSUM before module 2 defines them; module 2 has DRF LKDAT
 *   after its own DDF LKDAT and REF LKFWD before its own DEF LKFWD. With the references
 *   filled by the assembler, five entries of the link information had 02H / 06H at 05B
 *   where the real domain has 12H / 16H (docs/ndlink/aout-object-order.md).
 * Limit: a plain outside name (an object written by hand or by another compiler, and the
 *   run-time routines "ndlib_X" our compiler calls) does not say its kind. It is entered
 *   as a reference to a program symbol and the definition of a data symbol takes it out
 *   all the same (REF_ANY). For such an object the link information is only the real
 *   linker's when no data symbol is referred to before it is defined (BUGS.md, N18).
 *
 * Returns the length of the link name in `out` and sets *data_ref to 0, 1 or REF_ANY; -1
 * if the name does not fit a symbolic field.
 */
#define AOUT_REF_PREFIX "ndref_"
#define AOUT_DRF_PREFIX "nddrf_"
static int aout_reference_name(const char *name, uint8_t out[256], int *data_ref)
{
    size_t n = strlen(AOUT_REF_PREFIX); /* both prefixes are this long */

    *data_ref = REF_ANY;
    if (strlen(name) > n && strncmp(name, AOUT_REF_PREFIX, n) == 0)
    {
        *data_ref = 0;
        name += n;
    }
    else if (strlen(name) > n && strncmp(name, AOUT_DRF_PREFIX, n) == 0)
    {
        *data_ref = 1;
        name += n;
    }
    return aout_link_name(name, out);
}

/* 1 if `name` starts with one of the two prefixes above. */
static int aout_is_reference_name(const char *name)
{
    size_t n = strlen(AOUT_REF_PREFIX);
    return strncmp(name, AOUT_REF_PREFIX, n) == 0 || strncmp(name, AOUT_DRF_PREFIX, n) == 0;
}

/*
 * THE ORDER OF THE OBJECT: "planc_syncN_t" AND "planc_syncN_d"
 *
 * Rule: an nd500-as object may hold pairs of local symbols planc_sync0_t / planc_sync0_d,
 *   planc_sync1_t / planc_sync1_d, ... - the first of a pair in the text, the second in
 *   the data. Pair N says: "when the compiler had written the text up to planc_syncN_t, it
 *   had written the data up to planc_syncN_d". With them the definitions and the outside
 *   references of the object are carried out in the order the compiler wrote them:
 *
 *       text up to mark 0, data up to mark 0, text up to mark 1, data up to mark 1, ...
 *
 *   and inside a piece by rising address, a definition before a reference at the same
 *   address. Data behind the last mark counts as written after all text.
 * Why: an NRF module is ONE stream of orders. PLANC-500 G writes the data-elements a
 *   module declares where they stand in the source (DMO, DDF ..., PMO), each routine as it
 *   comes, and behind every routine the literals and descriptors of that routine (DMO ...
 *   PMO again). ND Linker B01 makes and frees table entries in that order, and three
 *   things in the link information follow from the order alone: the bit 10H at 05B of an
 *   entry (was the name referred to before it was defined), which of two entries of one
 *   chain with the same value comes first (the one made later), and the bytes behind the
 *   list (which entry lies where in the table). An a.out object keeps text and data
 *   apart, each with its own table of relocations, and nd500-as writes the symbols in the
 *   order of its hash table: how the two parts were interleaved is not in it. The marks
 *   say it. They are local symbols; the linker reads them and enters none of them.
 * Evidence: tests/ndlink/order - LK03.NRF has DDF MDAT, DDF MARR, DEF MPUT, DRF MDAT,
 *   DDF MTWO, DEF MSUM, DRF LHERE, DEF MDBL, REF LBACK in that order (MTWO is declared
 *   between two routines). Loaded in symbol table order, LK03 then LK02, the list had
 *   MDAT before MPUT (same chain, same value 08000004H) where the real domain has MPUT
 *   first; LK02 then LK03 gave the right list and 140 other bytes behind it
 *   (docs/ndlink/aout-object-order.md has all three comparisons).
 * Limit: an object without any mark (written by hand, by another compiler, or by our
 *   compiler before it wrote them) is loaded as before: the global symbols in the order
 *   of the symbol table, then the text relocations, then the data relocations, each in
 *   the order of its table. Its link information is the real linker's only when that
 *   order does not matter (BUGS.md, N18). Marks that do not come in pairs numbered from 0
 *   without a gap, or that go backwards, stop the link.
 */
#define AOUT_SYNC_PREFIX "planc_sync"

/* If `name` is a mark, returns 't' or 'd' and sets *number; else 0. */
static int aout_sync_mark(const char *name, uint32_t *number)
{
    size_t n = strlen(AOUT_SYNC_PREFIX);
    const char *p;
    uint32_t v = 0;

    if (strncmp(name, AOUT_SYNC_PREFIX, n) != 0)
    {
        return 0;
    }
    p = name + n;
    if (*p < '0' || *p > '9')
    {
        return 0;
    }
    while (*p >= '0' && *p <= '9')
    {
        if (v > 100000000u)
        {
            return 0;
        }
        v = v * 10 + (uint32_t)(*p - '0');
        p++;
    }
    if (p[0] != '_' || (p[1] != 't' && p[1] != 'd') || p[2] != '\0')
    {
        return 0;
    }
    *number = v;
    return p[1];
}

/* One thing of an a.out object that is carried out at its place in the order. */
struct aout_order
{
    uint32_t major;    /* the text offset the order stands at in the stream            */
    unsigned in_text;  /* 0: in the piece of data written when the text was at `major`;
                          1: in the text itself. Data comes first at the same `major`. */
    uint32_t at;       /* offset in its own part                                       */
    unsigned rank;     /* 0 a definition, 1 a relocation: the tie at one address       */
    size_t seq;        /* its place in the tables of the file: the last tie            */
    unsigned is_reloc; /* 0: symbol number `index`; 1: relocation number `index`       */
    unsigned in_data;  /* a relocation: of the data (1) or of the text (0)             */
    size_t index;
};

static int aout_order_compare(const void *pa, const void *pb)
{
    const struct aout_order *a = (const struct aout_order *)pa;
    const struct aout_order *b = (const struct aout_order *)pb;
    if (a->major != b->major)
    {
        return a->major < b->major ? -1 : 1;
    }
    if (a->in_text != b->in_text)
    {
        return a->in_text < b->in_text ? -1 : 1;
    }
    if (a->at != b->at)
    {
        return a->at < b->at ? -1 : 1;
    }
    if (a->rank != b->rank)
    {
        return a->rank < b->rank ? -1 : 1;
    }
    if (a->seq != b->seq)
    {
        return a->seq < b->seq ? -1 : 1;
    }
    return 0;
}

/*
 * Apply ONE relocation of an a.out object (in_data 0: of its text, which was
 * loaded at offset `seg_off` of the program segment; in_data 1: of its data, in the data
 * segment).
 *
 * The rule is the one nd500-ld uses (ld.c, load2td): take the number that stands in the
 * field, add where the thing it refers to went, put it back.
 *
 *   not external, type text   field + address where this object's text was loaded
 *   not external, type data   field + address where this object's data was loaded
 *   not external, absolute    left as it is
 *   external                  field + value of the symbol; if the symbol is not defined
 *                             yet, the place waits for it like an NRF REF
 *
 * In a domain the program and the data are two address spaces that both start at
 * segment 1, byte 0 (link.h). nd500-as already keeps them apart: a data symbol's value
 * counts from the start of the object's data, not from the end of its text (measured,
 * measurements.md section 12). So "where the text was loaded" is a program address and
 * "where the data was loaded" is a data address, and nothing else has to be changed.
 */
static int aout_relocate(ndl_linker *l, const aout_file *f, int in_data, size_t i, struct area *a,
                         uint32_t seg_off, uint32_t text_base, uint32_t data_base)
{
    uint32_t size = in_data ? f->header.data : f->header.text;

    {
        aout_reloc r;
        uint8_t *field;
        uint32_t value;

        aout_reloc_at(f, in_data, i, &r);
        /* Measured: every relocation nd500-as wrote for our objects is four bytes long
         * (r_length 2, AOUT_RLEN_LONG)
         * and not relative. One and two byte fields and relative ones exist in the
         * format (ld.c handles them) but no object with one has been looked at. */
        if (r.length != AOUT_RLEN_LONG || r.pcrel != 0 || r.pad != 0)
        {
            return fail(l,
                        "%s: %s relocation %" PRIu64 " is %s; only plain four-byte ones are "
                        "done (BUGS.md, ndlink N17)",
                        l->fname, in_data ? "data" : "text", (uint64_t)i,
                        r.pcrel ? "relative to its own place"
                        : r.pad ? "not in the known layout"
                                : "not four bytes long");
        }
        if (r.address > size || size - r.address < 4)
        {
            return fail(l, "%s: %s relocation %" PRIu64 " is at %" PRIX64 "H, outside the segment",
                        l->fname, in_data ? "data" : "text", (uint64_t)i, (uint64_t)r.address);
        }
        field = a->bytes + seg_off + r.address;
        value = ((uint32_t)field[0] << 24) | ((uint32_t)field[1] << 16) |
                ((uint32_t)field[2] << 8) | field[3];

        if (r.is_extern)
        {
            aout_symbol s;
            uint8_t name[256];
            int len;
            int data_ref;
            struct place pl;
            if (r.symbolnum >= f->nsymbols || aout_symbol_at(f, r.symbolnum, &s) != 0)
            {
                return fail(
                    l,
                    "%s: %s relocation %" PRIu64 " names symbol %" PRIu64 ", which is not in "
                    "the symbol table",
                    l->fname, in_data ? "data" : "text", (uint64_t)i, (uint64_t)r.symbolnum);
            }
            /* nd500-as writes an external relocation only for a symbol the object does
             * not define (pass2.c proc_rel_file: "if symbol is defined in this module"
             * it writes the segment type instead). */
            if (s.type != (AOUT_N_UNDF | AOUT_N_EXT))
            {
                return fail(l,
                            "%s: external relocation to '%s', which the object "
                            "defines itself",
                            l->fname, s.name);
            }
            /* Which kind of symbol it wants: aout_reference_name above. */
            len = aout_reference_name(s.name, name, &data_ref);
            if (len < 0)
            {
                return fail(l, "%s: symbol name longer than 255 bytes", l->fname);
            }
            pl.a = a;
            pl.off = seg_off + r.address;
            pl.nbytes = 4;
            pl.addend = value;
            return refer_to(l, name, (unsigned)len, &pl, data_ref);
        }
        switch (r.symbolnum & AOUT_N_TYPE)
        {
        case AOUT_N_TEXT:
            value += text_base;
            note_field(l, a, seg_off + r.address, 4, NDL_FIELD_PROGRAM, NULL, 0, 0);
            break;
        case AOUT_N_DATA:
            value += data_base;
            note_field(l, a, seg_off + r.address, 4, NDL_FIELD_DATA, NULL, 0, 0);
            break;
        case AOUT_N_ABS:
            break;
        default:
            /* AOUT_N_BSS would be here; an object with bss is refused before. */
            return fail(l, "%s: %s relocation %" PRIu64 " has segment type %" PRIX64 "H", l->fname,
                        in_data ? "data" : "text", (uint64_t)i, (uint64_t)r.symbolnum);
        }
        put_be(field, 4, value);
    }
    return 0;
}

/* One a.out object while ndl_load_aout takes it in. */
struct aout_load
{
    aout_file f;
    const char *name;
    unsigned language;
    uint32_t text_base; /* where its text was loaded: a program address */
    uint32_t data_base; /* where its data was loaded: a data address    */
    uint32_t text_off;  /* the same, as an offset in the program area   */
    uint32_t data_off;  /* the same, as an offset in the data area      */
    struct aout_order *orders; /* given back by ndl_load_aout */
    size_t norders;
    uint32_t *marks;    /* given back by ndl_load_aout */
    size_t nmarks;
};

/* The marks: marks[2n] is the text offset of pair n, marks[2n + 1] its data offset;
 * AOUT_NO_MARK where a half has not been seen. */
#define AOUT_NO_MARK 0xFFFFFFFFu

/* Read the marks (planc_syncN_t / planc_syncN_d) into ld->marks. Returns 0, or -1 with the
 * reason in l->err. */
static int aout_read_marks(ndl_linker *l, struct aout_load *ld)
{
    const aout_file *f = &ld->f;
    const char *name = ld->name;
    size_t i;
    for (i = 0; i < 2 * f->nsymbols + 2; i++)
    {
        ld->marks[i] = AOUT_NO_MARK;
    }
    for (i = 0; i < f->nsymbols; i++)
    {
        aout_symbol s;
        uint32_t number = 0;
        int half;

        if (aout_symbol_at(f, i, &s) != 0)
        {
            fail(l, "%s: symbol %" PRIu64 " has its name outside the string table", name,
                 (uint64_t)i);
            return -1;
        }
        if ((s.type & AOUT_N_STAB) != 0)
        {
            continue;
        }
        half = aout_sync_mark(s.name, &number);
        if (half == 0)
        {
            continue;
        }
        if (number >= f->nsymbols || ld->marks[2 * number + (half == 'd')] != AOUT_NO_MARK ||
            s.type != (half == 'd' ? AOUT_N_DATA : AOUT_N_TEXT) ||
            s.value > (half == 'd' ? f->header.data : f->header.text))
        {
            fail(l,
                 "%s: the mark '%s' is given twice, is global, lies in the wrong part "
                 "or has a number with no pair below it",
                 name, s.name);
            return -1;
        }
        ld->marks[2 * number + (half == 'd')] = s.value;
        if (number + 1 > ld->nmarks)
        {
            ld->nmarks = number + 1;
        }
    }
    for (i = 0; i < ld->nmarks; i++)
    {
        const uint32_t *marks = ld->marks;
        if (marks[2 * i] == AOUT_NO_MARK || marks[2 * i + 1] == AOUT_NO_MARK ||
            (i > 0 && (marks[2 * i] < marks[2 * i - 2] || marks[2 * i + 1] < marks[2 * i - 1])))
        {
            fail(l,
                 "%s: the marks planc_sync%" PRIu64 "_t and planc_sync%" PRIu64
                 "_d are not a pair, or "
                 "lie in front of the pair before them",
                 name, (uint64_t)i, (uint64_t)i);
            return -1;
        }
    }
    return 0;
}

/* List the global symbols the object defines as orders. Symbols that are not global are not
 * needed: a relocation against one carries the segment type, not the symbol. Returns 0, or
 * -1 with the reason in l->err. */
static int aout_list_definitions(ndl_linker *l, struct aout_load *ld)
{
    const aout_file *f = &ld->f;
    const char *name = ld->name;
    size_t i;
    for (i = 0; i < f->nsymbols; i++)
    {
        aout_symbol s;
        struct aout_order *o;
        int is_data;

        aout_symbol_at(f, i, &s); /* read without fault in aout_read_marks */
        if ((s.type & AOUT_N_STAB) != 0 || (s.type & AOUT_N_EXT) == 0)
        {
            continue;
        }
        if (s.type == (AOUT_N_UNDF | AOUT_N_EXT))
        {
            /* Undefined: the relocations refer to it. With a value it would be a
             * ".comm" symbol, whose value is a size (pass2.c). */
            if (s.value != 0)
            {
                fail(l, "%s: '%s' is a common symbol (BUGS.md, ndlink N16)", name, s.name);
                return -1;
            }
            continue;
        }
        if (s.type == (AOUT_N_TEXT | AOUT_N_EXT))
        {
            is_data = 0;
        }
        else if (s.type == (AOUT_N_DATA | AOUT_N_EXT))
        {
            is_data = 1;
        }
        else
        {
            fail(l,
                 "%s: global symbol '%s' has type %XH; only text and data "
                 "symbols are done (BUGS.md, ndlink N16)",
                 name, s.name, s.type);
            return -1;
        }
        if (s.value > (is_data ? f->header.data : f->header.text))
        {
            fail(l, "%s: symbol '%s' lies outside its segment", name, s.name);
            return -1;
        }
        /* A name with a reference prefix stands for a use of the name, never for the
         * name itself (aout_reference_name). */
        if (aout_is_reference_name(s.name))
        {
            fail(l,
                 "%s: the object defines '%s'; a name that starts with %s or %s may "
                 "only be referred to",
                 name, s.name, AOUT_REF_PREFIX, AOUT_DRF_PREFIX);
            return -1;
        }
        o = &ld->orders[ld->norders];
        o->is_reloc = 0;
        o->in_data = (unsigned)is_data;
        o->index = i;
        o->at = s.value;
        o->rank = 0;
        o->seq = ld->norders++;
    }
    return 0;
}

/* List the relocations of the text, then of the data, as orders. */
static void aout_list_relocations(struct aout_load *ld)
{
    const aout_file *f = &ld->f;
    size_t i;
    int k;
    for (k = 0; k < 2; k++)
    {
        size_t n = k ? f->ndata_relocs : f->ntext_relocs;
        for (i = 0; i < n; i++)
        {
            struct aout_order *o = &ld->orders[ld->norders];
            aout_reloc r;
            aout_reloc_at(f, k, i, &r);
            o->is_reloc = 1;
            o->in_data = (unsigned)k;
            o->index = i;
            o->at = r.address;
            o->rank = 1;
            o->seq = ld->norders++;
        }
    }
}

/* Where each order stands in the stream (the two rules at AOUT_SYNC_PREFIX), then sort. */
static void aout_sort_orders(struct aout_load *ld)
{
    size_t i;
    for (i = 0; i < ld->norders; i++)
    {
        struct aout_order *o = &ld->orders[i];
        if (ld->nmarks == 0)
        {
            /* No marks: the order of the tables of the file. `seq` is that order. */
            o->major = 0;
            o->in_text = 0;
            o->at = 0;
            o->rank = 0;
        }
        else if (!o->in_data)
        {
            o->major = o->at;
            o->in_text = 1;
        }
        else
        {
            /* The piece of data it lies in: the first mark whose data offset is above
             * it. That piece was written when the text was at the mark's text offset. */
            size_t m = 0;
            while (m < ld->nmarks && o->at >= ld->marks[2 * m + 1])
            {
                m++;
            }
            o->major = m < ld->nmarks ? ld->marks[2 * m] : AOUT_NO_MARK;
            o->in_text = 0;
        }
    }
    qsort(ld->orders, ld->norders, sizeof *ld->orders, aout_order_compare);
}

/* Carry out the sorted orders: the relocations, and the definitions of the symbols. Returns
 * 0, or -1 with the reason in l->err. */
static int aout_carry_out_orders(ndl_linker *l, struct aout_load *ld)
{
    const char *name = ld->name;
    size_t i;
    for (i = 0; i < ld->norders; i++)
    {
        const struct aout_order *o = &ld->orders[i];
        aout_symbol s;
        nrf_group g;
        uint8_t link_name[256];
        int link_len;

        if (o->is_reloc)
        {
            if (aout_relocate(l, &ld->f, (int)o->in_data, o->index,
                              o->in_data ? &l->data : &l->program,
                              o->in_data ? ld->data_off : ld->text_off, ld->text_base,
                              ld->data_base) != 0)
            {
                return -1;
            }
            continue;
        }
        aout_symbol_at(&ld->f, o->index, &s);
        if (strcmp(s.name, AOUT_START_SYMBOL) == 0)
        {
            if (o->in_data)
            {
                fail(l, "%s: '%s' must be in the text", name, AOUT_START_SYMBOL);
                return -1;
            }
            /* As for MSA: the first one counts (LM 8239). */
            if (l->have_msa)
            {
                if (l->messages)
                {
                    fprintf(l->messages,
                            "%s: warning: second main start address "
                            "ignored\n",
                            name);
                }
            }
            else
            {
                l->have_msa = 1;
                l->msa = ld->text_base + s.value;
                l->msa_language = ld->language;
            }
            continue;
        }
        link_len = aout_link_name(s.name, link_name);
        if (link_len < 0)
        {
            fail(l, "%s: symbol name longer than 255 bytes", name);
            return -1;
        }
        memset(&g, 0, sizeof g);
        g.sym = link_name;
        g.sl = (unsigned)link_len;
        if (define_symbol(l, &g, (int)o->in_data,
                          (o->in_data ? ld->data_base : ld->text_base) + s.value) != 0)
        {
            return -1;
        }
    }
    return 0;
}

/*
 * The definitions and the relocations, in the order the compiler wrote them if the
 * object says it (AOUT_SYNC_PREFIX above), else in the order of the tables of the
 * file. First everything is listed, then sorted, then carried out.
 */
static int aout_apply_orders(ndl_linker *l, struct aout_load *ld)
{
    const aout_file *f = &ld->f;
    int result = -1;

    ld->orders = (struct aout_order *)malloc((f->nsymbols + f->ntext_relocs + f->ndata_relocs + 1) *
                                             sizeof *ld->orders);
    ld->marks = (uint32_t *)malloc((2 * f->nsymbols + 2) * sizeof *ld->marks);
    if (ld->orders == NULL || ld->marks == NULL)
    {
        fail(l, "out of memory");
    }
    else if (aout_read_marks(l, ld) == 0 && aout_list_definitions(l, ld) == 0)
    {
        aout_list_relocations(ld);
        aout_sort_orders(ld);
        result = aout_carry_out_orders(l, ld);
    }
    free(ld->orders);
    free(ld->marks);
    ld->orders = NULL;
    ld->marks = NULL;
    return result;
}

/* Put the text in the program area and the data in the data area, each in one piece. */
static int aout_load_segments(ndl_linker *l, struct aout_load *ld)
{
    const aout_file *f = &ld->f;
    uint32_t text_len;
    uint32_t data_len;
    struct area *area;

    /* The text goes to the program segment, the data to the data segment, each in one
     * piece: its true length if the object says where it ends, else the size of the
     * header with the zero byte nd500-as adds to make it even (see
     * AOUT_TEXT_END_SYMBOL). */
    if (aout_true_length(l, f, AOUT_TEXT_END_SYMBOL, AOUT_N_TEXT, f->text, f->header.text,
                         &text_len) != 0 ||
        aout_true_length(l, f, AOUT_DATA_END_SYMBOL, AOUT_N_DATA, f->data, f->header.data,
                         &data_len) != 0)
    {
        return -1;
    }
    l->mode = MODE_PROGRAM;
    if (locate(l, 0, ld->text_base, text_len, &area, &ld->text_off) != 0)
    {
        return -1;
    }
    if (load_bytes(l, 0, f->text, text_len) != 0)
    {
        return -1;
    }
    l->mode = MODE_DATA;
    if (locate(l, 0, ld->data_base, data_len, &area, &ld->data_off) != 0)
    {
        return -1;
    }
    if (load_bytes(l, 0, f->data, data_len) != 0)
    {
        return -1;
    }
    l->mode = MODE_PROGRAM;
    return 0;
}

int ndl_load_aout(ndl_linker *l, const char *name, const uint8_t *buf, size_t len,
                  unsigned language)
{
    struct aout_load ld;
    const char *why = "";

    if (l->closed)
    {
        return fail(l, "the domain is closed");
    }
    l->fname = name;
    if (language > NRF_LANG_BASIC)
    {
        return fail(l, "%s: unknown language code %u", name, language);
    }
    memset(&ld, 0, sizeof ld);
    ld.name = name;
    ld.language = language;
    if (aout_open(buf, len, &ld.f, &why) != 0)
    {
        return fail(l, "%s: %s", name, why);
    }

    /* bss: data that is only reserved. nd500-as puts it after the data and adds the data
     * size to every bss address (pass2.c "Bump bss values up by the size of the data
     * segment"); nd500-ld then rounds between the two. Our compiler's objects have none
     * and no object with bss has been taken apart, so it is not done. */
    if (ld.f.header.bss != 0)
    {
        return fail(l, "%s: the object has %" PRIu64 " bytes of bss (BUGS.md, ndlink N16)", name,
                    (uint64_t)ld.f.header.bss);
    }

    /* One object is loaded like one NRF module: the data address is moved up to a
     * multiple of four first (NDL_DATA_ALIGNMENT), the program address is not. */
    l->dp = round_up_data(l->dp);
    ld.text_base = l->pp;
    ld.data_base = l->dp;
    /* The language the entries of the symbol table carry (linkinfo.c). */
    l->mod_language = language;

    if (aout_load_segments(l, &ld) != 0 || aout_apply_orders(l, &ld) != 0)
    {
        return -1;
    }

    if (l->verbose)
    {
        fprintf(l->verbose, "%s: a.out object loaded at program %" PRIo64 "B, data %" PRIo64 "B\n",
                name, (uint64_t)NDL_OFFSET_OF(ld.text_base), (uint64_t)NDL_OFFSET_OF(ld.data_base));
    }
    /* An object is one module: what the real linker does at END (do_module). */
    lit_end_module(l->table, local_name_gone, l);
    l->language_mask |= NRF_LANGUAGE_MASK_BIT(language);
    l->loaded_modules++;
    return 0;
}

/* ------------------------------------------------------------------------------------ */
/* Create, close, destroy                                                                */
/* ------------------------------------------------------------------------------------ */

void ndl_watch_fields(ndl_linker *l, ndl_field_note *note, void *ctx)
{
    l->note = note;
    l->note_ctx = ctx;
}

void ndl_segments(const ndl_linker *l, ndl_domain *out)
{
    memset(out, 0, sizeof *out);
    out->program = l->program.bytes;
    out->program_size = l->program.top;
    out->data = l->data.bytes;
    out->data_size = l->data.top;
    out->segment = NDL_DEFAULT_SEGMENT;
}

int ndl_start_address(const ndl_linker *l, uint32_t *address)
{
    if (!l->have_msa)
    {
        return 0;
    }
    *address = l->msa;
    return 1;
}

int ndl_symbol_at(const ndl_linker *l, size_t i, const uint8_t **name, unsigned *len, int *defined,
                  int *is_data, uint32_t *value)
{
    const struct symbol *s;
    if (i >= l->nsyms)
    {
        return 0;
    }
    s = &l->syms[i];
    *name = s->name;
    *len = s->len;
    *defined = s->live && s->defined;
    *is_data = s->is_data;
    *value = s->value;
    return 1;
}

int ndl_undefined_at(const ndl_linker *l, size_t i, const uint8_t **name, unsigned *len,
                     int *data_symbol, char *area, uint32_t *offset)
{
    size_t k;
    for (k = 0; k < l->nfixups; k++)
    {
        const struct fixup *f = &l->fixups[k];
        if (!f->open)
        {
            continue;
        }
        if (i-- == 0)
        {
            *name = l->syms[f->sym].name;
            *len = l->syms[f->sym].len;
            *data_symbol = f->data_ref == 1; /* REF_ANY counts as a program symbol */
            *area = f->area->letter;
            *offset = f->offset;
            return 1;
        }
    }
    return 0;
}

ndl_linker *ndl_create(FILE *messages, FILE *verbose)
{
    ndl_linker *l = (ndl_linker *)calloc(1, sizeof *l);
    if (l == NULL)
    {
        return NULL;
    }
    l->messages = messages;
    l->verbose = verbose;
    l->err[0] = '\0';

    l->program.name = "program";
    l->program.letter = 'P';
    l->program.space = NDL_PROGRAM_SPACE;
    l->data.name = "data";
    l->data.letter = 'D';
    l->data.space = NDL_DATA_SPACE;

    /* LM 10962: LOAD starts both load addresses at byte 4 of segment 1. */
    l->pp = ((uint32_t)NDL_DEFAULT_SEGMENT << NDL_OFFSET_BITS) | NDL_FIRST_LOAD_OFFSET;
    l->dp = l->pp;
    l->xp = 0;
    l->mode = MODE_PROGRAM;
    l->free_area = &l->program;

    l->file_segment = NDL_DEFAULT_FILE_SEGMENT;
    l->table = lit_create(LIT_DEFAULT_TABLE_SEGMENT);
    if (l->table == NULL)
    {
        free(l);
        return NULL;
    }
    return l;
}

int ndl_set_linker_segments(ndl_linker *l, unsigned table_segment, unsigned file_segment)
{
    /* A segment number is five bits (link.h). */
    if (table_segment > 31u || file_segment > 31u)
    {
        return fail(l, "a segment number is 0 to 31");
    }
    if (lit_set_segment(l->table, table_segment) != 0)
    {
        return fail(l, "the segments of the linker can only be set before anything is "
                       "loaded");
    }
    l->file_segment = file_segment;
    return 0;
}

void ndl_destroy(ndl_linker *l)
{
    size_t i;
    if (l == NULL)
    {
        return;
    }
    for (i = 0; i < l->nsyms; i++)
    {
        free(l->syms[i].name);
    }
    free(l->syms);
    free(l->fixups);
    free(l->mod_libs);
    free(l->listed); /* before the table: its names point into the table */
    lit_destroy(l->table);
    free(l->link_info);
    free(l->program.bytes);
    free(l->program.pending);
    free(l->data.bytes);
    free(l->data.pending);
    free(l);
}

/* lit_list() printed one undefined entry: keep it for ndl_listed_at(). The array was
 * made big enough before the passes began (ndl_close). */
static void keep_listed(void *ctx, const uint8_t *name, unsigned len, unsigned kind, uint32_t value)
{
    ndl_linker *l = (ndl_linker *)ctx;
    if (l->nlisted < l->caplisted)
    {
        struct listed *e = &l->listed[l->nlisted++];
        e->name = name;
        e->len = len;
        e->kind = kind;
        e->place = value;
    }
}

int ndl_listed_at(const ndl_linker *l, size_t i, const uint8_t **name, unsigned *len,
                  unsigned *kind, char *area, uint32_t *offset)
{
    if (i >= l->nlisted)
    {
        return 0;
    }
    *name = l->listed[i].name;
    *len = l->listed[i].len;
    *kind = l->listed[i].kind;
    /* DREF says the place lies in the data area (linkinfo.h, LIT_FLAG_DREF). */
    *area = (l->listed[i].kind & LIT_FLAG_DREF) ? l->data.letter : l->program.letter;
    *offset = NDL_OFFSET_OF(l->listed[i].place);
    return 1;
}

/* Check one load address at close and give the size of its segment. */
static int segment_size(ndl_linker *l, struct area *a, uint32_t counter, uint32_t extra,
                        uint32_t *size, uint32_t *bytes)
{
    uint32_t off = NDL_OFFSET_OF(counter);
    struct area *unused_area;
    uint32_t unused_off;

    if (NDL_SEGMENT_OF(counter) != NDL_DEFAULT_SEGMENT)
    {
        return fail(l, "the %s load address ended at %" PRIX64 "H, outside segment %u", a->name,
                    (uint64_t)counter, NDL_DEFAULT_SEGMENT);
    }
    /* The size of a segment in the domain header is where its load address stands at
     * close - the number the real linker prints as "Program:...3527B P01" (measured:
     * TRAP2.DOM has program size 757H = 3527B).
     *
     * BYTES ABOVE THE LOAD ADDRESS. Rule: bytes that groups loaded above the place where
     *   the load address ends (free mode, or a pointer set back) are in the domain file
     *   all the same, and the size in the header stays the load address.
     * Evidence: N5B, N5C, N12A to N12E (tests/ndlink/order, BUGS.md N12): "Program: 10B"
     *   with the byte 77H at offset 8 in the file. */
    *bytes = a->top > off + extra ? a->top : off + extra;
    if (extra > a->space || off > a->space - extra)
    {
        return fail(l, "the %s segment grows past the %" PRIu64 " bytes it has in the domain file",
                    a->name, (uint64_t)a->space);
    }
    /* Make the buffer cover the whole segment, so the writer can take it in one piece. */
    {
        enum mode saved_mode = l->mode;
        struct area *saved_free = l->free_area;
        int r;
        l->mode = MODE_FREE;
        l->free_area = a;
        r = (off + extra == 0) ? 0
                               : locate(l, 0, (counter & ~NDL_OFFSET_MASK), off + extra,
                                        &unused_area, &unused_off);
        l->mode = saved_mode;
        l->free_area = saved_free;
        if (r != 0)
        {
            return -1;
        }
    }
    *size = off + extra;
    return 0;
}

/* Count the places that still wait for a symbol (out->undefined, out->undefined_data). */
static void close_count_undefined(ndl_linker *l, ndl_domain *out)
{
    size_t i;

    /*
     * A DOMAIN WITH UNDEFINED REFERENCES IS WRITTEN
     *
     * Rule: places that still wait for a symbol do not stop the close. The bytes of each
     *   place stay as they were loaded, the table keeps one entry per place (it is written
     *   into the link information with the others, linkinfo.c), and the number of places
     *   goes to the caller, who marks both parts of the segment "insufficiently loaded".
     * Why: ND Linker B01 does so. It prints "N undefined entries on current domain.", the
     *   list of places and "If you really want to close, try again."; the next CLOSE or
     *   EXIT ("Previous domain will be closed. N undefined entries.") writes the domain.
     *   A later session of the linker can append to it and define the names (LM 834).
     * Evidence: tests/ndlink/order/LK02.packed and LK03.packed - the domains B01 wrote
     *   for an object with 9 and one with 2 waiting places: bit 16 in the attributes of
     *   the parts (dom.c has the rule), at every place the NUMBER of the reference (zero,
     *   and FFFFFFFCH at 5BH of LK02 for "DRF MARR" with the number -4: refer_to), 9 and
     *   2 entries with UDEF in the list. test_oracle.c compares both whole, and T1311 and
     *   T1404 of the oracle were compared once by hand: the same files.
     *   docs/ndlink/measurements.md section 13.
     * Limit: one segment. What the real linker does at the NEXT session with such a
     *   domain (APPEND-DOMAIN and a load that defines the names) was not measured.
     */
    out->undefined = 0;
    out->undefined_data = 0;
    for (i = 0; i < l->nfixups; i++)
    {
        if (!l->fixups[i].open)
        {
            continue;
        }
        out->undefined++;
        /* A reference that does not say its kind (REF_ANY, a plain name of an nd500-as
         * object) counts as one to a program symbol, as it is entered in the table. */
        if (l->fixups[i].data_ref == 1)
        {
            out->undefined_data++;
        }
    }
}

/* Make the list of the undefined entries, as B01 does before it writes the domain. */
static int close_list_undefined(ndl_linker *l, ndl_domain *out)
{
    /*
     * THE LIST OF UNDEFINED ENTRIES AT CLOSE
     *
     * Rule: when the domain has undefined entries, the list of them is made before the
     *   domain is written: four passes of the list routine over the table, for the
     *   entries with 01H, 03H, 05H and 07H at 07B, in that order - a reference to a
     *   program symbol from the program area, to a program symbol from the data area, to
     *   a data symbol from the program area, to a data symbol from the data area.
     * Why: ND Linker B01 does so, and the passes leave a mark in the table that goes into
     *   the link information: each pass first clears the bit DMPF in every entry and then
     *   sets it in every entry it prints (linkinfo.c, lit_list). After the fourth pass the
     *   entries of kind 07H carry it - 17H in the file - and no other entry does.
     * Where: B01 0893E counts the undefined entries (1D5AD); if there are any and the
     *   close was not asked for a second time (the cell 261ACH), 089B5 calls 1C727, which
     *   calls 1C3AE: "H SET1 R.14" (kind 1) and the list routine at 1C433, kind 3 at
     *   1C443, kind 5 at 1C453, kind 7 at 1C463. Then B01 answers "If you really want to
     *   close, try again." (error 404H at 089E0); the CLOSE or EXIT after that writes the
     *   domain without a new list (089E5). An EXIT in place of the first CLOSE goes the
     *   same way (measured: the same list, the same file).
     * Evidence: tests/ndlink/order/CHATCTST.packed, CHATVT.packed and CHATARR.packed -
     *   3, 3 and 40 entries of kind 07H, each with 17H at 07B; test_oracle.c compares the
     *   three files whole. The console text of B01 for CHATCTST has the three groups one
     *   after the other, each from a new line (main.c, list_undefined).
     * Limit: a session of the real linker that lists entries again between the first
     *   CLOSE and the second (LIST-ENTRIES, or CLOSE with a map: the defined entries are
     *   listed after the undefined ones, kinds 00H, 06H, 0EH at B01 1C365-1C385, and the
     *   pass for 0EH leaves no mark on a domain without common blocks) writes other
     *   marks; ndlink has neither command.
     */
    if (out->undefined != 0)
    {
        static const unsigned kinds[4] = {LIT_FLAG_UDEF, LIT_FLAG_UDEF | LIT_FLAG_DREF,
                                          LIT_FLAG_UDEF | LIT_FLAG_DSYM,
                                          LIT_FLAG_UDEF | LIT_FLAG_DSYM | LIT_FLAG_DREF};
        unsigned k;
        free(l->listed);
        l->nlisted = 0;
        l->caplisted = (size_t)out->undefined;
        l->listed = (struct listed *)malloc(l->caplisted * sizeof *l->listed);
        if (l->listed == NULL)
        {
            l->caplisted = 0;
            return fail(l, "out of memory");
        }
        for (k = 0; k < 4; k++)
        {
            lit_list(l->table, kinds[k], 0, keep_listed, l); /* 0: by name */
        }
    }
    return 0;
}

/* The data segment: the trap area behind the data, and THA. */
static int close_data_segment(ndl_linker *l, ndl_domain *out)
{
    /* The trap area: 2000B bytes "at the current data load address", and THA points to it
     * (LM 7206). Measured on TRAP2.DOM: data load address after loading 2254B = 4ACH,
     * THA = 080004ACH, data segment size 8ACH = 4ACH + 400H. */
    {
        uint32_t dp_before = l->dp;
        l->dp = round_up_data(l->dp); /* also before the trap area: NDL_DATA_ALIGNMENT */
        out->trap_handler_address = l->dp;
        if (segment_size(l, &l->data, l->dp, NDL_TRAP_AREA_BYTES, &out->data_size,
                         &out->data_bytes) != 0)
        {
            return -1;
        }
        /* The linker writes zero bytes from the data load address (before it was rounded
         * up) to the end of the trap area, over whatever groups loaded above that address.
         * Probe N12D: DMO, six bytes, SLA back to the third, one byte: bytes 7 to 9 of the
         * data segment are zero in the real file. */
        memset(l->data.bytes + NDL_OFFSET_OF(dp_before), 0,
               (size_t)(out->data_size - NDL_OFFSET_OF(dp_before)));
    }
    l->dp += NDL_TRAP_AREA_BYTES;
    return 0;
}

/* The link information of the domain. */
static int close_link_info(ndl_linker *l, ndl_domain *out)
{
    /* The link information: the real linker's table written out the way the real linker
     * writes it (linkinfo.c, lit_build). Its entries point at each other with addresses
     * in the real linker's address space, where the domain file is a segment. */
    {
        int r = lit_build(
            l->table, ((uint32_t)l->file_segment << NDL_OFFSET_BITS) | NDL_LINK_AREA_AT,
            NDL_LINK_AREA_SPACE, &l->link_info, &out->link_info_bytes, &out->link_info_size);
        if (r == -2)
        {
            return fail(l,
                        "the symbols do not fit in the %" PRIu64 " bytes the link information "
                        "has in the domain file (the real linker stops with error 457H; "
                        "SET-AREA-SIZE is not in ndlink)",
                        (uint64_t)NDL_LINK_AREA_SPACE);
        }
        if (r != 0)
        {
            return fail(l, "out of memory");
        }
        out->link_info = l->link_info;
    }
    return 0;
}

int ndl_close(ndl_linker *l, ndl_domain *out)
{
    if (l->closed)
    {
        return fail(l, "the domain is closed already");
    }
    l->fname = NULL;
    if (l->loaded_modules == 0)
    {
        return fail(l, "nothing was loaded");
    }

    close_count_undefined(l, out);

    if (close_list_undefined(l, out) != 0)
    {
        return -1;
    }

    /*
     * A DOMAIN WITHOUT A MAIN START ADDRESS
     *
     * Rule: the start address is FFFFFFFFH and the language of the main start address
     *   FFH.
     * Why: "Main Start Address: None" (LM 9779) - a domain of routines only, to be linked
     *   to, is a domain. B01 writes it without a word.
     * Evidence: tests/ndlink/order/LK05.packed - a module that only exports, loaded alone:
     *   FFFFFFFFH at D8H, 200000FFH at 248H (measurements.md section 13). LK03.packed has
     *   the same two values with undefined references beside.
     * Limit: B01 picks the auto job (the run-time library) by the language of the main
     *   start address, so without one none is run; ndlink has no auto jobs at all.
     */
    out->segment = NDL_DEFAULT_SEGMENT;
    out->start_address = l->have_msa ? l->msa : NDL_NO_START_ADDRESS;
    out->msa_language = l->have_msa ? l->msa_language : NDL_NO_MSA_LANGUAGE;
    out->language_mask = l->language_mask;
    out->machine = l->machine;
    out->os_id = l->os_id;

    if (segment_size(l, &l->program, l->pp, 0, &out->program_size, &out->program_bytes) != 0)
    {
        return -1;
    }
    /*
     * A PROGRAM SEGMENT THAT WAS NEVER LOADED UPON
     *
     * Rule: if the program load address still stands where it started (the first load
     *   address, 4) at close, the segment has size 0 in the header and is not marked
     *   "used", and the linker says "Program segment 1 not loaded upon, segment not
     *   allocated." The segment counts as loaded upon as soon as the address moved, with
     *   or without bytes: a PMO of 8 and nothing else gives size 12.
     * Evidence: N12G (DEF only), N12K (data mode only): size 0, attributes 10000000H;
     *   N12F (PMO 8: size 0CH), N12H (a REF: 8), N12I (one byte: 5) have 10002000H
     *   (tests/ndlink/order). The data segment is always allocated: it holds the trap
     *   area.
     */
    if (l->pp == (((uint32_t)NDL_DEFAULT_SEGMENT << NDL_OFFSET_BITS) | NDL_FIRST_LOAD_OFFSET))
    {
        out->program_size = 0;
        if (l->messages)
        {
            fprintf(l->messages, "Program segment %u not loaded upon, segment not allocated.\n",
                    NDL_DEFAULT_SEGMENT);
        }
    }

    if (close_data_segment(l, out) != 0)
    {
        return -1;
    }

    if (close_link_info(l, out) != 0)
    {
        return -1;
    }

    out->program = l->program.bytes;
    out->data = l->data.bytes;
    l->closed = 1;
    return 0;
}
