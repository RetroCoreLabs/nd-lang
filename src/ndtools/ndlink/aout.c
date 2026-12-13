/*
 * aout.c - taking an nd500-as object file apart. See aout.h for the format and where
 * each fact is from.
 */
#include "aout.h"

#include <string.h>

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

int aout_is_object(const uint8_t *buf, size_t len)
{
    return len >= 4 && be32(buf) == AOUT_IMAGIC;
}

int aout_open(const uint8_t *buf, size_t len, aout_file *f, const char **why)
{
    aout_header *h = &f->header;
    uint64_t at;

    memset(f, 0, sizeof *f);
    if (len < AOUT_HEADER_BYTES)
    {
        *why = "shorter than an a.out header";
        return -1;
    }
    /* The header: eight 32-bit numbers in this order (a.out.h aout_unpack_exec). */
    h->magic = be32(buf + AOUT_HDR_MAGIC);
    h->text = be32(buf + AOUT_HDR_TEXT);
    h->data = be32(buf + AOUT_HDR_DATA);
    h->bss = be32(buf + AOUT_HDR_BSS);
    h->syms = be32(buf + AOUT_HDR_SYMS);
    h->entry = be32(buf + AOUT_HDR_ENTRY);
    h->trsize = be32(buf + AOUT_HDR_TRSIZE);
    h->drsize = be32(buf + AOUT_HDR_DRSIZE);
    if (h->magic != AOUT_IMAGIC)
    {
        /* The other magic numbers of a.out.h (0407, 0410, 0413) are linked programs for
         * NDIX, not objects from nd500-as. */
        *why = "not an object file from nd500-as (the magic number is not 0411)";
        return -1;
    }
    if (h->syms % AOUT_SYMBOL_BYTES != 0 || h->trsize % AOUT_RELOC_BYTES != 0 ||
        h->drsize % AOUT_RELOC_BYTES != 0)
    {
        *why = "a table size in the header is not a whole number of entries";
        return -1;
    }

    /* The parts follow each other without gaps; an object has its text right after the
     * header (a.out.h N_TXTOFF, N_SYMOFF, N_STROFF). */
    at = AOUT_HEADER_BYTES;
    f->text = buf + at;
    at += h->text;
    if (at > len)
    {
        goto cut_short;
    }
    f->data = buf + at;
    at += h->data;
    if (at > len)
    {
        goto cut_short;
    }
    f->text_relocs = buf + at;
    f->ntext_relocs = h->trsize / AOUT_RELOC_BYTES;
    at += h->trsize;
    if (at > len)
    {
        goto cut_short;
    }
    f->data_relocs = buf + at;
    f->ndata_relocs = h->drsize / AOUT_RELOC_BYTES;
    at += h->drsize;
    if (at > len)
    {
        goto cut_short;
    }
    f->symbols = buf + at;
    f->nsymbols = h->syms / AOUT_SYMBOL_BYTES;
    at += h->syms;
    if (at > len)
    {
        goto cut_short;
    }

    /* The string table starts with its own size, a 32-bit number (AOUT_STRING_TABLE_FIRST_NAME
     * bytes) that counts those four bytes
     * (measured: LEX22.o has 42H there and the table runs from 45EH to the end of the
     * file at 4A0H). A file with no symbols may end here. */
    f->strings = buf + at;
    if (len - at >= AOUT_STRING_TABLE_FIRST_NAME)
    {
        f->strings_size = be32(buf + at);
        if (f->strings_size < AOUT_STRING_TABLE_FIRST_NAME || f->strings_size > len - at)
        {
            *why = "the string table is longer than the file";
            return -1;
        }
    }
    else if (f->nsymbols != 0)
    {
        goto cut_short;
    }
    return 0;

cut_short:
    *why = "the file is shorter than its header says";
    return -1;
}

int aout_symbol_at(const aout_file *f, size_t i, aout_symbol *s)
{
    /* 12 bytes: name offset in the string table (4), type (1), other (1), desc (2),
     * value (4) - a.out.h aout_unpack_nlist. */
    const uint8_t *p = f->symbols + i * AOUT_SYMBOL_BYTES;
    uint32_t strx = be32(p + AOUT_SYM_STRX);

    s->type = p[AOUT_SYM_TYPE];
    s->value = be32(p + AOUT_SYM_VALUE);
    s->name = "";
    if (strx < AOUT_STRING_TABLE_FIRST_NAME || strx >= f->strings_size)
    {
        return -1;
    }
    /* The name must end inside the table. */
    if (memchr(f->strings + strx, 0, f->strings_size - strx) == NULL)
    {
        return -1;
    }
    s->name = (const char *)(f->strings + strx);
    return 0;
}

void aout_reloc_at(const aout_file *f, int in_data, size_t i, aout_reloc *r)
{
    const uint8_t *p = (in_data ? f->data_relocs : f->text_relocs) + i * AOUT_RELOC_BYTES;
    uint32_t w = be32(p + AOUT_REL_INFO);

    r->address = be32(p + AOUT_REL_ADDRESS);
    r->symbolnum = (w >> AOUT_RI_SYMBOLNUM_SHIFT) & AOUT_RI_SYMBOLNUM_MASK;
    r->pcrel = (w >> AOUT_RI_PCREL_SHIFT) & 1u;
    r->length = (w >> AOUT_RI_LENGTH_SHIFT) & AOUT_RI_LENGTH_MASK;
    r->is_extern = (w >> AOUT_RI_EXTERN_SHIFT) & 1u;
    r->pad = w & AOUT_RI_UNUSED_MASK;
}
