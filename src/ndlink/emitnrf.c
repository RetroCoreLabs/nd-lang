/*
 * emitnrf.c - see emitnrf.h.
 *
 * One object becomes one module: BEG, the groups of the pieces in the order of aorder.h,
 * END. The group formats are those of nrf.h. The NRF is not the real compiler's file byte
 * for byte (docs/measurements/emit-nrf-2026-10-20.md section 4, BUGS.md N21): it has no REP
 * groups for declared storage (an a.out object does not tell declared zeros from other
 * zeros) and no FMO + ADI patches (forward references and late values). The real linker
 * makes the same domain from it all the same.
 */
#include "emitnrf.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aorder.h"
#include "aout.h"
#include "nrf.h"

/* The most bytes a numeric field of LDI holds (nrf.h: NL is three bits). */
#define EMIT_LDI_MAX 7u
/* The largest count of an LDN with a one-byte count (read as unsigned). */
#define EMIT_LDN_MAX 255u

/* The module being written. */
struct emit
{
    const aout_file *f;
    const char *fname;
    char *err;
    size_t errsz;
    uint8_t *buf;
    size_t len;
    size_t cap;
    uint32_t text_len;
    uint32_t data_len;
    uint32_t pos[2]; /* [0] text bytes written so far, [1] data bytes written so far */
    int mode;        /* -1 none yet, 0 program, 1 data */
};

static int emit_fail(struct emit *e, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(e->err, e->errsz, fmt, ap);
    va_end(ap);
    return -1;
}

static int put_bytes(struct emit *e, const uint8_t *p, size_t n)
{
    if (e->len + n > e->cap)
    {
        size_t cap = e->cap ? e->cap : 4096;
        uint8_t *nb;
        while (cap < e->len + n)
        {
            cap *= 2;
        }
        nb = (uint8_t *)realloc(e->buf, cap);
        if (nb == NULL)
        {
            return emit_fail(e, "out of memory");
        }
        e->buf = nb;
        e->cap = cap;
    }
    if (n > 0)
    {
        memcpy(e->buf + e->len, p, n);
    }
    e->len += n;
    return 0;
}

/* One group: control number, numeric field of nl bytes holding `value`, symbolic field. */
static int put_group(struct emit *e, unsigned control, unsigned nl, int32_t value,
                     const uint8_t *sym, unsigned sl)
{
    uint8_t head[8];
    unsigned i;
    head[0] = NRF_CONTROL_BYTE(control, nl);
    for (i = 0; i < nl; i++)
    {
        head[1 + i] = (uint8_t)((uint32_t)value >> (8u * (nl - 1u - i)));
    }
    if (put_bytes(e, head, 1u + nl) != 0)
    {
        return -1;
    }
    if (nrf_has_symbol(control))
    {
        uint8_t l = (uint8_t)sl;
        if (put_bytes(e, &l, 1) != 0 || put_bytes(e, sym, sl) != 0)
        {
            return -1;
        }
    }
    return 0;
}

/* Switch to program mode (0) or data mode (1) if not there. */
static int set_mode(struct emit *e, int mode)
{
    if (e->mode == mode)
    {
        return 0;
    }
    e->mode = mode;
    return put_group(e, mode ? NRF_DMO : NRF_PMO, 0, 0, NULL, 0);
}

/* Write the bytes of one part from the position written so far up to `to`. A run of up to

 * seven bytes is an LDI, a longer one an LDN with its count (nrf.h); a run over 255 bytes
 * is cut into several. */
static int emit_upto(struct emit *e, int in_data, uint32_t to)
{
    const uint8_t *part = in_data ? e->f->data : e->f->text;
    uint32_t from = e->pos[in_data];
    uint32_t n;

    if (to < from)
    {
        return emit_fail(e,
                         "%s: an order at %" PRIX32 "H lies behind the position %" PRIX32
                         "H already written in the %s",
                         e->fname, to, from, in_data ? "data" : "text");
    }
    n = to - from;
    if (n == 0)
    {
        return 0;
    }
    if (set_mode(e, in_data) != 0)
    {
        return -1;
    }
    while (n > 0)
    {
        uint32_t chunk = n > EMIT_LDN_MAX ? EMIT_LDN_MAX : n;
        uint8_t head[2];
        if (chunk <= EMIT_LDI_MAX)
        {
            /* LDI: the bytes ARE the numeric field. */
            head[0] = NRF_CONTROL_BYTE(NRF_LDI, chunk);
            if (put_bytes(e, head, 1) != 0)
            {
                return -1;
            }
        }
        else
        {
            /* LDN: a count of one byte, as in every LDN of the real files (31862 + 320 of
             * them in the libraries and the real objects; none has a longer count, and
             * a two-byte count was measured to load nothing, docs/measurements/emit-nrf-2026-10-20.md). */
            head[0] = NRF_CONTROL_BYTE(NRF_LDN, 1);
            head[1] = (uint8_t)chunk;
            if (put_bytes(e, head, 2) != 0)
            {
                return -1;
            }
        }
        if (put_bytes(e, part + from, chunk) != 0)
        {
            return -1;
        }
        from += chunk;
        n -= chunk;
    }
    e->pos[in_data] = to;
    return 0;
}

/* One relocation, at its place. */
static int emit_relocation(struct emit *e, const struct aout_order *o)
{
    aout_reloc r;
    const uint8_t *field;
    uint32_t value;
    int in_data = (int)o->in_data;
    const uint32_t limit = in_data ? e->data_len : e->text_len;

    aout_reloc_at(e->f, in_data, o->index, &r);
    if (r.length != AOUT_RLEN_LONG || r.pcrel != 0 || r.pad != 0)
    {
        return emit_fail(e,
                         "%s: a relocation that is not four bytes long and absolute "
                         "(BUGS.md, ndlink N17)",
                         e->fname);
    }
    if (r.address > limit || limit - r.address < 4)
    {
        return emit_fail(e, "%s: a relocation at %" PRIX32 "H lies outside the %s", e->fname,
                         r.address, in_data ? "data" : "text");
    }
    if (emit_upto(e, in_data, r.address) != 0)
    {
        return -1;
    }
    field = (in_data ? e->f->data : e->f->text) + r.address;
    value = ((uint32_t)field[0] << 24) | ((uint32_t)field[1] << 16) | ((uint32_t)field[2] << 8) |
            field[3];

    if (r.is_extern)
    {
        aout_symbol s;
        uint8_t name[256];
        int data_ref;
        int len;
        if (r.symbolnum >= e->f->nsymbols || aout_symbol_at(e->f, r.symbolnum, &s) != 0)
        {
            return emit_fail(e, "%s: a relocation names a symbol that is not in the table",
                             e->fname);
        }
        len = aout_reference_name(s.name, name, &data_ref);
        if (len < 0)
        {
            return emit_fail(e, "%s: symbol name longer than 255 bytes", e->fname);
        }
        if (set_mode(e, in_data) != 0)
        {
            return -1;
        }
        /* NL 0: the value fills four bytes; NL 4: four bytes and the numeric value is added
         * (link.c, reference_symbol). */
        if (put_group(e, data_ref == 1 ? NRF_DRF : NRF_REF, value ? 4u : 0u, (int32_t)value, name,
                      (unsigned)len) != 0)
        {
            return -1;
        }
    }
    else
    {
        unsigned kind = r.symbolnum & AOUT_N_TYPE;
        if (kind == AOUT_N_ABS)
        {
            /* An absolute field stays four plain bytes. */
            if (emit_upto(e, in_data, r.address + 4) != 0)
            {
                return -1;
            }
            return 0;
        }
        if (kind != AOUT_N_TEXT && kind != AOUT_N_DATA)
        {
            return emit_fail(e, "%s: a relocation has segment type %XH", e->fname, kind);
        }
        if (set_mode(e, in_data) != 0)
        {
            return -1;
        }
        /* APA is PP + numeric, ADA is DP + numeric; the field holds the offset in the
         * part it refers to, PP and DP are the positions written so far (link.c). */
        if (put_group(e, kind == AOUT_N_TEXT ? NRF_APA : NRF_ADA, 4,
                      (int32_t)(value - e->pos[kind == AOUT_N_DATA]), NULL, 0) != 0)
        {
            return -1;
        }
    }
    e->pos[in_data] = r.address + 4;
    return 0;
}

/* One definition, at its place. */
static int emit_definition(struct emit *e, const struct aout_order *o)
{
    aout_symbol s;
    uint8_t name[256];
    int len;
    int in_data = (int)o->in_data;

    aout_symbol_at(e->f, o->index, &s);
    if (emit_upto(e, in_data, s.value) != 0)
    {
        return -1;
    }
    if (set_mode(e, in_data) != 0)
    {
        return -1;
    }
    if (strcmp(s.name, AOUT_START_SYMBOL) == 0)
    {
        if (in_data)
        {
            return emit_fail(e, "%s: '%s' must be in the text", e->fname, AOUT_START_SYMBOL);
        }
        return put_group(e, NRF_MSA, 0, 0, NULL, 0);
    }
    len = aout_link_name(s.name, name);
    if (len < 0)
    {
        return emit_fail(e, "%s: symbol name longer than 255 bytes", e->fname);
    }
    return put_group(e, in_data ? NRF_DDF : NRF_DEF, 0, 0, name, (unsigned)len);
}

/* For an object with no marks: the order of an address, a definition before a relocation. */
static int by_address(const void *pa, const void *pb)
{
    const struct aout_order *a = *(const struct aout_order *const *)pa;
    const struct aout_order *b = *(const struct aout_order *const *)pb;
    if (a->place != b->place)
    {
        return a->place < b->place ? -1 : 1;
    }
    if (a->is_reloc != b->is_reloc)
    {
        return a->is_reloc < b->is_reloc ? -1 : 1;
    }
    return a->seq < b->seq ? -1 : (a->seq > b->seq ? 1 : 0);
}

/* Write the orders of one piece (one part, offsets from lo to hi), then the bytes behind
 * the last of them up to hi. */
static int emit_piece(struct emit *e, const struct aout_order_list *ol, int in_data, uint32_t lo,
                      uint32_t hi, int last, const struct aout_order **scratch)
{
    size_t n = 0;
    size_t i;
    for (i = 0; i < ol->norders; i++)
    {
        const struct aout_order *o = &ol->orders[i];
        uint32_t at = o->place;
        if ((int)o->in_data != in_data)
        {
            continue;
        }
        /* A relocation's own address is its place; a definition's is its value. */
        if (at < lo || (!last && at >= hi))
        {
            continue;
        }
        scratch[n++] = o;
    }
    if (ol->nmarks == 0 && n > 1)
    {
        qsort(scratch, n, sizeof *scratch, by_address);
    }
    for (i = 0; i < n; i++)
    {
        int rc =
            scratch[i]->is_reloc ? emit_relocation(e, scratch[i]) : emit_definition(e, scratch[i]);
        if (rc != 0)
        {
            return -1;
        }
    }
    return emit_upto(e, in_data, hi);
}

int ndl_emit_nrf(const uint8_t *buf, size_t len, const char *fname, unsigned language,
                 uint8_t **out, size_t *outlen, char *err, size_t errsz)
{
    struct emit e;
    aout_file f;
    struct aout_order_list ol;
    const struct aout_order **scratch;
    const char *why = "";
    size_t m;
    int rc = -1;
    uint8_t beg[2];
    uint32_t prev_t = 0;
    uint32_t prev_d = 0;

    memset(&e, 0, sizeof e);
    memset(&ol, 0, sizeof ol);
    e.f = &f;
    e.fname = fname;
    e.err = err;
    e.errsz = errsz;
    e.mode = -1;
    *out = NULL;
    *outlen = 0;
    if (language > NRF_LANG_BASIC)
    {
        return emit_fail(&e, "%s: unknown language code %u", fname, language);
    }
    if (aout_open(buf, len, &f, &why) != 0)
    {
        return emit_fail(&e, "%s: %s", fname, why);
    }
    if (f.header.bss != 0)
    {
        return emit_fail(&e, "%s: the object has %" PRIu32 " bytes of bss (BUGS.md, ndlink N16)",
                         fname, f.header.bss);
    }
    if (aout_true_length(fname, err, errsz, &f, AOUT_TEXT_END_SYMBOL, AOUT_N_TEXT, f.text,
                         f.header.text, &e.text_len) != 0 ||
        aout_true_length(fname, err, errsz, &f, AOUT_DATA_END_SYMBOL, AOUT_N_DATA, f.data,
                         f.header.data, &e.data_len) != 0)
    {
        return -1;
    }
    ol.f = &f;
    ol.name = fname;
    if (aout_order_build(&ol) != 0)
    {
        snprintf(err, errsz, "%s", ol.err);
        return -1;
    }
    scratch = (const struct aout_order **)malloc((ol.norders + 1) * sizeof *scratch);
    if (scratch == NULL)
    {
        aout_order_free(&ol);
        return emit_fail(&e, "out of memory");
    }

    /* BEG: priority 0 and the language (nrf.h, enum nrf_beg_numeric). */
    beg[0] = 0;
    beg[1] = (uint8_t)language;
    if (put_group(&e, NRF_BEG, 2, (int32_t)((beg[0] << 8) | beg[1]), NULL, 0) != 0)
    {
        goto done;
    }
    /* The pieces: text up to mark 0, data up to mark 0, text up to mark 1, ... then the
     * rest of the text and the rest of the data (aorder.c, AOUT_SYNC_PREFIX). */
    for (m = 0; m <= ol.nmarks; m++)
    {
        int last = m == ol.nmarks;
        uint32_t t_hi = last ? e.text_len : ol.marks[2 * m];
        uint32_t d_hi = last ? e.data_len : ol.marks[2 * m + 1];
        if (emit_piece(&e, &ol, 0, prev_t, t_hi, last, scratch) != 0 ||
            emit_piece(&e, &ol, 1, prev_d, d_hi, last, scratch) != 0)
        {
            goto done;
        }
        prev_t = t_hi;
        prev_d = d_hi;
    }
    if (put_group(&e, NRF_END, 0, 0, NULL, 0) != 0)
    {
        goto done;
    }
    rc = 0;
done:
    free(scratch);
    aout_order_free(&ol);
    if (rc != 0)
    {
        free(e.buf);
        return -1;
    }
    *out = e.buf;
    *outlen = e.len;
    return 0;
}
