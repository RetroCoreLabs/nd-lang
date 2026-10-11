/*
 * nrf.c - cutting an NRF file into groups. See nrf.h for the format and its sources.
 */
#include "nrf.h"

int nrf_has_symbol(unsigned control)
{
    /*
     * The groups the manual marks (S): LIB, DEF, REF, LRF (LM 8241-8291), DDF, DRF, RMV,
     * SLA (LM 8301-8323), FMO (LM 8354), LBB and MSG (LM 8397-8398).
     *
     * AJS has NO symbolic field: LM 8331-8332 shows none, and the real PLANC-LIB-F00 has
     * an AJS with NL 1 at file offset 38DCH whose next group starts two bytes later.
     * (NRF.md 101 mentions a symbol for AJS; the manual and the real file do not have it.)
     */
    switch (control) {
    case NRF_LIB: case NRF_DEF: case NRF_REF: case NRF_LRF:
    case NRF_DDF: case NRF_DRF: case NRF_RMV: case NRF_SLA:
    case NRF_FMO: case NRF_LBB: case NRF_MSG:
        return 1;
    default:
        return 0;
    }
}

int nrf_read_group(const uint8_t *buf, size_t len, size_t pos, nrf_group *g)
{
    size_t   p = pos;
    unsigned i;

    g->offset  = pos;
    g->length  = 0;
    g->control = 0;
    g->nl      = 0;
    g->num     = NULL;
    g->value   = 0;
    g->uvalue  = 0;
    g->has_sym = 0;
    g->sl      = 0;
    g->sym     = NULL;
    g->nraw    = 0;
    g->raw     = NULL;

    if (pos >= len)
        return -1;

    /* Control byte: 5 bits control number, then 3 bits NL (LM 8113). */
    g->control = (unsigned)(buf[p] >> 3);
    g->nl      = (unsigned)(buf[p] & 7u);
    p++;

    /* Numeric field: NL bytes, signed, most significant byte first (LM 8115). */
    if (len - p < g->nl)
        return -1;
    g->num = buf + p;
    for (i = 0; i < g->nl; i++)
        g->uvalue = (g->uvalue << 8) | buf[p + i];
    if (g->nl > 0 && (buf[p] & 0x80u) != 0) {
        /* Negative: fill the bits above the field with ones. NL is at most 7, so the
         * shift is at most 56 and never the full width of the type. */
        g->value = (int64_t)(g->uvalue | (~(uint64_t)0 << (8u * g->nl)));
    } else {
        g->value = (int64_t)g->uvalue;
    }
    p += g->nl;

    /* Symbolic field: a length byte and that many name bytes (LM 8117). */
    g->has_sym = nrf_has_symbol(g->control);
    if (g->has_sym) {
        if (p >= len)
            return -1;
        g->sl = buf[p];
        p++;
        if (len - p < g->sl)
            return -1;
        g->sym = buf + p;
        p += g->sl;
    }

    /* LDN: "Load the N bytes following the numeric field" (LM 8419). N is a count, so it
     * is read as an unsigned number. */
    if (g->control == NRF_LDN) {
        if (g->uvalue > len - p)
            return -1;
        g->nraw = (size_t)g->uvalue;
        g->raw  = buf + p;
        p += g->nraw;
    }

    g->length = p - pos;
    return 0;
}

const char *nrf_control_name(unsigned control)
{
    /* In the order of the summary table, LM 8438-8488. */
    static const char *const names[32] = {
        "NUL", "BEG", "END", "MSA", "LIB", "DEF", "REF", "LRF",
        "DDF", "DRF", "RMV", "SLA", "AJS", "PMO", "DMO", "FMO",
        "REP", "LDI", "ADI", "APA", "ADA", "IHB", "EOF", "DBG",
        "LBB", "MSG", "MIS", "LDN", "IL1", "IL2", "IL3", "IL4"
    };
    return names[control & 31u];
}

const char *nrf_language_name(unsigned language)
{
    /* LM 8160-8171. */
    static const char *const names[10] = {
        "ASSEMBLY", "FORTRAN", "PLANC", "COBOL", "PASCAL",
        "SIMULA", "ADA", "CORAL", "C", "BASIC"
    };
    return language < 10 ? names[language] : "?";
}
