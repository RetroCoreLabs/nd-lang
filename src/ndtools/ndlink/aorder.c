/*
 * aorder.c - see aorder.h. The code and its comments were moved here from link.c so that
 * the loader (link.c) and the NRF writer (emitnrf.c) read an object in the same order.
 */
#include "aorder.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Write a message into err and return -1. */
static int aorder_msg(char *err, size_t errsz, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(err, errsz, fmt, ap);
    va_end(ap);
    return -1;
}

/* Same, into the list. */
static int aorder_fail(struct aout_order_list *ld, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(ld->err, sizeof ld->err, fmt, ap);
    va_end(ap);
    return -1;
}

/*
 * The name a symbol of an a.out object has in the symbol table of the link.
 *
 * The run-time library of PLANC names its routines "#UTI4", "#UTBY" and so on. nd500-as
 * reads '#' as the start of a comment, so our compiler writes "ndlib_UTI4" instead
 * (src/planc/be-nd500/emit.c, "NAMES IN THE ASSEMBLY TEXT"). Here "ndlib_" is turned back into
 * "#". Every other name is used as it is.
 *
 * Returns the length, or -1 if the name does not fit a symbolic field (255 bytes,
 * LM 8117).
 */
int aout_link_name(const char *name, uint8_t out[256])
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
    /* "ndnum_X": a name X that starts with a digit (ALIAS '5STCO', probe exp/QP01, which
     * PLANC-500 G's object defines as 5STCO). nd500-as takes no name that starts with a
     * digit, so our compiler writes the prefix (emit.c, link_name); here it is taken off. */
    plen = strlen(AOUT_DIGIT_PREFIX);
    if (len > plen && strncmp(name, AOUT_DIGIT_PREFIX, plen) == 0 && name[plen] >= '0' &&
        name[plen] <= '9')
    {
        name += plen;
        len -= plen;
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
 *   data end (src/planc/be-nd500/emit.c, nd500_emit) with two labels that are not global: they
 *   stay inside the object and two objects never clash.
 * Evidence: docs/ndlink/measurements.md section 12 (the sizes are rounded); the domain of
 *   tests/oracle/gen/GEN04 against the real one; tests/bytes compares the lengths of both
 *   areas of every probe with the real object.
 * Limit: an object without the two symbols (written by hand, or by another compiler) is
 *   loaded with the sizes of its header, rounded as they are - nothing is guessed from
 *   its last byte. A symbol that says anything but the header size, or one less with a
 *   zero byte there, stops the link. The assembler itself is not changed (BUGS.md C5).
 */

/* Looks for the end symbol `name` of the part with symbol type `type` (AOUT_N_TEXT or
 * AOUT_N_DATA) and sets *length to the true length of the part. Returns 0, or -1. */
int aout_true_length(const char *fname, char *err, size_t errsz, const aout_file *f,
                     const char *name, unsigned type, const uint8_t *part, uint32_t size,
                     uint32_t *length)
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
            return aorder_msg(err, errsz,
                              "%s: the symbol '%s' is not in the part it marks the end of", fname,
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
        return aorder_msg(err, errsz,
                          "%s: '%s' is %" PRIu64 ", the part is %" PRIu64
                          " bytes long in the header; only "
                          "the one zero byte the assembler adds may lie after the end",
                          fname, name, (uint64_t)s.value, (uint64_t)size);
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
 *   all the same (AOUT_REF_ANY). For such an object the link information is only the real
 *   linker's when no data symbol is referred to before it is defined (BUGS.md, N18).
 *
 * Returns the length of the link name in `out` and sets *data_ref to 0, 1 or AOUT_REF_ANY; -1
 * if the name does not fit a symbolic field.
 */
int aout_reference_name(const char *name, uint8_t out[256], int *data_ref)
{
    size_t n = strlen(AOUT_REF_PREFIX); /* both prefixes are this long */

    *data_ref = AOUT_REF_ANY;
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
int aout_is_reference_name(const char *name)
{
    size_t n = strlen(AOUT_REF_PREFIX);
    return strncmp(name, AOUT_REF_PREFIX, n) == 0 || strncmp(name, AOUT_DRF_PREFIX, n) == 0;
}

/*
 * A SECOND PROGRAM IN ONE MODULE: "planc_start_K"
 *
 * Rule: "planc_start" marks the main start address of the module's first PROGRAM;
 *   "planc_start_K" (K = 2, 3 ...) that of a further PROGRAM of the same module. Each is
 *   carried out as an MSA group, in its place; the linker keeps the first and warns about
 *   the others (link.c, exec_msa).
 * Why: PLANC-500 G compiles two PROGRAMs in one module with no message and writes two MSA
 *   groups (probe tests/oracle/dcl/QR01, listing lines 5 and 8). One nd500-as object can
 *   define "planc_start" once only.
 */
int aout_is_start_symbol(const char *name)
{
    size_t n = strlen(AOUT_START_SYMBOL);
    const char *p;

    if (strncmp(name, AOUT_START_SYMBOL, n) != 0)
    {
        return 0;
    }
    p = name + n;
    if (*p == '\0')
    {
        return 1;
    }
    if (*p != '_' || p[1] < '0' || p[1] > '9')
    {
        return 0;
    }
    for (p++; *p >= '0' && *p <= '9'; p++)
    {
    }
    return *p == '\0';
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

/* The marks: marks[2n] is the text offset of pair n, marks[2n + 1] its data offset;
 * AOUT_NO_MARK where a half has not been seen. */

/* Read the marks (planc_syncN_t / planc_syncN_d) into ld->marks. Returns 0, or -1 with the
 * reason in ld->err. */
static int aout_read_marks(struct aout_order_list *ld)
{
    const aout_file *f = ld->f;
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

        int named = aout_symbol_at(f, i, &s) == 0;

        /* A debugger symbol is no part of the link, and one may have no name at all: the
         * line entry .stabd of planc -g has name offset 0 (measured: nd500-as object of
         * N100A, 2026-11-22). aout_symbol_at sets the type before it looks at the name. */
        if ((s.type & AOUT_N_STAB) != 0)
        {
            continue;
        }
        if (!named)
        {
            aorder_fail(ld, "%s: symbol %" PRIu64 " has its name outside the string table", name,
                        (uint64_t)i);
            return -1;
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
            aorder_fail(ld,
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
            aorder_fail(ld,
                        "%s: the marks planc_sync%" PRIu64 "_t and planc_sync%" PRIu64
                        "_d are not a pair, or "
                        "lie in front of the pair before them",
                        name, (uint64_t)i, (uint64_t)i);
            return -1;
        }
    }
    return 0;
}

/* Parse the unsigned decimal number at *pp; returns 1 and advances, or 0. */
static int aout_mark_number(const char **pp, uint32_t *v)
{
    const char *p = *pp;
    uint32_t x = 0;
    if (*p < '0' || *p > '9')
    {
        return 0;
    }
    while (*p >= '0' && *p <= '9')
    {
        if (x > 100000000u)
        {
            return 0;
        }
        x = x * 10 + (uint32_t)(*p - '0');
        p++;
    }
    *pp = p;
    *v = x;
    return 1;
}

static int aout_span_compare(const void *pa, const void *pb)
{
    const struct aout_span *a = (const struct aout_span *)pa;
    const struct aout_span *b = (const struct aout_span *)pb;
    return a->from < b->from ? -1 : (a->from > b->from ? 1 : 0);
}

static int aout_late_compare(const void *pa, const void *pb)
{
    uint32_t a = *(const uint32_t *)pa;
    uint32_t b = *(const uint32_t *)pb;
    return a < b ? -1 : (a > b ? 1 : 0);
}

static int aout_jump_compare(const void *pa, const void *pb)
{
    uint32_t a = ((const struct aout_jump *)pa)->at;
    uint32_t b = ((const struct aout_jump *)pb)->at;
    return a < b ? -1 : (a > b ? 1 : 0);
}

/* What aout_read_extras works on: the object list, the size of the per-number tables and the
 * two storage tables (start and end of each planc_stoN_d / planc_enoN_d pair). */
struct extras_marks
{
    struct aout_order_list *ld;
    size_t n;
    uint32_t *start;
    uint32_t *end;
};

/* Allocate the tables of aout_read_extras and fill the number tables with "no mark".
 * Returns 0, or -1 (reason in ld->err) when memory is short; the caller frees start and end. */
static int extras_alloc(struct extras_marks *m)
{
    struct aout_order_list *ld = m->ld;
    size_t n = m->n;
    size_t i;

    ld->spans = (struct aout_span *)calloc(n, sizeof *ld->spans);
    ld->lates = (uint32_t *)calloc(n, sizeof *ld->lates);
    ld->jumps = (struct aout_jump *)calloc(n, sizeof *ld->jumps);
    ld->ends = (uint32_t *)calloc(n, sizeof *ld->ends);
    ld->rds = (uint32_t *)malloc(n * sizeof *ld->rds);
    ld->mod_t = (uint32_t *)malloc(n * sizeof *ld->mod_t);
    ld->mod_d = (uint32_t *)malloc(n * sizeof *ld->mod_d);
    ld->nmods = 1;
    m->start = (uint32_t *)malloc(n * sizeof *m->start);
    m->end = (uint32_t *)malloc(n * sizeof *m->end);
    ld->nspans = 0;
    ld->nlates = 0;
    ld->njumps = 0;
    ld->nends = 0;
    ld->nrds = 0;
    if (ld->spans == NULL || ld->lates == NULL || ld->jumps == NULL || ld->ends == NULL ||
        ld->rds == NULL || ld->mod_t == NULL || ld->mod_d == NULL || m->start == NULL ||
        m->end == NULL)
    {
        aorder_fail(ld, "out of memory");
        return -1;
    }
    for (i = 0; i < n; i++)
    {
        m->start[i] = AOUT_NO_MARK;
        m->end[i] = AOUT_NO_MARK;
        if (ld->rds != NULL && ld->mod_t != NULL && ld->mod_d != NULL)
        {
            ld->rds[i] = AOUT_NO_MARK;
            ld->mod_t[i] = AOUT_NO_MARK;
            ld->mod_d[i] = AOUT_NO_MARK;
        }
    }
    return 0;
}

/* planc_stoN_d / planc_enoN_d: remember the place. Returns 0, or -1 with the reason in ld->err. */
static int extras_store_mark(struct extras_marks *m, const aout_symbol *s)
{
    const aout_file *f = m->ld->f;
    size_t ls = strlen(AOUT_STORE_START_PREFIX);
    int is_start = strncmp(s->name, AOUT_STORE_START_PREFIX, ls) == 0;
    const char *p = s->name + ls;
    uint32_t number = 0;

    if (!aout_mark_number(&p, &number) || strcmp(p, "_d") != 0 || number >= m->n ||
        s->type != AOUT_N_DATA || s->value > f->header.data ||
        (is_start ? m->start : m->end)[number] != AOUT_NO_MARK)
    {
        aorder_fail(m->ld, "%s: the storage mark '%s' is wrong or given twice", m->ld->name,
                    s->name);
        return -1;
    }
    (is_start ? m->start : m->end)[number] = s->value;
    return 0;
}

/* planc_jmpN_lL_t, or the older planc_jmpN_t (label AOUT_NO_MARK). A name that is not one of
 * ours is skipped. Returns 0, or -1 (reason in ld->err). */
static int extras_jump_mark(struct extras_marks *m, const aout_symbol *s)
{
    struct aout_order_list *ld = m->ld;
    const aout_file *f = ld->f;
    const char *p = s->name + strlen(AOUT_JUMP_PREFIX);
    uint32_t number = 0;
    uint32_t label = AOUT_NO_MARK;

    if (!aout_mark_number(&p, &number))
    {
        return 0; /* not one of ours */
    }
    if (p[0] == '_' && p[1] == 'l')
    {
        p += 2;
        if (!aout_mark_number(&p, &label))
        {
            return 0; /* not one of ours */
        }
    }
    if (strcmp(p, "_t") != 0)
    {
        return 0; /* not one of ours */
    }
    if (s->type != AOUT_N_TEXT || s->value < 2u || s->value > f->header.text)
    {
        aorder_fail(ld, "%s: the jump mark '%s' is wrong", ld->name, s->name);
        return -1;
    }
    ld->jumps[ld->njumps].at = s->value - 2u;
    ld->jumps[ld->njumps].label = label;
    ld->njumps++;
    return 0;
}

/* planc_modN_t / planc_modN_d. A name that is not one of ours is skipped. Returns 0, or -1. */
static int extras_module_mark(struct extras_marks *m, const aout_symbol *s)
{
    struct aout_order_list *ld = m->ld;
    const aout_file *f = ld->f;
    int is_text;
    const char *p = s->name + strlen(AOUT_MODULE_PREFIX);
    uint32_t number = 0;

    if (!aout_mark_number(&p, &number) || (strcmp(p, "_t") != 0 && strcmp(p, "_d") != 0))
    {
        return 0; /* not one of ours */
    }
    is_text = strcmp(p, "_t") == 0;
    if (number == 0 || number >= m->n || s->type != (is_text ? AOUT_N_TEXT : AOUT_N_DATA) ||
        s->value > (is_text ? f->header.text : f->header.data) ||
        (is_text ? ld->mod_t : ld->mod_d)[number] != AOUT_NO_MARK)
    {
        aorder_fail(ld, "%s: the module mark '%s' is wrong or given twice", ld->name, s->name);
        return -1;
    }
    (is_text ? ld->mod_t : ld->mod_d)[number] = s->value;
    if (number + 1 > ld->nmods)
    {
        ld->nmods = number + 1;
    }
    return 0;
}

/* The routine-data mark. A name that is not one of ours is skipped. Returns 0, or -1. */
static int extras_routine_mark(struct extras_marks *m, const aout_symbol *s)
{
    struct aout_order_list *ld = m->ld;
    const aout_file *f = ld->f;
    const char *p = s->name + strlen(AOUT_ROUTINE_DATA_PREFIX);
    uint32_t number = 0;

    if (!aout_mark_number(&p, &number) || strcmp(p, "_d") != 0)
    {
        return 0; /* not one of ours */
    }
    if (s->type != AOUT_N_DATA || s->value > f->header.data)
    {
        aorder_fail(ld, "%s: the routine mark '%s' is wrong", ld->name, s->name);
        return -1;
    }
    if (number >= m->n || ld->rds[number] != AOUT_NO_MARK)
    {
        aorder_fail(ld, "%s: the routine mark '%s' is given twice", ld->name, s->name);
        return -1;
    }
    ld->rds[number] = s->value;
    if (number + 1 > ld->nrds)
    {
        ld->nrds = number + 1;
    }
    return 0;
}

/* The nested-end mark. A name that is not one of ours is skipped. Returns 0, or -1. */
static int extras_nested_end_mark(struct extras_marks *m, const aout_symbol *s)
{
    struct aout_order_list *ld = m->ld;
    const aout_file *f = ld->f;
    const char *p = s->name + strlen(AOUT_NESTED_END_PREFIX);
    uint32_t number = 0;

    if (!aout_mark_number(&p, &number) || strcmp(p, "_t") != 0)
    {
        return 0; /* not one of ours */
    }
    if (s->type != AOUT_N_TEXT || s->value > f->header.text)
    {
        aorder_fail(ld, "%s: the end mark '%s' is wrong", ld->name, s->name);
        return -1;
    }
    ld->ends[ld->nends++] = s->value;
    return 0;
}

/* planc_lateN_bB_t. A name that is not one of ours is skipped. Returns 0, or -1. */
static int extras_late_mark(struct extras_marks *m, const aout_symbol *s)
{
    struct aout_order_list *ld = m->ld;
    const aout_file *f = ld->f;
    const char *p = s->name + strlen(AOUT_LATE_PREFIX);
    uint32_t number = 0;
    uint32_t back = 0;

    if (!aout_mark_number(&p, &number) || p[0] != '_' || p[1] != 'b')
    {
        return 0; /* not one of ours */
    }
    p += 2;
    if (!aout_mark_number(&p, &back) || strcmp(p, "_t") != 0 || s->type != AOUT_N_TEXT ||
        s->value < back + 4u || s->value > f->header.text)
    {
        aorder_fail(ld, "%s: the late mark '%s' is wrong", ld->name, s->name);
        return -1;
    }
    ld->lates[ld->nlates++] = s->value - back - 4u;
    return 0;
}

/* Take one local symbol in: pick the mark kind by the name prefix. Returns 0, or -1. */
static int extras_symbol(struct extras_marks *m, const aout_symbol *s)
{
    size_t ls = strlen(AOUT_STORE_START_PREFIX);

    if (strncmp(s->name, AOUT_STORE_START_PREFIX, ls) == 0 ||
        strncmp(s->name, AOUT_STORE_END_PREFIX, ls) == 0)
    {
        return extras_store_mark(m, s);
    }
    if (strncmp(s->name, AOUT_JUMP_PREFIX, strlen(AOUT_JUMP_PREFIX)) == 0)
    {
        return extras_jump_mark(m, s);
    }
    if (strncmp(s->name, AOUT_MODULE_PREFIX, strlen(AOUT_MODULE_PREFIX)) == 0)
    {
        return extras_module_mark(m, s);
    }
    if (strncmp(s->name, AOUT_ROUTINE_DATA_PREFIX, strlen(AOUT_ROUTINE_DATA_PREFIX)) == 0)
    {
        return extras_routine_mark(m, s);
    }
    if (strncmp(s->name, AOUT_NESTED_END_PREFIX, strlen(AOUT_NESTED_END_PREFIX)) == 0)
    {
        return extras_nested_end_mark(m, s);
    }
    if (strncmp(s->name, AOUT_LATE_PREFIX, strlen(AOUT_LATE_PREFIX)) == 0)
    {
        return extras_late_mark(m, s);
    }
    return 0;
}

/* Pair the storage starts with the ends into ld->spans, and check the module marks lie in
 * order. Returns 0, or -1 with the reason in ld->err. */
static int extras_pair_marks(struct extras_marks *m)
{
    struct aout_order_list *ld = m->ld;
    const char *name = ld->name;
    size_t i;

    for (i = 0; i < m->n; i++)
    {
        if (m->start[i] == AOUT_NO_MARK && m->end[i] == AOUT_NO_MARK)
        {
            continue;
        }
        if (m->start[i] == AOUT_NO_MARK || m->end[i] == AOUT_NO_MARK || m->end[i] <= m->start[i])
        {
            aorder_fail(ld, "%s: the storage marks planc_sto%" PRIu64 "_d and planc_eno%" PRIu64
                            "_d are not a pair with a byte between them",
                        name, (uint64_t)i, (uint64_t)i);
            return -1;
        }
        ld->spans[ld->nspans].from = m->start[i];
        ld->spans[ld->nspans].to = m->end[i];
        ld->nspans++;
    }
    for (i = 1; i < ld->nmods; i++)
    {
        if (ld->mod_t[i] == AOUT_NO_MARK || ld->mod_d[i] == AOUT_NO_MARK ||
            (i > 1 && (ld->mod_t[i] < ld->mod_t[i - 1] || ld->mod_d[i] < ld->mod_d[i - 1])))
        {
            aorder_fail(ld,
                        "%s: the module marks planc_mod%" PRIu64 "_t and planc_mod%" PRIu64
                        "_d are not a pair, or lie in front of the module before them",
                        name, (uint64_t)i, (uint64_t)i);
            return -1;
        }
    }
    return 0;
}

/*
 * THE STORAGE AND LATE MARKS: "planc_stoN_d", "planc_enoN_d", "planc_lateN_bB_t"
 *
 * Rule: a pair planc_stoN_d / planc_enoN_d (local, in the data) says that the bytes between
 *   the two are declared storage, which the real compiler writes as "REP n, LDI 0". A symbol
 *   planc_lateN_bB_t (local, in the text) says that the four bytes which end B bytes in front
 *   of it are a value the real compiler writes as zeros and patches at the end of the
 *   routine with FMO + ADI (the frame size of INIT, ENTM and ENTS). Only ndl_emit_nrf reads
 *   them; the loader of ndlink goes on to read the object as it is.
 * Evidence: docs/measurements/emit-nrf-2026-10-20.md; src/planc/be-nd500/emit.c, "THE STORAGE AND
 *   LATE MARKS", is the writer.
 * Limit: a start without an end (or the other way round), a run that is empty or outside the
 *   data, and a late value outside the text stop the conversion.
 */
static int aout_read_extras(struct aout_order_list *ld)
{
    const aout_file *f = ld->f;
    struct extras_marks m;
    size_t i;
    int rc = -1;

    m.ld = ld;
    m.n = f->nsymbols + 1;
    m.start = NULL;
    m.end = NULL;
    if (extras_alloc(&m) != 0)
    {
        goto done;
    }
    for (i = 0; i < f->nsymbols; i++)
    {
        aout_symbol s;

        aout_symbol_at(f, i, &s);
        if ((s.type & AOUT_N_STAB) != 0 || (s.type & AOUT_N_EXT) != 0)
        {
            continue;
        }
        if (extras_symbol(&m, &s) != 0)
        {
            goto done;
        }
    }
    if (extras_pair_marks(&m) != 0)
    {
        goto done;
    }
    qsort(ld->spans, ld->nspans, sizeof *ld->spans, aout_span_compare);
    qsort(ld->lates, ld->nlates, sizeof *ld->lates, aout_late_compare);
    qsort(ld->jumps, ld->njumps, sizeof *ld->jumps, aout_jump_compare);
    qsort(ld->ends, ld->nends, sizeof *ld->ends, aout_late_compare);
    rc = 0;
done:
    free(m.start);
    free(m.end);
    return rc;
}

/* List the global symbols the object defines as orders. Symbols that are not global are not
 * needed: a relocation against one carries the segment type, not the symbol. Returns 0, or
 * -1 with the reason in ld->err. */
static int aout_list_definitions(struct aout_order_list *ld)
{
    const aout_file *f = ld->f;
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
                aorder_fail(ld, "%s: '%s' is a common symbol (BUGS.md, ndlink N16)", name, s.name);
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
            aorder_fail(ld,
                        "%s: global symbol '%s' has type %XH; only text and data "
                        "symbols are done (BUGS.md, ndlink N16)",
                        name, s.name, s.type);
            return -1;
        }
        if (s.value > (is_data ? f->header.data : f->header.text))
        {
            aorder_fail(ld, "%s: symbol '%s' lies outside its segment", name, s.name);
            return -1;
        }
        /* A name with a reference prefix stands for a use of the name, never for the
         * name itself (aout_reference_name). */
        if (aout_is_reference_name(s.name))
        {
            aorder_fail(ld,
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
        o->place = s.value;
        o->rank = 0;
        o->seq = ld->norders++;
    }
    return 0;
}

/* List the relocations of the text, then of the data, as orders. */
static void aout_list_relocations(struct aout_order_list *ld)
{
    const aout_file *f = ld->f;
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
            o->place = r.address;
            o->rank = 1;
            o->seq = ld->norders++;
        }
    }
}

/* Where each order stands in the stream (the two rules at AOUT_SYNC_PREFIX), then sort. */
static void aout_sort_orders(struct aout_order_list *ld)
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

int aout_order_build(struct aout_order_list *ld)
{
    const aout_file *f = ld->f;
    int result = -1;

    ld->orders = (struct aout_order *)malloc((f->nsymbols + f->ntext_relocs + f->ndata_relocs + 1) *
                                             sizeof *ld->orders);
    ld->marks = (uint32_t *)malloc((2 * f->nsymbols + 2) * sizeof *ld->marks);
    ld->norders = 0;
    ld->nmarks = 0;
    ld->spans = NULL;
    ld->nspans = 0;
    ld->lates = NULL;
    ld->nlates = 0;
    ld->jumps = NULL;
    ld->njumps = 0;
    ld->ends = NULL;
    ld->nends = 0;
    ld->rds = NULL;
    ld->nrds = 0;
    ld->mod_t = NULL;
    ld->mod_d = NULL;
    ld->nmods = 0;
    ld->err[0] = '\0';
    if (ld->orders == NULL || ld->marks == NULL)
    {
        aorder_fail(ld, "out of memory");
    }
    else if (aout_read_marks(ld) == 0 && aout_read_extras(ld) == 0 &&
             aout_list_definitions(ld) == 0)
    {
        aout_list_relocations(ld);
        aout_sort_orders(ld);
        result = 0;
    }
    if (result != 0)
    {
        aout_order_free(ld);
    }
    return result;
}

void aout_order_free(struct aout_order_list *ld)
{
    free(ld->orders);
    free(ld->marks);
    free(ld->spans);
    free(ld->lates);
    free(ld->jumps);
    free(ld->ends);
    free(ld->rds);
    free(ld->mod_t);
    free(ld->mod_d);
    ld->mod_t = NULL;
    ld->mod_d = NULL;
    ld->nmods = 0;
    ld->rds = NULL;
    ld->nrds = 0;
    ld->ends = NULL;
    ld->nends = 0;
    ld->spans = NULL;
    ld->lates = NULL;
    ld->jumps = NULL;
    ld->nspans = 0;
    ld->nlates = 0;
    ld->njumps = 0;
    ld->orders = NULL;
    ld->marks = NULL;
    ld->norders = 0;
    ld->nmarks = 0;
}
