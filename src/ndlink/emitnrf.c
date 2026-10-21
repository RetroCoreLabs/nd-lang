/*
 * emitnrf.c - see emitnrf.h.
 *
 * One object becomes one module: BEG, the groups of the pieces in the order of aorder.h,
 * END. The group formats are those of nrf.h. For an object of our compiler with its marks
 * (aorder.h: storage, late values, jump distances, ends of nested routines, routine data,
 * modules) the NRF is the real compiler's file byte for byte: 203 of 203 probes
 * (docs/measurements/emit-nrf-2026-10-20.md section 4, ctest emitnrf_bytes_nd500). Declared
 * storage is REP, a reference to an address that is not written yet is written as the base
 * of the part and patched with PMO, FMO, ADI when the stream reaches the address, and the
 * frame size of an entry instruction and the distance of a forward jump are patched at the
 * end of the routine / at the label. An object without marks gets the groups its tables
 * give; only the forward references are patched then.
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

/* A text field that names an address not written yet: the real compiler writes the field
 * as the base of its part (APA or ADA with the position negated, so the field is zero) and,
 * when the label is defined, goes back with PMO, FMO, ADI target (N21). */
struct emit_pending
{
    uint32_t field;  /* offset of the field in the text */
    uint32_t len;    /* its length: 4 for an address, 2 for the distance of a jump */
    uint32_t target; /* offset of the address in its part */
    int target_in_data;
    unsigned adi_nl; /* ADI numeric length: 4, with the target; 2, with target - field (a jump) */
    int32_t adi;     /* the value ADI adds */
};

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
    const struct aout_order_list *ol; /* the marks: spans of declared storage, late fields */
    uint8_t *text;   /* the text with the late fields set to zero (they are patched later) */
    struct emit_pending *pend; /* forward references written as zero and patched later */
    size_t npend;
    size_t cappend;
    uint32_t base[2]; /* [0] text offset, [1] data offset where the module being written starts */
    const struct aout_order **scratch; /* room for the orders of one piece (emit_piece) */
    unsigned language;                 /* the language code written in BEG */
    uint32_t prev_t;                   /* text offset where the previous piece group ended */
    uint32_t prev_d;                   /* data offset where the previous piece group ended */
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

/* The REP group of one run of declared storage: REP n, then one zero byte (LDI 1 0). The
 * numeric field of REP is one byte up to 127 and four bytes from 128 (measured in 1115 groups
 * of the real objects: 1 to 108 with NL 1, 128 to 1604 with NL 4). */
static int emit_rep(struct emit *e, uint32_t n)
{
    uint8_t zero[2];
    if (set_mode(e, 1) != 0 || put_group(e, NRF_REP, n <= 127u ? 1u : 4u, (int32_t)n, NULL, 0) != 0)
    {
        return -1;
    }
    zero[0] = NRF_CONTROL_BYTE(NRF_LDI, 1);
    zero[1] = 0;
    return put_bytes(e, zero, 2);
}

/* The run of declared storage that starts at `from` in the data, or NULL. */
static const struct aout_span *span_at(const struct emit *e, uint32_t from)
{
    size_t i;
    for (i = 0; i < e->ol->nspans; i++)
    {
        if (e->ol->spans[i].from == from)
        {
            return &e->ol->spans[i];
        }
    }
    return NULL;
}

/* The nearest start of a run of declared storage above `from` (and below `to`), else `to`. */
static uint32_t next_span_start(const struct emit *e, uint32_t from, uint32_t to)
{
    size_t i;
    uint32_t best = to;
    for (i = 0; i < e->ol->nspans; i++)
    {
        uint32_t s = e->ol->spans[i].from;
        if (s > from && s < best)
        {
            best = s;
        }
    }
    return best;
}

/* Patch the forward references whose target the stream has reached in part `in_data`
 * (the position written so far is the target or behind it). Newest reference first - the
 * one whose field lies highest in the text; the real compiler's chain of references to one
 * label runs from the last to the first (measured: GEN18). Each is PMO (always, even in
 * program mode), FMO back to the field, ADI; when any was done, the mode the stream was in
 * is set again. Called before anything is written at or behind the target. A reference
 * whose field is not written yet is not patched (the jump marks are listed in front). */
static int flush_pending(struct emit *e, int in_data)
{
    int cur = e->mode;
    int done = 0;
    for (;;)
    {
        size_t i;
        size_t best = e->npend;
        struct emit_pending p;
        for (i = 0; i < e->npend; i++)
        {
            const struct emit_pending *q = &e->pend[i];
            if (q->target_in_data == in_data && q->target <= e->pos[in_data] &&
                q->field + q->len <= e->pos[0] &&
                (best == e->npend || q->field > e->pend[best].field))
            {
                best = i;
            }
        }
        if (best == e->npend)
        {
            break;
        }
        p = e->pend[best];
        memmove(e->pend + best, e->pend + best + 1, (e->npend - best - 1) * sizeof *e->pend);
        e->npend--;
        if (put_group(e, NRF_PMO, 0, 0, NULL, 0) != 0 ||
            put_group(e, NRF_FMO, 4, -(int32_t)(e->pos[0] - p.field), NULL, 0) != 0 ||
            put_group(e, NRF_ADI, p.adi_nl, p.adi, NULL, 0) != 0)
        {
            return -1;
        }
        e->mode = 0;
        done = 1;
    }
    if (done)
    {
        if (put_group(e, cur ? NRF_DMO : NRF_PMO, 0, 0, NULL, 0) != 0)
        {
            return -1;
        }
        e->mode = cur;
    }
    return 0;
}

/* The smallest target above `from` of a pending reference into part `in_data`, else `to`. */
static uint32_t next_pending(const struct emit *e, int in_data, uint32_t from, uint32_t to)
{
    size_t i;
    uint32_t best = to;
    for (i = 0; i < e->npend; i++)
    {
        if (e->pend[i].target_in_data == in_data && e->pend[i].target > from &&
            e->pend[i].target < best)
        {
            best = e->pend[i].target;
        }
    }
    return best;
}

/* Write the bytes of one part from the position written so far up to `to`. A run of up to
 * seven bytes is an LDI, a longer one an LDN with its count (nrf.h); a run over 255 bytes
 * is cut into several. Declared storage of the data is a REP group. */
static int emit_upto(struct emit *e, int in_data, uint32_t to)
{
    const uint8_t *part = in_data ? e->f->data : e->text;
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
        e->pos[in_data] = from;
        if (flush_pending(e, in_data) != 0)
        {
            return -1;
        }
        chunk = next_pending(e, in_data, from, from + chunk) - from;
        if (in_data)
        {
            const struct aout_span *sp = span_at(e, from);
            if (sp != NULL)
            {
                if (sp->to > from + n)
                {
                    return emit_fail(e, "%s: a run of declared storage crosses an order",
                                     e->fname);
                }
                if (emit_rep(e, sp->to - sp->from) != 0)
                {
                    return -1;
                }
                n -= sp->to - from;
                from = sp->to;
                continue;
            }
            chunk = next_span_start(e, from, from + chunk) - from;
        }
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

/* Make room for one more forward reference in e->pend and return it (not counted yet: the
 * caller fills it in and raises e->npend). NULL, with "out of memory" in the error text, when
 * the table cannot grow. */
static struct emit_pending *pending_next(struct emit *e)
{
    if (e->npend == e->cappend)
    {
        size_t cap = e->cappend ? e->cappend * 2 : 16;
        struct emit_pending *np = (struct emit_pending *)realloc(e->pend, cap * sizeof *np);
        if (np == NULL)
        {
            emit_fail(e, "out of memory");
            return NULL;
        }
        e->pend = np;
        e->cappend = cap;
    }
    return &e->pend[e->npend];
}

/* A relocation against a named symbol: a REF or DRF group. `value` is the field's content. */
static int emit_extern_relocation(struct emit *e, const aout_reloc *r, uint32_t value, int in_data)
{
    aout_symbol s;
    uint8_t name[256];
    int data_ref;
    int len;
    if (r->symbolnum >= e->f->nsymbols || aout_symbol_at(e->f, r->symbolnum, &s) != 0)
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
    return 0;
}

/* A relocation against a place of this module: an APA or ADA group, or four plain bytes for an
 * absolute field. `value` is the field's content. */
static int emit_local_relocation(struct emit *e, const aout_reloc *r, uint32_t value, int in_data)
{
    unsigned kind = r->symbolnum & AOUT_N_TYPE;
    if (kind == AOUT_N_ABS)
    {
        /* An absolute field stays four plain bytes. */
        if (emit_upto(e, in_data, r->address + 4) != 0)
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
    /* A field of the text that names an address which is not written yet: the real
     * compiler writes the base of the part (the field is zero) and patches it when the
     * label is defined (flush_pending). */
    if (!in_data && value >= e->pos[kind == AOUT_N_DATA])
    {
        struct emit_pending *p = pending_next(e);
        if (p == NULL)
        {
            return -1;
        }
        p->field = r->address;
        p->len = 4;
        p->target = value;
        p->target_in_data = kind == AOUT_N_DATA;
        p->adi_nl = 4;
        p->adi = (int32_t)(value - e->base[kind == AOUT_N_DATA]);
        e->npend++;
        /* numeric = base - position, so the field is zero in the module */
        value = e->base[kind == AOUT_N_DATA];
    }
    /* APA is PP + numeric, ADA is DP + numeric; the field holds the offset in the
     * part it refers to, PP and DP are the positions written so far (link.c). */
    if (put_group(e, kind == AOUT_N_TEXT ? NRF_APA : NRF_ADA, 4,
                  (int32_t)(value - e->pos[kind == AOUT_N_DATA]), NULL, 0) != 0)
    {
        return -1;
    }
    return 0; /* the caller sets the position behind the field */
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
    if (emit_upto(e, in_data, r.address) != 0 || set_mode(e, in_data) != 0 ||
        flush_pending(e, in_data) != 0)
    {
        return -1;
    }
    field = (in_data ? e->f->data : e->f->text) + r.address;
    value = ((uint32_t)field[0] << 24) | ((uint32_t)field[1] << 16) | ((uint32_t)field[2] << 8) |
            field[3];

    if (r.is_extern)
    {
        if (emit_extern_relocation(e, &r, value, in_data) != 0)
        {
            return -1;
        }
    }
    else
    {
        /* An absolute field returns 0 here without setting pos below: emit_upto already did. */
        unsigned kind = r.symbolnum & AOUT_N_TYPE;
        if (emit_local_relocation(e, &r, value, in_data) != 0)
        {
            return -1;
        }
        if (kind == AOUT_N_ABS)
        {
            return 0;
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
    if (emit_upto(e, in_data, s.value) != 0 || set_mode(e, in_data) != 0 ||
        flush_pending(e, in_data) != 0)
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
static int emit_piece(struct emit *e, int in_data, uint32_t lo, uint32_t hi, int last)
{
    const struct aout_order_list *ol = e->ol;
    const struct aout_order **scratch = e->scratch;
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

/* The late values of the text in [lo, hi): the real compiler wrote zeros where they stand and
 * patches them when the routine is done: PMO, FMO back to the field, ADI the value, DMO
 * (the mode the next piece starts in is the data). */
static int flush_lates(struct emit *e, uint32_t lo, uint32_t hi)
{
    size_t i;
    for (i = 0; i < e->ol->nlates; i++)
    {
        uint32_t at = e->ol->lates[i];
        uint32_t value;
        if (at < lo || at >= hi)
        {
            continue;
        }
        if (at + 4u > e->pos[0])
        {
            return emit_fail(e, "%s: a late value at %" PRIX32 "H is not written yet", e->fname,
                             at);
        }
        value = ((uint32_t)e->f->text[at] << 24) | ((uint32_t)e->f->text[at + 1] << 16) |
                ((uint32_t)e->f->text[at + 2] << 8) | e->f->text[at + 3];
        if (set_mode(e, 1) != 0 || set_mode(e, 0) != 0 ||
            put_group(e, NRF_FMO, 4, -(int32_t)(e->pos[0] - at), NULL, 0) != 0 ||
            put_group(e, NRF_ADI, 4, (int32_t)value, NULL, 0) != 0 || set_mode(e, 1) != 0)
        {
            return -1;
        }
    }
    return 0;
}

/* Open the a.out object, measure its true text and data lengths and read its order list.
 * Returns 0, or -1 with the reason in the error text. Nothing is allocated on failure. */
static int emit_open_object(struct emit *e, const uint8_t *buf, size_t len, aout_file *f,
                            struct aout_order_list *ol)
{
    const char *why = "";

    if (aout_open(buf, len, f, &why) != 0)
    {
        return emit_fail(e, "%s: %s", e->fname, why);
    }
    if (f->header.bss != 0)
    {
        return emit_fail(e, "%s: the object has %" PRIu32 " bytes of bss (BUGS.md, ndlink N16)",
                         e->fname, f->header.bss);
    }
    if (aout_true_length(e->fname, e->err, e->errsz, f, AOUT_TEXT_END_SYMBOL, AOUT_N_TEXT, f->text,
                         f->header.text, &e->text_len) != 0 ||
        aout_true_length(e->fname, e->err, e->errsz, f, AOUT_DATA_END_SYMBOL, AOUT_N_DATA, f->data,
                         f->header.data, &e->data_len) != 0)
    {
        return -1;
    }
    ol->f = f;
    ol->name = e->fname;
    if (aout_order_build(ol) != 0)
    {
        snprintf(e->err, e->errsz, "%s", ol->err);
        return -1;
    }
    return 0;
}

/* The distance of a forward jump: the real compiler writes 0001 and patches it with
 * ADI (two bytes) when the label is defined, target - field. The distance in the
 * object is the target - field + 1 (measured: JMP03, a 126-byte jump has 7Fh); it is
 * measured from the mode byte, which lies in front of the field. Returns 0, or -1 with the
 * reason in the error text. */
static int emit_forward_jumps(struct emit *e, const aout_file *f, const struct aout_order_list *ol)
{
    size_t m;

    for (m = 0; m < ol->njumps; m++)
    {
        uint32_t at = ol->jumps[m];
        int32_t dist = (int16_t)(((uint32_t)f->text[at] << 8) | f->text[at + 1]);
        struct emit_pending *p;
        if (dist <= 0)
        {
            continue; /* backward: written as it is */
        }
        p = pending_next(e);
        if (p == NULL)
        {
            return -1;
        }
        if ((uint32_t)dist - 1u + at > e->text_len || dist < 3)
        {
            return emit_fail(e, "%s: the jump at %" PRIX32 "H goes outside the text", e->fname, at);
        }
        e->text[at] = 0;
        e->text[at + 1] = 1;
        p->field = at;
        p->len = 2;
        p->target = at + (uint32_t)dist - 1u;
        p->target_in_data = 0;
        p->adi_nl = 2;
        p->adi = dist - 1;
        e->npend++;
    }
    return 0;
}

/* Write the BEG group of a module: priority 0 and the language (nrf.h, enum nrf_beg_numeric). */
static int put_beg(struct emit *e)
{
    uint8_t beg[2];

    beg[0] = 0;
    beg[1] = (uint8_t)e->language;
    return put_group(e, NRF_BEG, 2, (int32_t)((beg[0] << 8) | beg[1]), NULL, 0);
}

/* The ends of the routines nested in the one whose text piece ends at t_hi: a switch to the data
 * and back with nothing written in the data (GEN07, BE15), and the late values of the routine.
 * *sub is where the text still to be written starts; it moves up past each nested end. */
static int emit_nested_ends(struct emit *e, uint32_t t_hi, uint32_t *sub)
{
    const struct aout_order_list *ol = e->ol;
    size_t k;

    for (k = 0; k < ol->nends; k++)
    {
        if (ol->ends[k] > *sub && ol->ends[k] < t_hi)
        {
            if (emit_piece(e, 0, *sub, ol->ends[k], 0) != 0 || set_mode(e, 1) != 0 ||
                flush_lates(e, *sub, ol->ends[k]) != 0)
            {
                return -1;
            }
            *sub = ol->ends[k];
        }
    }
    return 0;
}

/* A further module starts in this piece (its code is still empty here): the data up
 * to the start of the module belongs to the module before, which ends; the real
 * compiler writes each module as its own BEG .. END and counts its addresses from
 * its own start. Returns 0, or -1 with the reason in the error text. */
static int emit_module_break(struct emit *e, uint32_t t_hi, uint32_t d_hi)
{
    const struct aout_order_list *ol = e->ol;
    size_t k;

    for (k = 1; k < ol->nmods; k++)
    {
        if (ol->mod_t[k] == t_hi && t_hi == e->prev_t && ol->mod_d[k] >= e->prev_d &&
            ol->mod_d[k] <= d_hi)
        {
            if (emit_piece(e, 1, e->prev_d, ol->mod_d[k], 0) != 0)
            {
                return -1;
            }
            if (e->npend != 0)
            {
                return emit_fail(e, "%s: %zu forward references name an address the module never "
                                    "reaches",
                                 e->fname, e->npend);
            }
            if (put_group(e, NRF_END, 0, 0, NULL, 0) != 0 || put_beg(e) != 0)
            {
                return -1;
            }
            e->mode = -1;
            e->base[0] = ol->mod_t[k];
            e->base[1] = ol->mod_d[k];
            e->prev_d = ol->mod_d[k];
            break;
        }
    }
    return 0;
}

/* One step of the pieces loop: the text up to mark m and the data up to mark m (the rest of both
 * for the last step), with the routine's late values and module breaks. Returns 0, or -1 with the
 * reason in the error text. */
static int emit_mark_step(struct emit *e, size_t m)
{
    const struct aout_order_list *ol = e->ol;
    int last = m == ol->nmarks;
    uint32_t t_hi = last ? e->text_len : ol->marks[2 * m];
    uint32_t d_hi = last ? e->data_len : ol->marks[2 * m + 1];
    uint32_t sub = e->prev_t;
    uint32_t rd;

    if (emit_nested_ends(e, t_hi, &sub) != 0)
    {
        return -1;
    }
    /* routine m is the one whose piece this is (piece 0 is the data in front of the
     * first routine) */
    rd = m < ol->nrds ? ol->rds[m] : AOUT_NO_MARK;
    if (rd != AOUT_NO_MARK && (rd < e->prev_d || rd > d_hi))
    {
        return emit_fail(e, "%s: the routine mark %zu lies outside its piece of data", e->fname,
                         m);
    }
    if (emit_piece(e, 0, sub, t_hi, last) != 0 || emit_module_break(e, t_hi, d_hi) != 0)
    {
        return -1;
    }
    if (rd == AOUT_NO_MARK)
    {
        /* nothing is declared behind the routine: its late values are patched behind
         * its literals, which are the whole data piece */
        if (emit_piece(e, 1, e->prev_d, d_hi, last) != 0 || flush_lates(e, sub, t_hi) != 0)
        {
            return -1;
        }
    }
    else if (emit_piece(e, 1, e->prev_d, rd, 0) != 0 || set_mode(e, 1) != 0 ||
             flush_lates(e, sub, t_hi) != 0 || emit_piece(e, 1, rd, d_hi, last) != 0)
    {
        return -1;
    }
    e->prev_t = t_hi;
    e->prev_d = d_hi;
    return 0;
}

/* Write the whole module into e: BEG, the pieces, END. Returns 0, or -1 with the reason in the
 * error text. */
static int emit_module(struct emit *e)
{
    size_t m;

    if (put_beg(e) != 0)
    {
        return -1;
    }
    /* The pieces: text up to mark 0, data up to mark 0, text up to mark 1, ... then the
     * rest of the text and the rest of the data (aorder.c, AOUT_SYNC_PREFIX). */
    for (m = 0; m <= e->ol->nmarks; m++)
    {
        if (emit_mark_step(e, m) != 0)
        {
            return -1;
        }
    }
    if (e->npend != 0)
    {
        return emit_fail(e, "%s: %zu forward references name an address the module never reaches",
                         e->fname, e->npend);
    }
    return put_group(e, NRF_END, 0, 0, NULL, 0);
}

int ndl_emit_nrf(const uint8_t *buf, size_t len, const char *fname, unsigned language,
                 uint8_t **out, size_t *outlen, char *err, size_t errsz)
{
    struct emit e;
    aout_file f;
    struct aout_order_list ol;
    size_t m;
    int rc = -1;

    memset(&e, 0, sizeof e);
    memset(&ol, 0, sizeof ol);
    e.f = &f;
    e.fname = fname;
    e.err = err;
    e.errsz = errsz;
    e.mode = -1;
    e.language = language;
    *out = NULL;
    *outlen = 0;
    if (language > NRF_LANG_BASIC)
    {
        return emit_fail(&e, "%s: unknown language code %u", fname, language);
    }
    if (emit_open_object(&e, buf, len, &f, &ol) != 0)
    {
        return -1;
    }
    e.scratch = (const struct aout_order **)malloc((ol.norders + 1) * sizeof *e.scratch);
    e.text = (uint8_t *)malloc((size_t)f.header.text + 1u);
    e.ol = &ol;
    if (e.scratch == NULL || e.text == NULL)
    {
        emit_fail(&e, "out of memory");
        goto done;
    }
    /* The late fields are written as zeros; flush_lates patches them. */
    memcpy(e.text, f.text, f.header.text);
    for (m = 0; m < ol.nlates; m++)
    {
        memset(e.text + ol.lates[m], 0, 4);
    }
    if (emit_forward_jumps(&e, &f, &ol) != 0 || emit_module(&e) != 0)
    {
        goto done;
    }
    rc = 0;
done:
    free(e.scratch);
    free(e.text);
    free(e.pend);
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
