/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* MAC-C - the BRF object (-B): the relocatable output of the real MAC.
 *
 * Real MAC, run as  )9ASSM NAME:MAC,,"NAME:BRF"  writes the assembled text as a BRF file (src/ndtools/brf, ND-60.066.04). This file keeps
 * what the assembler stores and fixes as events while it works (emit() and the fixup code call in here) and writes them at the end.
 * The rules below are read from 622 pairs of MAC text and the BRF the real MAC made of it (tests/npl/probes/NAME.mac and
 * NAME.brf); docs/npl/brf-output.md has the measured rules and what is not known.
 */
#include "mac_internal.h"
#include <stdlib.h>
#include <string.h>

enum
{
    BRF_C_FEED = 000,
    BRF_C_LF = 001,
    BRF_C_LR = 002,
    BRF_C_AFR = 006,
    BRF_C_SFL = 010,
    BRF_C_SRL = 012,
    BRF_C_BEG = 017,
    BRF_C_END = 021,
    BRF_C_INHB = 022,
    BRF_C_EOF = 023
};

#define BRF_LEADER 127 /* blank tape before the unit (measured: 127 bytes of 000 in every file) */

/* The next event of the object, zeroed; NULL (after an error is reported) when the memory has run out. */
static mac_brf_ev *ev_new(mac_state *st)
{
    if (st->nbev == st->capbev)
    {
        int newcap = st->capbev ? st->capbev * 2 : 256;
        mac_brf_ev *grown = (mac_brf_ev *)realloc(st->bev, (size_t)newcap * sizeof(mac_brf_ev));
        if (grown == NULL)
        {
            mac_err(st, "out of memory for the object code", NULL);
            return NULL;
        }
        st->bev = grown;
        st->capbev = newcap;
    }
    memset(&st->bev[st->nbev], 0, sizeof(mac_brf_ev));
    return &st->bev[st->nbev++];
}

/* The class of a word whose value came from the last expression: no address term is absolute, exactly one added address term is
 * relocatable, any other count (two added, one subtracted) is a relocation MAC refuses. */
int brf_rel_class(const mac_state *st, bool has_undef)
{
    (void)has_undef;
    if (st->ev_rel == 0)
    {
        return MAC_REL_ABS;
    }
    if (st->ev_rel != 1)
    {
        return MAC_REL_BAD;
    }
    return st->ev_und == 1 ? MAC_REL_UNDEF : MAC_REL_REL;
}

void brf_word(mac_state *st, uint16_t addr, uint16_t word, int rel)
{
    mac_brf_ev *e;
    if (st->brf == NULL)
    {
        return;
    }
    if (st->bev_at == NULL)
    {
        st->bev_at = (int *)malloc(sizeof(int) * MAC_MEM_WORDS);
        if (st->bev_at == NULL)
        {
            mac_err(st, "out of memory for the object code", NULL);
            return;
        }
        for (int i = 0; i < MAC_MEM_WORDS; i++)
        {
            st->bev_at[i] = -1;
        }
    }
    if (addr != st->brf_pos)
    {
        brf_setloc(
            st,
            addr); /* a word that does not follow the last one (the cell of an unresolved literal after a jump) */
    }
    e = ev_new(st);
    if (e == NULL)
    {
        return;
    }
    st->bev_at[addr] = st->nbev - 1; /* the index of the event just made */
    e->kind = MAC_BEV_WORD;
    e->rel = (uint8_t)rel;
    e->off = st->brf_off;
    e->voff = st->next_off;
    e->addr = addr;
    e->a = word;
    st->brf_pos = (uint16_t)(addr + 1);
}

/* An LF word in the object that the location counter does not count: no address is taken and the next word follows
 * as if this one were not there, with no SRL. The real MAC writes one for each literal reference out of reach of its
 * cell, holding the counter (tests/mac/literal LP14, LP18, LP19, LP20). */
void brf_uncounted_word(mac_state *st, uint16_t word)
{
    mac_brf_ev *e;
    if (st->brf == NULL)
    {
        return;
    }
    e = ev_new(st);
    if (e == NULL)
    {
        return;
    }
    e->kind = MAC_BEV_WORD;
    e->rel = MAC_REL_ABS;
    e->off = st->brf_off;
    e->voff = 0;
    e->addr = st->loc;
    e->a = word;
}

/* The place in the object of the word at `addr`: the address plus the offset of the area the word was stored in (the area now
 * when no word is stored there yet). */
uint16_t brf_place(const mac_state *st, uint16_t addr)
{
    int at = st->bev_at != NULL ? st->bev_at[addr] : -1;
    return (uint16_t)(addr + (at >= 0 ? st->bev[at].off : st->brf_off));
}

/* The value the object gives a defined name: an address (a label, NAME=*) plus the offset of the area it was defined in, any
 * other value as it is. */
uint16_t brf_sym_value(const mac_sym *s)
{
    return (uint16_t)(s->value + (s->address ? s->brf_off : 0u));
}

/* The next word does not follow the last one (the cell of an unresolved literal after a jump): the load address is set (SRL, the
 * place in the area now) at once. */
void brf_setloc(mac_state *st, uint16_t loc)
{
    mac_brf_ev *e;
    if (st->brf == NULL)
    {
        return;
    }
    e = ev_new(st);
    if (e == NULL)
    {
        return;
    }
    e->kind = MAC_BEV_SRL;
    e->a = (uint16_t)(loc + st->brf_off);
    st->brf_pos = loc;
}

/* A location line (`N/`, `*3/`, `V/`) set the counter to `loc`, an expression of relocation class `rel` (brf_rel_class) whose
 * address term lies in an area of offset `off`. An absolute value starts an area of offset 0 and is written SFL N; an address
 * goes on in its own area and is written SRL (place). Also when no word follows, and also to the place it is at (measured: an
 * array reserved at the end of the text; real MAC, tests/mac/origin MO01..MO17). */
void brf_origin(mac_state *st, uint16_t loc, int rel, uint8_t off)
{
    mac_brf_ev *e;
    st->brf_off = rel == MAC_REL_ABS ? 0u : off;
    if (st->brf == NULL)
    {
        return;
    }
    if (rel != MAC_REL_ABS)
    {
        brf_setloc(st, loc);
        return;
    }
    e = ev_new(st);
    if (e == NULL)
    {
        return;
    }
    e->kind = MAC_BEV_SFL;
    e->a = loc;
    st->brf_pos = loc;
}

void brf_afr(mac_state *st, uint16_t w1, uint16_t w2)
{
    mac_brf_ev *e;
    if (st->brf == NULL)
    {
        return;
    }
    e = ev_new(st);
    if (e == NULL)
    {
        return;
    }
    e->kind = MAC_BEV_AFR;
    e->a = w1;
    e->b = w2;
}

/* A word that was stored with a placeholder and is fixed later (a forward reference): the group keeps the placeholder, the fix is
 * written as an AFR group. */
void brf_fix_word(mac_state *st, uint16_t addr, uint16_t word)
{
    if (st->brf == NULL || st->bev_at == NULL || st->bev_at[addr] < 0)
    {
        return;
    }
    st->bev[st->bev_at[addr]].a = word;
}

/* The word at `addr` refers P-relative to a place that is not known yet: it keeps its opcode and gets minus the place of pc (pc+1
 * where places count from 1, pc after an absolute origin) as a 16 bit number, which the AFR group of the target adds the target's
 * place to (measured: C02, C23: a reference to a name that is never defined has the placeholder and no AFR; MO03, MO12). */
void brf_placeholder(mac_state *st, uint16_t addr, uint16_t pc)
{
    if (st->brf == NULL)
    {
        return;
    }
    brf_fix_word(st, addr, (uint16_t)((st->mem[addr] & 0xFF00) + (0u - (unsigned)brf_place(st, pc))));
}

/* ---- writing --------------------------------------------------------------------------------------------------------------- */

typedef struct
{
    uint8_t *p;
    size_t n, cap;
    bool failed; /* the memory ran out: put() writes nothing more */
} bytes;

static void put(bytes *b, unsigned v)
{
    if (b->failed)
    {
        return;
    }
    if (b->n == b->cap)
    {
        size_t newcap = b->cap ? b->cap * 2 : 1024;
        uint8_t *grown = (uint8_t *)realloc(b->p, newcap);
        if (grown == NULL)
        {
            b->failed = true;
            return;
        }
        b->p = grown;
        b->cap = newcap;
    }
    b->p[b->n++] = (uint8_t)v;
}

static void put_word(bytes *b, unsigned w)
{
    put(b, (w >> 8) & 0xFF);
    put(b, w & 0xFF);
}

void brf_write(mac_state *st)
{
    bytes b = {NULL, 0, 0, false};
    int have_words = 0;
    if (st->brf == NULL)
    {
        return;
    }
    for (int i = 0; i < BRF_LEADER; i++)
    {
        put(&b, BRF_C_FEED);
    }
    put(&b, BRF_C_BEG);
    for (int i = 0; i < st->nbev; i++)
    {
        const mac_brf_ev *e = &st->bev[i];
        if (e->kind == MAC_BEV_AFR)
        {
            put(&b, BRF_C_AFR);
            put_word(&b, e->a);
            put_word(&b, e->b);
            have_words = 1;
            continue;
        }
        if (e->kind == MAC_BEV_SRL || e->kind == MAC_BEV_SFL)
        {
            put(&b, e->kind == MAC_BEV_SRL ? BRF_C_SRL : BRF_C_SFL);
            put_word(&b, e->a);
            have_words = 1;
            continue;
        }
        switch (e->rel)
        {
        case MAC_REL_REL:
            put(&b, BRF_C_LR);
            put_word(&b, (unsigned)e->a + e->voff);
            break;
        case MAC_REL_UNDEF:
            put(&b, BRF_C_LR);
            put_word(&b, e->a);
            break;
        case MAC_REL_BAD:
            put(&b, BRF_C_INHB);
            break;
        default:
            put(&b, BRF_C_LF);
            put_word(&b, e->a);
            break;
        }
        have_words = 1;
        if (e->rel == MAC_REL_BAD)
        {
            /* the real MAC writes nothing after an INHB word: no later word, literal cell or AFR (MK01, MK04, MK05: BEG INHB;
             * MH05: the cells of the )FILL after the INHB are missing; every INHB in the 622 probe objects is the last group) */
            break;
        }
    }
    if (!have_words && st->lines_read == 0)
    {
        /* a text with no line at all: the unit is closed (BEG, END, checksum), then 127 bytes of blank tape, EOF and 127 more
         * (measured: the two empty texts, 386 bytes) */
        put(&b, BRF_C_END);
        put_word(&b, (unsigned)(0x10000u - (BRF_C_BEG + BRF_C_END)) & 0xFFFFu);
        for (int i = 0; i < BRF_LEADER; i++)
        {
            put(&b, BRF_C_FEED);
        }
        put(&b, BRF_C_EOF);
        for (int i = 0; i < BRF_LEADER; i++)
        {
            put(&b, BRF_C_FEED);
        }
    }
    if (b.failed)
    {
        mac_err(st, "out of memory for the object code", NULL);
    }
    else if (fwrite(b.p, 1, b.n, st->brf) != b.n)
    {
        mac_err(st, "cannot write the object file", NULL);
    }
    free(b.p);
}

bool mac_open_brf(mac_state *st, const char *path)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL)
    {
        return false;
    }
    st->brf = f;
    st->own_brf = true;
    return true;
}
