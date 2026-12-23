/*
 * nrfout.c - writing NRF groups. See nrfout.h for the calls and nrf.h for the format.
 */
#include "nrfout.h"

#include <stdlib.h>
#include <string.h>

size_t nrf_encode_group(uint8_t *dst, unsigned control, unsigned nl, int64_t value,
                        const uint8_t *sym, unsigned sl, int symbolic)
{
    size_t p = 0;
    unsigned i;

    if (nl > NRF_NL_MAX || sl > 255u || (sl > 0u && sym == NULL))
    {
        return 0;
    }
    /* Control byte: 5 bits control number, 3 bits NL (nrf.h, enum nrf_control_byte). */
    dst[p++] = NRF_CONTROL_BYTE(control, nl);
    /* Numeric field: NL bytes, most significant first, two's complement (LM 8115). */
    for (i = 0; i < nl; i++)
    {
        dst[p++] = (uint8_t)((uint64_t)value >> (8u * (nl - 1u - i)));
    }
    /* Symbolic field: a length byte and that many name bytes (LM 8117). */
    if (symbolic)
    {
        dst[p++] = (uint8_t)sl;
        if (sl > 0u)
        {
            memcpy(dst + p, sym, sl);
            p += sl;
        }
    }
    return p;
}

void nrf_out_init(nrf_out *o)
{
    o->buf = NULL;
    o->len = 0;
    o->cap = 0;
    o->mode = NRF_MODE_NONE;
}

void nrf_out_free(nrf_out *o)
{
    free(o->buf);
    nrf_out_init(o);
}

uint8_t *nrf_out_take(nrf_out *o, size_t *len)
{
    uint8_t *b = o->buf;
    *len = o->len;
    nrf_out_init(o);
    return b;
}

int nrf_out_bytes(nrf_out *o, const uint8_t *p, size_t n)
{
    if (n > ((size_t)-1) - o->len)
    {
        return NRF_OUT_NO_MEMORY;
    }
    if (o->len + n > o->cap)
    {
        size_t cap = o->cap != 0u ? o->cap : 4096u;
        uint8_t *nb;
        while (cap < o->len + n)
        {
            cap *= 2u;
        }
        nb = (uint8_t *)realloc(o->buf, cap);
        if (nb == NULL)
        {
            return NRF_OUT_NO_MEMORY;
        }
        o->buf = nb;
        o->cap = cap;
    }
    if (n > 0u)
    {
        memcpy(o->buf + o->len, p, n);
    }
    o->len += n;
    return NRF_OUT_OK;
}

/* Does `value` fit in nl bytes, read either as a signed or as an unsigned number? */
static int value_fits(unsigned nl, int64_t value)
{
    int64_t lo;
    uint64_t umax;
    if (nl == 0u)
    {
        return value == 0;
    }
    if (nl >= 8u)
    {
        return 1;
    }
    lo = -((int64_t)1 << (8u * nl - 1u));
    umax = ((uint64_t)1 << (8u * nl)) - 1u;
    return value >= lo && (value < 0 || (uint64_t)value <= umax);
}

int nrf_out_group(nrf_out *o, unsigned control, unsigned nl, int64_t value, const uint8_t *sym,
                  unsigned sl)
{
    uint8_t head[NRF_GROUP_HEAD_MAX];
    int symbolic = nrf_has_symbol(control);
    size_t n;
    int rc;

    if (control > NRF_CTRL_NUMBER_MASK || !value_fits(nl, value) || (!symbolic && sl != 0u))
    {
        return NRF_OUT_BAD_GROUP;
    }
    n = nrf_encode_group(head, control, nl, value, sym, sl, symbolic);
    if (n == 0u)
    {
        return NRF_OUT_BAD_GROUP;
    }
    rc = nrf_out_bytes(o, head, n);
    if (rc != NRF_OUT_OK)
    {
        return rc;
    }
    if (control == NRF_PMO)
    {
        o->mode = NRF_MODE_PROGRAM;
    }
    else if (control == NRF_DMO)
    {
        o->mode = NRF_MODE_DATA;
    }
    else if (control == NRF_BEG)
    {
        o->mode = NRF_MODE_NONE;
    }
    return NRF_OUT_OK;
}

int nrf_out_mode(nrf_out *o, int mode)
{
    if (mode != NRF_MODE_PROGRAM && mode != NRF_MODE_DATA)
    {
        return NRF_OUT_BAD_GROUP;
    }
    if (o->mode == mode)
    {
        return NRF_OUT_OK;
    }
    return nrf_out_group(o, mode == NRF_MODE_DATA ? NRF_DMO : NRF_PMO, 0, 0, NULL, 0);
}

int nrf_out_load(nrf_out *o, const uint8_t *p, size_t n)
{
    uint8_t head[2];
    int rc;

    if (n == 0u || n > NRF_OUT_LOAD_MAX)
    {
        return NRF_OUT_BAD_GROUP;
    }
    if (n <= NRF_OUT_LDI_MAX)
    {
        /* LDI: the bytes ARE the numeric field. */
        head[0] = NRF_CONTROL_BYTE(NRF_LDI, n);
        rc = nrf_out_bytes(o, head, 1);
    }
    else
    {
        /* LDN with a one-byte count (nrfout.h, nrf_out_load). */
        head[0] = NRF_CONTROL_BYTE(NRF_LDN, 1);
        head[1] = (uint8_t)n;
        rc = nrf_out_bytes(o, head, 2);
    }
    if (rc != NRF_OUT_OK)
    {
        return rc;
    }
    return nrf_out_bytes(o, p, n);
}

int nrf_out_storage(nrf_out *o, uint32_t n)
{
    static const uint8_t zero = 0;
    int rc;
    if (n == 0u)
    {
        return NRF_OUT_BAD_GROUP;
    }
    rc = nrf_out_group(o, NRF_REP, n <= NRF_OUT_REP_NL1_MAX ? 1u : 4u, (int64_t)n, NULL, 0);
    if (rc != NRF_OUT_OK)
    {
        return rc;
    }
    return nrf_out_load(o, &zero, 1);
}

int nrf_out_beg(nrf_out *o, unsigned language)
{
    if (language > NRF_LANG_BASIC)
    {
        return NRF_OUT_BAD_GROUP;
    }
    /* Numeric byte 0 the priority (0), byte 1 the language (enum nrf_beg_numeric). */
    return nrf_out_group(o, NRF_BEG, 2, (int64_t)language, NULL, 0);
}

int nrf_out_end(nrf_out *o)
{
    return nrf_out_group(o, NRF_END, NRF_END_NL_NO_TEST, 0, NULL, 0);
}

int nrf_out_beg_library(nrf_out *o, unsigned language, const uint8_t *const *names,
                        const unsigned *lens, size_t n)
{
    size_t i;
    int rc;

    /* Every name is checked before anything is written, so a refused call writes nothing. */
    for (i = 0; i < n; i++)
    {
        if (lens[i] == 0u || lens[i] > 255u || names[i] == NULL)
        {
            return NRF_OUT_BAD_GROUP;
        }
    }
    rc = nrf_out_beg(o, language);
    if (rc == NRF_OUT_OK)
    {
        rc = nrf_out_mode(o, NRF_MODE_DATA);
    }
    /* One LIB per name, NL 0, in the order given (nrfout.h, measured on G 2026-12-23). */
    for (i = 0; i < n && rc == NRF_OUT_OK; i++)
    {
        rc = nrf_out_group(o, NRF_LIB, 0, 0, names[i], lens[i]);
    }
    return rc;
}

const char *nrf_out_result_text(int rc)
{
    switch (rc)
    {
    case NRF_OUT_OK:
        return "no error";
    case NRF_OUT_NO_MEMORY:
        return "out of memory";
    case NRF_OUT_BAD_GROUP:
        return "a group that cannot be written (numeric length, name length or value)";
    default:
        return "unknown result";
    }
}
