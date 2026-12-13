/*
 * nrf_utils.c - ND-500 NRF file utility library implementation
 *
 * See nrf_utils.h for the three-layer design (iterator / module scanner /
 * linear reconstructor) and exactly which control numbers the
 * reconstructor approximates or skips in this first pass.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nrf_utils.h"

/* ========================================================================
 * Layer 1: group iterator
 * ======================================================================== */

void nrf_iter_init(nrf_iter_t *it, const uint8_t *buf, size_t len) {
    it->buf = buf;
    it->len = len;
    it->pos = 0;
}

int nrf_read_group(nrf_iter_t *it, nrf_group_t *group) {
    size_t start, p;
    uint8_t ctl, cn, nl;
    const nrf_control_info_t *info;
    uint64_t v;
    int i;

    if (it->pos >= it->len) {
        return 0;  /* clean end of buffer */
    }

    start = it->pos;
    ctl = it->buf[start];
    cn = nrf_ctl_number(ctl);
    nl = nrf_ctl_nl(ctl);
    p = start + 1;

    /* Numeric field must fit */
    if (p + nl > it->len) {
        return -1;  /* malformed - it->pos left at start for diagnostics */
    }

    memset(group, 0, sizeof(*group));
    group->control_number = cn;
    group->numeric_length = nl;
    memcpy(group->numeric_raw, it->buf + p, nl);
    p += nl;

    /* Sign-extend the numeric field (2's complement) to 64 bits. NL is at
     * most 7 (3-bit field), so the shift below never exceeds bit 55. */
    v = 0;
    for (i = 0; i < nl; i++) {
        v = (v << 8) | group->numeric_raw[i];
    }
    if (nl > 0) {
        uint64_t signbit = (uint64_t)1 << (nl * 8 - 1);
        if (v & signbit) {
            v |= ~((signbit << 1) - 1);
        }
    }
    group->numeric_value = (int64_t)v;

    /* Symbolic field, only for control numbers marked symbolic=true */
    info = nrf_control_lookup(cn);
    group->has_symbol = (info != NULL) && info->symbolic;
    if (group->has_symbol) {
        uint8_t sl;

        if (p >= it->len) {
            return -1;  /* SL byte itself missing */
        }
        sl = it->buf[p];
        p += 1;
        if (p + sl > it->len) {
            return -1;  /* symbol bytes run past end of buffer */
        }
        group->symbol_length = sl;
        for (i = 0; i < sl; i++) {
            /* Clear the parity bit per spec; non-printing bytes are valid. */
            group->symbol[i] = (char)(it->buf[p + i] & 0x7F);
        }
        group->symbol[sl] = '\0';
        group->symbol_hidden = (sl > 0 && group->symbol[0] == '#');
        p += sl;
    }

    /* LDN (control 27): the numeric field is N itself (raw byte count,
     * UNSIGNED, not the immediate data) - N more literal bytes follow the
     * header and are not a second numeric or symbolic field. Every other
     * control number's numeric field IS its payload; LDN is the one
     * exception where more bytes follow the header. Missing this desyncs
     * everything after the first LDN in the stream.
     *
     * Verified against a real file, NC-LIB-A06.NRF (2026-08-11): the
     * bytes immediately after an LDN NL=1 num=52 header do not decode as
     * a sane group (garbage symbol names, eventual "malformed group"
     * error near EOF), but skipping exactly 52 more bytes lands on a DEF
     * group with symbol "#.646" - the exact symbol already seen live
     * earlier in the same module. With this fix the full 101442-byte
     * file parses cleanly to EOF with zero malformed groups (previously
     * failed at group #6098, offset 0x18c1e). Recompute the count from
     * the raw bytes (unsigned) since group->numeric_value above was
     * already sign-extended, which is wrong for a byte count. */
    if (cn == NRF_LDN) {
        uint64_t skip = 0;
        int j;
        for (j = 0; j < nl; j++) {
            skip = (skip << 8) | group->numeric_raw[j];
        }
        if (p + skip > it->len) {
            return -1;
        }
        p += skip;
    }

    group->offset = start;
    group->length = p - start;
    it->pos = p;
    return 1;
}

/* ========================================================================
 * Layer 2: symbol/structure walker
 * ======================================================================== */

static nrf_module_t *nrf_modlist_push(nrf_module_list_t *list) {
    nrf_module_t *m;

    if (list->count == list->capacity) {
        int newcap = list->capacity ? list->capacity * 2 : 8;
        nrf_module_t *p = realloc(list->modules, (size_t)newcap * sizeof(*p));
        if (!p) return NULL;
        list->modules = p;
        list->capacity = newcap;
    }
    m = &list->modules[list->count++];
    memset(m, 0, sizeof(*m));
    return m;
}

static int nrf_module_add_symbol(nrf_module_t *m, uint8_t control_number,
                                  const char *name, int hidden, size_t offset) {
    nrf_symbol_ref_t *s;

    if (m->symbol_count == m->symbol_capacity) {
        int newcap = m->symbol_capacity ? m->symbol_capacity * 2 : 8;
        nrf_symbol_ref_t *p = realloc(m->symbols, (size_t)newcap * sizeof(*p));
        if (!p) return 0;
        m->symbols = p;
        m->symbol_capacity = newcap;
    }
    s = &m->symbols[m->symbol_count++];
    memset(s, 0, sizeof(*s));
    s->control_number = control_number;
    strncpy(s->name, name, NRF_MAX_SYMBOL_LEN);
    s->name[NRF_MAX_SYMBOL_LEN] = '\0';
    s->hidden = hidden;
    s->offset = offset;
    return 1;
}

nrf_module_list_t *nrf_scan_modules(const uint8_t *buf, size_t len) {
    nrf_module_list_t *list;
    nrf_iter_t it;
    nrf_group_t g;
    nrf_module_t *cur;
    int rc;

    list = calloc(1, sizeof(*list));
    if (!list) return NULL;

    nrf_iter_init(&it, buf, len);
    cur = NULL;

    while ((rc = nrf_read_group(&it, &g)) == 1) {
        switch (g.control_number) {
        case NRF_BEG:
            cur = nrf_modlist_push(list);
            if (!cur) {
                nrf_free_module_list(list);
                return NULL;
            }
            /* Language code is BEG numeric byte 2 (0-based index 1) per
             * nrf-format.json "BEG" numericFieldBytes. */
            cur->language = (g.numeric_length >= 2) ? g.numeric_raw[1] : 0;
            cur->beg_offset = g.offset;
            cur->end_offset = (size_t)-1;
            break;

        case NRF_END:
            if (cur) {
                cur->end_offset = g.offset;
            }
            cur = NULL;
            break;

        case NRF_LIB:
        case NRF_DEF:
        case NRF_REF:
        case NRF_LRF:
        case NRF_DDF:
        case NRF_DRF:
        case NRF_MSG:
            if (cur && g.has_symbol) {
                if (!nrf_module_add_symbol(cur, g.control_number, g.symbol,
                                            g.symbol_hidden, g.offset)) {
                    nrf_free_module_list(list);
                    return NULL;
                }
            }
            break;

        case NRF_EOF:
            return list;

        default:
            break;  /* not a module/symbol-relevant control number */
        }
    }
    /* rc == 0 (clean end) or rc == -1 (malformed tail): either way, return
     * whatever modules were successfully parsed before that point. */
    return list;
}

void nrf_free_module_list(nrf_module_list_t *list) {
    int i;

    if (!list) return;
    for (i = 0; i < list->count; i++) {
        free(list->modules[i].symbols);
    }
    free(list->modules);
    free(list);
}

/* ========================================================================
 * Layer 3: linear buffer reconstruction
 * ======================================================================== */

/* Small growable byte buffer used for the PSEG/DSEG reconstruction target.
 * Not exposed in the header - callers only see the finished pseg/dseg
 * pointers in nrf_reconstructed_t. */
typedef struct {
    uint8_t *data;
    size_t   size;      /* high-water mark - what the caller sees */
    size_t   capacity;  /* allocated capacity, always >= size */
} nrf_growbuf_t;

static int nrf_growbuf_ensure(nrf_growbuf_t *b, size_t need) {
    size_t newcap;
    uint8_t *p;

    if (need <= b->capacity) return 1;
    newcap = b->capacity ? b->capacity * 2 : 256;
    while (newcap < need) {
        newcap *= 2;
    }
    p = realloc(b->data, newcap);
    if (!p) return 0;
    memset(p + b->capacity, 0, newcap - b->capacity);
    b->data = p;
    b->capacity = newcap;
    return 1;
}

/* Reserve [pos, pos+n) and bump the high-water mark, without writing
 * content (used for REF/DRF/LRF, which reserve space for a value the
 * loader would patch in later - this pass does not resolve symbols). */
static int nrf_growbuf_touch(nrf_growbuf_t *b, size_t pos, size_t n) {
    if (!nrf_growbuf_ensure(b, pos + n)) return 0;
    if (pos + n > b->size) b->size = pos + n;
    return 1;
}

/* Write real bytes at [pos, pos+n) (used for LDI/LDN). */
static int nrf_growbuf_write(nrf_growbuf_t *b, size_t pos, const uint8_t *src, size_t n) {
    if (n == 0) return 1;
    if (!nrf_growbuf_ensure(b, pos + n)) return 0;
    memcpy(b->data + pos, src, n);
    if (pos + n > b->size) b->size = pos + n;
    return 1;
}

/* Which byte pointer is active - mirrors the PP/DP/XP/BP model from the
 * .md "Loading model" section. */
typedef enum { NRF_BP_PMO, NRF_BP_DMO, NRF_BP_FMO } nrf_bp_mode_t;

nrf_reconstructed_t *nrf_reconstruct(const uint8_t *buf, size_t len) {
    nrf_reconstructed_t *r;
    nrf_growbuf_t pseg, dseg;
    size_t pp, dp, xp;
    nrf_bp_mode_t mode;
    int adl;              /* address length, set by BEG numeric byte 3 (index 2), default 1 */
    long rep_count;        /* pending repeat count set by a preceding REP group */
    nrf_iter_t it;
    nrf_group_t g;
    int rc;

    r = calloc(1, sizeof(*r));
    if (!r) return NULL;
    memset(&pseg, 0, sizeof(pseg));
    memset(&dseg, 0, sizeof(dseg));
    pp = dp = xp = 0;
    mode = NRF_BP_PMO;
    adl = 1;
    rep_count = 0;

    nrf_iter_init(&it, buf, len);

    while ((rc = nrf_read_group(&it, &g)) == 1) {
        long apply_times = 1;
        long rep_i;

        if (rep_count > 0) {
            apply_times = rep_count;
            rep_count = 0;
        }

        for (rep_i = 0; rep_i < apply_times; rep_i++) {
            size_t *bpp = (mode == NRF_BP_PMO) ? &pp : (mode == NRF_BP_DMO) ? &dp : &xp;

            switch (g.control_number) {
            case NRF_BEG:
                /* Fresh module: reset the byte pointers and mode. Address
                 * length (ADL) is BEG numeric byte 3 (0-based index 2). */
                pp = dp = xp = 0;
                mode = NRF_BP_PMO;
                adl = (g.numeric_length >= 3 && g.numeric_raw[2] != 0) ? g.numeric_raw[2] : 1;
                break;

            case NRF_END:
            case NRF_EOF:
            case NRF_MSA:
            case NRF_MSG:
            case NRF_DBG:
            case NRF_NUL:
            case NRF_IHB:
            case NRF_RMV:
            case NRF_LIB:
            case NRF_DEF:
            case NRF_DDF:
                /* No PSEG/DSEG byte effect - these only touch the symbol
                 * table, the loader's bookkeeping, or (for MSA/MSG/DBG)
                 * are pure side information. */
                break;

            case NRF_REF:
            case NRF_LRF:
            case NRF_DRF: {
                /* Reserve NL bytes (or ADL if NL==0) at BP for the symbol's
                 * value; this pass does not resolve symbols, so the bytes
                 * are left zero rather than patched. */
                size_t n = g.numeric_length ? g.numeric_length : (size_t)adl;
                if (mode == NRF_BP_FMO) {
                    /* FMO's target segment (PSEG vs DSEG) is not tracked in
                     * this simplified model - flag rather than guess. */
                    r->unhandled_count++;
                } else {
                    nrf_growbuf_t *target = (mode == NRF_BP_DMO) ? &dseg : &pseg;
                    if (!nrf_growbuf_touch(target, *bpp, n)) goto alloc_fail;
                }
                *bpp += n;
                break;
            }

            case NRF_SLA:
                *bpp = (size_t)g.numeric_value;
                if (g.has_symbol && g.symbol_length) {
                    r->unhandled_count++;  /* symbol-relative offset not resolved */
                }
                break;

            case NRF_AJS:
                *bpp = (size_t)((int64_t)*bpp + g.numeric_value);
                break;

            case NRF_PMO:
                pp = (size_t)((int64_t)pp + g.numeric_value);
                mode = NRF_BP_PMO;
                break;

            case NRF_DMO:
                dp = (size_t)((int64_t)dp + g.numeric_value);
                mode = NRF_BP_DMO;
                break;

            case NRF_FMO: {
                size_t base = *bpp;  /* BP before the mode switch */
                xp = (size_t)((int64_t)base + g.numeric_value);
                if (g.has_symbol && g.symbol_length) {
                    r->unhandled_count++;  /* symbol-relative offset not resolved */
                }
                mode = NRF_BP_FMO;
                break;
            }

            case NRF_REP:
                /* Applies to the NEXT group read from the stream (see the
                 * apply_times logic above the switch). A REP wrapping a
                 * whole compound group (MIS CGR0..CGR1) is only partially
                 * handled - see the NRF_MIS case below. */
                rep_count = (long)g.numeric_value;
                break;

            case NRF_LDI:
            case NRF_LDN: {
                nrf_growbuf_t *target = (mode == NRF_BP_PMO) ? &pseg :
                                          (mode == NRF_BP_DMO) ? &dseg : NULL;
                if (target) {
                    if (!nrf_growbuf_write(target, *bpp, g.numeric_raw, g.numeric_length)) {
                        goto alloc_fail;
                    }
                } else {
                    r->unhandled_count++;  /* FMO target ambiguous in this model */
                }
                *bpp += g.numeric_length;
                break;
            }

            case NRF_ADI: {
                /* Spec: add numeric value into the existing NL bytes at BP.
                 * This pass has no "existing bytes" to add into on a first
                 * walk, so it approximates by writing the numeric value
                 * directly and flags the group as approximate. */
                nrf_growbuf_t *target = (mode == NRF_BP_PMO) ? &pseg :
                                          (mode == NRF_BP_DMO) ? &dseg : NULL;
                if (target && g.numeric_length > 0) {
                    if (!nrf_growbuf_write(target, *bpp, g.numeric_raw, g.numeric_length)) {
                        goto alloc_fail;
                    }
                }
                r->unhandled_count++;
                *bpp += g.numeric_length;
                break;
            }

            case NRF_APA:
            case NRF_ADA:
                /* Spec: PP/DP (+numeric) stored into the next ADL bytes at
                 * BP, big-endian, presumably truncated/sign-extended to
                 * ADL width. Not implemented - flagged rather than guessed
                 * at the exact packing. */
                r->unhandled_count++;
                *bpp += (size_t)adl;
                break;

            case NRF_LBB:
                /* Fast-load vector entry - belongs to a later loader pass,
                 * not to PSEG/DSEG content. Explicitly not simulated. */
                r->unhandled_count++;
                break;

            case NRF_MIS: {
                int sub = (int)g.numeric_value;
                if (sub == NRF_MIS_CGR0 || sub == NRF_MIS_CGR1) {
                    /* Compound-group markers. Inner groups between CGR0 and
                     * CGR1 are still walked/applied once by the normal loop
                     * as the iterator reaches them - what's NOT handled is
                     * a REP that targets the whole compound group (would
                     * need to replay every inner group N times). */
                    if (apply_times > 1) {
                        r->unhandled_count++;
                    }
                } else {
                    /* ADD/SUB/MUL/DIV symbol arithmetic - requires symbol
                     * resolution, out of scope for this first pass. */
                    r->unhandled_count++;
                }
                break;
            }

            default:
                /* IL1-IL4 (reserved/illegal) or anything unrecognized. */
                r->unhandled_count++;
                break;
            }
        }

        if (g.control_number == NRF_EOF) {
            break;
        }
    }

    if (rc < 0) {
        r->truncated = 1;
    }

    r->pseg = pseg.data;
    r->pseg_size = pseg.size;
    r->dseg = dseg.data;
    r->dseg_size = dseg.size;
    return r;

alloc_fail:
    free(pseg.data);
    free(dseg.data);
    free(r);
    return NULL;
}

void nrf_free_reconstructed(nrf_reconstructed_t *r) {
    if (!r) return;
    free(r->pseg);
    free(r->dseg);
    free(r);
}
