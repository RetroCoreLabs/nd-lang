/*
 * aout16.c - Read and write a.out16 format object/executable files.
 *
 * File layout (all sizes in the header are in 16-bit words):
 *
 *   Offset (bytes)                          Content
 *   0                                       Header (16 bytes)
 *   16                                      Zero-page data (a_zp * 2 bytes)
 *   16 + zp*2                               Text segment (a_text * 2 bytes)
 *   16 + (zp+text)*2                        Data segment (a_data * 2 bytes)
 *   16 + (zp+text+data)*2                   ZP relocation (a_zp * 2 bytes)
 *   16 + (2*zp+text+data)*2                 Text relocation (a_text * 2 bytes)
 *   16 + (2*zp+2*text+data)*2               Data relocation (a_data * 2 bytes)
 *   16 + (2*zp+2*text+2*data)*2             Symbol table (a_syms * 2 bytes)
 *   16 + (2*zp+2*text+2*data)*2 + syms*2   String table
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aout16.h"
#include "symbol.h"
#include "util.h"

/*
 * Read a complete a.out16 object file into memory.
 * Returns NULL on error (with message printed).
 */
struct obj_file *
aout16_read(const char *filename)
{
    struct obj_file *obj;
    FILE *f;
    long off_text, off_data, off_trel, off_drel, off_syms, off_str;
    int i;

    f = fopen(filename, "rb");
    if (!f) {
        warning("cannot open %s", filename);
        return NULL;
    }

    obj = xmalloc(sizeof(*obj));
    memset(obj, 0, sizeof(*obj));
    obj->filename = xstrdup(filename);

    /* Read header (8 x 16-bit words) */
    if (!read_word(f, &obj->hdr.a_magic) ||
        !read_word(f, &obj->hdr.a_text)  ||
        !read_word(f, &obj->hdr.a_data)  ||
        !read_word(f, &obj->hdr.a_bss)   ||
        !read_word(f, &obj->hdr.a_syms)  ||
        !read_word(f, &obj->hdr.a_entry) ||
        !read_word(f, &obj->hdr.a_zp)    ||
        !read_word(f, &obj->hdr.a_flag)) {
        warning("%s: truncated header", filename);
        goto fail;
    }

    if (obj->hdr.a_magic != A_MAGIC) {
        warning("%s: bad magic number 0%o (expected 0%o)",
                filename, obj->hdr.a_magic, A_MAGIC);
        goto fail;
    }

    if (verbose_flag) {
        fprintf(stderr, "%s: text=%u data=%u bss=%u syms=%u entry=0%o\n",
                filename, obj->hdr.a_text, obj->hdr.a_data,
                obj->hdr.a_bss, obj->hdr.a_syms, obj->hdr.a_entry);
    }

    /* Calculate file offsets (in bytes) */
    off_text = AOUTHDRSZ + obj->hdr.a_zp * 2;
    off_data = off_text + obj->hdr.a_text * 2;
    off_trel = off_data + obj->hdr.a_data * 2 + obj->hdr.a_zp * 2;
    off_drel = off_trel + obj->hdr.a_text * 2;
    off_syms = off_drel + obj->hdr.a_data * 2;
    off_str  = off_syms + obj->hdr.a_syms * 2;

    /* Read text segment */
    if (obj->hdr.a_text > 0) {
        obj->text = xmalloc(obj->hdr.a_text * sizeof(uint16_t));
        fseek(f, off_text, SEEK_SET);
        for (i = 0; i < obj->hdr.a_text; i++) {
            if (!read_word(f, &obj->text[i])) {
                warning("%s: truncated text segment at word %d", filename, i);
                goto fail;
            }
        }
    }

    /* Read data segment */
    if (obj->hdr.a_data > 0) {
        obj->data = xmalloc(obj->hdr.a_data * sizeof(uint16_t));
        fseek(f, off_data, SEEK_SET);
        for (i = 0; i < obj->hdr.a_data; i++) {
            if (!read_word(f, &obj->data[i])) {
                warning("%s: truncated data segment at word %d", filename, i);
                goto fail;
            }
        }
    }

    /* Read text relocation array */
    if (obj->hdr.a_text > 0) {
        obj->trel = xmalloc(obj->hdr.a_text * sizeof(uint16_t));
        fseek(f, off_trel, SEEK_SET);
        for (i = 0; i < obj->hdr.a_text; i++) {
            if (!read_word(f, &obj->trel[i])) {
                warning("%s: truncated text relocation at word %d",
                        filename, i);
                goto fail;
            }
        }
    }

    /* Read data relocation array */
    if (obj->hdr.a_data > 0) {
        obj->drel = xmalloc(obj->hdr.a_data * sizeof(uint16_t));
        fseek(f, off_drel, SEEK_SET);
        for (i = 0; i < obj->hdr.a_data; i++) {
            if (!read_word(f, &obj->drel[i])) {
                warning("%s: truncated data relocation at word %d",
                        filename, i);
                goto fail;
            }
        }
    }

    /* Read symbol table */
    obj->nsyms = obj->hdr.a_syms / 4;  /* a_syms = nsyms * AOUTSYMSZ/2 */
    if (obj->nsyms > 0) {
        obj->syms = xmalloc(obj->nsyms * sizeof(struct aout16_sym));
        fseek(f, off_syms, SEEK_SET);
        for (i = 0; i < obj->nsyms; i++) {
            if (!read_long(f, &obj->syms[i].n_strx) ||
                !read_word(f, &obj->syms[i].n_type) ||
                !read_word(f, &obj->syms[i].n_value)) {
                warning("%s: truncated symbol table at entry %d",
                        filename, i);
                goto fail;
            }
        }

        /* Read string table */
        fseek(f, off_str, SEEK_SET);
        if (!read_long(f, &obj->strtab_size)) {
            warning("%s: cannot read string table size", filename);
            goto fail;
        }

        if (obj->strtab_size < 4) {
            warning("%s: invalid string table size %u", filename,
                    obj->strtab_size);
            goto fail;
        }

        obj->strtab = xmalloc(obj->strtab_size);
        /* Store the size back into the first 4 bytes */
        obj->strtab[0] = obj->strtab_size & 0xFF;
        obj->strtab[1] = (obj->strtab_size >> 8) & 0xFF;
        obj->strtab[2] = (obj->strtab_size >> 16) & 0xFF;
        obj->strtab[3] = (obj->strtab_size >> 24) & 0xFF;

        /* Read rest of string table */
        if (obj->strtab_size > 4) {
            size_t remaining = obj->strtab_size - 4;
            if (fread(obj->strtab + 4, 1, remaining, f) != remaining) {
                warning("%s: truncated string table", filename);
                goto fail;
            }
        }
    }

    fclose(f);
    return obj;

fail:
    fclose(f);
    aout16_free(obj);
    return NULL;
}

/*
 * Get the name of a symbol from an object file's string table.
 */
const char *
aout16_sym_name(struct obj_file *obj, int symidx)
{
    uint32_t strx;

    if (symidx < 0 || symidx >= obj->nsyms)
        return "<invalid>";
    strx = obj->syms[symidx].n_strx;
    if (!obj->strtab || strx >= obj->strtab_size)
        return "<bad strx>";
    return obj->strtab + strx;
}

/*
 * Callback state for counting/writing common-allocated symbols.
 * These symbols exist only in the global linker table (not in any
 * per-object symbol array) so aout16_write_exec must emit them
 * separately.
 */
struct common_emit_state {
    int count;              /* number of common-allocated symbols */
    FILE *f;                /* output file (NULL during count pass) */
    char *strbuf;           /* string table buffer */
    uint32_t strbuf_size;   /* current string table size */
    uint32_t strbuf_cap;    /* string table buffer capacity */
};

static void
count_common_sym(struct ld_symbol *sym, void *arg)
{
    struct common_emit_state *cs = arg;
    if (sym->common_allocated)
        cs->count++;
}

static void
write_common_sym(struct ld_symbol *sym, void *arg)
{
    struct common_emit_state *cs = arg;
    const char *name;
    size_t namelen;
    uint32_t str_offset;

    if (!sym->common_allocated)
        return;

    name = sym->name;
    namelen = strlen(name) + 1;

    str_offset = cs->strbuf_size;

    while (cs->strbuf_size + namelen > cs->strbuf_cap) {
        cs->strbuf_cap *= 2;
        cs->strbuf = xrealloc(cs->strbuf, cs->strbuf_cap);
    }

    memcpy(cs->strbuf + cs->strbuf_size, name, namelen);
    cs->strbuf_size += namelen;

    write_long(cs->f, str_offset);
    write_word(cs->f, sym->type);       /* N_BSS | N_EXT */
    write_word(cs->f, sym->value);      /* BSS address */
}

/*
 * Write the final linked executable.
 *
 * Segments have already been relocated in-place in each obj_file.
 * This function concatenates them and writes the output header.
 */
int
aout16_write_exec(const char *outfile,
                  struct obj_file **objs, int nobj,
                  uint16_t text_size, uint16_t data_size,
                  uint16_t bss_size, uint16_t entry,
                  int strip_syms, uint16_t magic,
                  struct ld_defsym *defsyms, int ndefsyms,
                  struct ld_overlay *overlays, int novl,
                  struct ld_thunks *thunks)
{
    FILE *f;
    int i, j;
    int nsyms_out = 0;
    uint32_t str_offset;
    int is_xexec = (magic == A_MAGIC_XEXEC);
    int has_thunks = (thunks != NULL && thunks->n > 0);

    f = fopen(outfile, "wb");
    if (!f) {
        warning("cannot create %s", outfile);
        return -1;
    }

    /*
     * Count output symbols (if not stripping).
     * We output only defined global (N_EXT) symbols, skipping
     * undefined references that were resolved during linking.
     */
    if (!strip_syms) {
        for (i = 0; i < nobj; i++) {
            for (j = 0; j < objs[i]->nsyms; j++) {
                uint8_t type = objs[i]->syms[j].n_type & 0xFF;
                /* Stab entries have type > N_ZREL|N_EXT (0x25).
                 * N_FUN (0x24) collides with N_BSS|N_EXT; detect
                 * by ':' in the name (stab format like "_main:F1"). */
                if (type > (N_ZREL | N_EXT))
                    continue;
                if (type == (N_BSS | N_EXT) && objs[i]->strtab) {
                    const char *sn = objs[i]->strtab +
                                     objs[i]->syms[j].n_strx;
                    if (sn && strchr(sn, ':'))
                        continue;
                }
                if ((type & N_EXT) && (type & N_TYPE_MASK) != N_UNDF)
                    nsyms_out++;
            }
        }
        /* Count common-allocated symbols from the global table.
         * These have no per-object entry with a defined type, so the
         * loop above skips them.  They must be emitted separately. */
        {
            struct common_emit_state ces;
            ces.count = 0;
            sym_foreach(count_common_sym, &ces);
            nsyms_out += ces.count;
        }

        nsyms_out += ndefsyms;
    }

    /* Write header */
    write_word(f, magic);
    write_word(f, text_size);
    write_word(f, data_size);
    write_word(f, bss_size);
    write_word(f, nsyms_out * 4);  /* a_syms in words */
    write_word(f, entry);
    write_word(f, 0);               /* a_zp = 0 */
    write_word(f, strip_syms ? 1 : 0);  /* a_flag */

    /*
     * xexec: emit 16-word ovlhdr immediately after the 8-word exec
     * header.  Layout matches 2.11BSD h/exec.h struct ovlhdr:
     *   word 0      max_ovl (size of largest overlay, words)
     *   word 1..15  ov_siz[0..14] (size of each overlay, 0 = absent)
     */
    if (is_xexec) {
        uint16_t max_ovl = 0;
        uint16_t ov_siz[LD_NOVL];
        int k;
        for (k = 0; k < LD_NOVL; k++)
            ov_siz[k] = 0;
        for (k = 0; k < novl; k++) {
            int idx = overlays[k].index - 1;
            if (idx < 0 || idx >= LD_NOVL)
                continue;
            ov_siz[idx] = overlays[k].a_text;
            if (overlays[k].a_text > max_ovl)
                max_ovl = overlays[k].a_text;
        }
        write_word(f, max_ovl);
        for (k = 0; k < LD_NOVL; k++)
            write_word(f, ov_siz[k]);
    }

    /*
     * Write text section.
     *
     * In --overlay-group mode (is_xexec && has_thunks), text_size
     * covers ONLY base .o's + thunks.  Overlay .o's get their bytes
     * emitted separately in the overlay-text phase below.  Without
     * --overlay-group, text_size covers every .o (base case).
     */
    {
        uint16_t text_written = 0;
        for (i = 0; i < nobj; i++) {
            if (has_thunks && objs[i]->overlay_no != 0)
                continue;  /* overlay .o -- emitted as overlay text */
            for (j = 0; j < objs[i]->hdr.a_text; j++)
                write_word(f, objs[i]->text[j]);
            text_written += objs[i]->hdr.a_text;
        }

        /* Emit auto-generated thunks after BASE text.  One 5-word
         * stub per overlay TEXT|EXT in the exact same order the
         * linker used when assigning thunk VAs.
         *
         * 5-word split-I/D-safe format:
         *   word 0: LDA *3    -- A = overlay_va from I-space (mode 0)
         *   word 1: SAT N     -- T = overlay number
         *   word 2: JPL I *2  -- jump to [[P+2]] = _ovhndlr; L = P+1
         *   word 3: overlay_va        (data, read by LDA at word 0)
         *   word 4: _ovhndlr address  (data, read by JPL I at word 2)
         *
         * After thunk: A = function VA, T = overlay number,
         *   L = addr+3 (must be bumped by 2 in _ovhndlr). */
        if (has_thunks) {
            int t;
            /* Pad to thunk start offset.  When --thunk-base places
             * thunks at a fixed VA beyond the end of BASE .o text,
             * text_offset > text_written and we zero-fill the gap.
             * Without --thunk-base, text_offset == text_written and
             * this loop is a no-op. */
            while (text_written < thunks->text_offset) {
                write_word(f, 0);
                text_written++;
            }
            for (t = 0; t < thunks->n; t++) {
                if (thunks->overlay_no[t] == 0) {
                    /* BASE thunk: 2-word JMP I redirect.
                     * Preserves L (return address) so leaf functions
                     * called from interrupt handlers work correctly.
                     *   word 0: JMP I *1  (jump indirect, next word)
                     *   word 1: real function address */
                    write_word(f, 0125001u);  /* JMP I *1 */
                    write_word(f, thunks->sovalue[t]);
                    text_written += 2;
                } else {
                    /* Overlay thunk: 5-word dispatch stub.
                     *   word 0: LDA *3    (A = overlay VA)
                     *   word 1: SAT N     (T = overlay number)
                     *   word 2: JMP I *2  (jump to _ovhndlr)
                     *   word 3: overlay VA
                     *   word 4: _ovhndlr address */
                    write_word(f, 0044003u);
                    write_word(f, 0171000u | thunks->overlay_no[t]);
                    write_word(f, 0125002u);
                    write_word(f, thunks->sovalue[t]);
                    write_word(f, thunks->ovhndlr_addr);
                    text_written += 5;
                }
            }
        }

        /* Pad text to declared text_size (for split I/D click alignment). */
        while (text_written < text_size) {
            write_word(f, 0);
            text_written++;
        }
    }

    /*
     * xexec: write overlay text sections after BASE text and BEFORE
     * data.  This matches the 2.11BSD xexec file layout:
     *
     *   exec hdr | ovlhdr | base text | ov1 text | ov2 text | ... |
     *   data | text reloc | data reloc | symtab | strtab
     *
     * Overlay sections are ordered by index (ov_siz[0] first, etc.)
     * so the loader reads them in that order.
     *
     * Sources:
     *   --overlay (pre-linked): bytes come from overlays[k].text.
     *   --overlay-group:        bytes come from objs[i]->text for
     *                           each obj with overlay_no == slot.
     */
    if (is_xexec) {
        int slot;
        for (slot = 1; slot <= LD_NOVL; slot++) {
            int k, emitted = 0;

            /* Pre-linked bank matching this slot? */
            for (k = 0; k < novl; k++) {
                if (overlays[k].index != slot || !overlays[k].text)
                    continue;
                for (j = 0; j < overlays[k].a_text; j++)
                    write_word(f, overlays[k].text[j]);
                emitted = 1;
                break;
            }
            if (emitted)
                continue;

            /* --overlay-group objects in this slot, in input order. */
            for (i = 0; i < nobj; i++) {
                if (objs[i]->overlay_no != slot)
                    continue;
                for (j = 0; j < objs[i]->hdr.a_text; j++)
                    write_word(f, objs[i]->text[j]);
            }
        }
    }

    /* Write data segments (concatenated in order, ALL .o's share). */
    for (i = 0; i < nobj; i++) {
        for (j = 0; j < objs[i]->hdr.a_data; j++)
            write_word(f, objs[i]->data[j]);
    }

    /*
     * Write empty relocation arrays.  The emulator's load_aout()
     * always expects relocation arrays to be present (it computes
     * the symbol table offset by adding their sizes), so we must
     * write zero-filled arrays even for a final executable.
     */
    for (i = 0; i < text_size; i++)
        write_word(f, 0);
    for (i = 0; i < data_size; i++)
        write_word(f, 0);

    /* Write symbol table and string table if not stripped */
    if (!strip_syms && nsyms_out > 0) {
        /*
         * Build merged string table and write symbols.
         * String table starts with a 4-byte size field.
         * We assign new string offsets as we go.
         */
        char *strbuf;
        uint32_t strbuf_size = 4;  /* start after size field */
        uint32_t strbuf_cap = 4096;

        strbuf = xmalloc(strbuf_cap);

        /* Reserve space for the size field */
        memset(strbuf, 0, 4);

        for (i = 0; i < nobj; i++) {
            for (j = 0; j < objs[i]->nsyms; j++) {
                uint8_t type = objs[i]->syms[j].n_type & 0xFF;
                uint8_t base_type = type & N_TYPE_MASK;
                uint16_t nvalue = objs[i]->syms[j].n_value;
                const char *name;
                size_t namelen;

                /* Skip stab entries (see counting loop above) */
                if (type > (N_ZREL | N_EXT))
                    continue;
                if (type == (N_BSS | N_EXT) && objs[i]->strtab) {
                    const char *sn = objs[i]->strtab +
                                     objs[i]->syms[j].n_strx;
                    if (sn && strchr(sn, ':'))
                        continue;
                }
                if (!(type & N_EXT) || base_type == N_UNDF)
                    continue;

                /* Adjust value by per-file base (obj->syms
                 * stores the original file-relative value) */
                name = aout16_sym_name(objs[i], j);

                switch (base_type) {
                case N_TEXT:
                    /*
                     * When thunks are active, ALL TEXT|EXT symbols
                     * (both BASE and overlay) have been redirected to
                     * thunk VAs in the global table.  Use the global
                     * table value so the output symbol table carries
                     * the thunk VA, not the original address.
                     */
                    if (has_thunks) {
                        struct ld_symbol *sp = sym_lookup(name);
                        if (sp && sp->defined && sp->sovalue != 0) {
                            nvalue = sp->value;  /* thunk VA */
                            break;
                        }
                    }
                    nvalue += objs[i]->text_base;
                    break;
                case N_DATA:
                    nvalue = nvalue - objs[i]->hdr.a_text + objs[i]->data_base;
                    break;
                case N_BSS:
                    nvalue = nvalue - objs[i]->hdr.a_text - objs[i]->hdr.a_data + objs[i]->bss_base;
                    break;
                }
                namelen = strlen(name) + 1;  /* include null */

                /* Record current string offset for this symbol */
                str_offset = strbuf_size;

                /* Grow string buffer if needed */
                while (strbuf_size + namelen > strbuf_cap) {
                    strbuf_cap *= 2;
                    strbuf = xrealloc(strbuf, strbuf_cap);
                }

                memcpy(strbuf + strbuf_size, name, namelen);
                strbuf_size += namelen;

                /* Write symbol entry */
                write_long(f, str_offset);
                write_word(f, objs[i]->syms[j].n_type);
                write_word(f, nvalue);
            }
        }

        /* Write common-allocated symbols from global table */
        {
            struct common_emit_state ces;
            ces.count = 0;
            ces.f = f;
            ces.strbuf = strbuf;
            ces.strbuf_size = strbuf_size;
            ces.strbuf_cap = strbuf_cap;
            sym_foreach(write_common_sym, &ces);
            strbuf = ces.strbuf;
            strbuf_size = ces.strbuf_size;
            strbuf_cap = ces.strbuf_cap;
        }

        /* Write linker-defined symbols */
        for (i = 0; i < ndefsyms; i++) {
            const char *name = defsyms[i].name;
            size_t namelen = strlen(name) + 1;

            str_offset = strbuf_size;

            while (strbuf_size + namelen > strbuf_cap) {
                strbuf_cap *= 2;
                strbuf = xrealloc(strbuf, strbuf_cap);
            }

            memcpy(strbuf + strbuf_size, name, namelen);
            strbuf_size += namelen;

            write_long(f, str_offset);
            write_word(f, defsyms[i].type);
            write_word(f, defsyms[i].value);
        }

        /* Pad string table to even size */
        if (strbuf_size & 1) {
            if (strbuf_size + 1 > strbuf_cap) {
                strbuf_cap *= 2;
                strbuf = xrealloc(strbuf, strbuf_cap);
            }
            strbuf[strbuf_size++] = 0;
        }

        /* Fill in the size field */
        if (big_endian_flag) {
            strbuf[0] = (strbuf_size >> 24) & 0xFF;
            strbuf[1] = (strbuf_size >> 16) & 0xFF;
            strbuf[2] = (strbuf_size >> 8) & 0xFF;
            strbuf[3] = strbuf_size & 0xFF;
        } else {
            strbuf[0] = strbuf_size & 0xFF;
            strbuf[1] = (strbuf_size >> 8) & 0xFF;
            strbuf[2] = (strbuf_size >> 16) & 0xFF;
            strbuf[3] = (strbuf_size >> 24) & 0xFF;
        }

        /* Write string table */
        fwrite(strbuf, 1, strbuf_size, f);

        free(strbuf);
    }

    fclose(f);
    return 0;
}

/*
 * Write a relocatable a.out16 by merging multiple object files.
 *
 * The output is a valid object file (a_flag=0, reloc present) that
 * can be linked again.  Segments are concatenated, relocation arrays
 * are merged with REL_UNDEXT symbol numbers remapped, and all symbols
 * are emitted with values adjusted by per-file offset.
 */
int
aout16_write_reloc(const char *outfile,
                   struct obj_file **objs, int nobj,
                   uint16_t text_size, uint16_t data_size,
                   uint16_t bss_size)
{
    FILE *f;
    int i, j;
    int *sym_base;       /* cumulative symbol count per object */
    int total_syms = 0;
    char *strbuf;
    uint32_t strbuf_size = 4;
    uint32_t strbuf_cap = 4096;

    f = fopen(outfile, "wb");
    if (!f) {
        warning("cannot create %s", outfile);
        return -1;
    }

    /* Compute symbol base offsets for remapping REL_UNDEXT */
    sym_base = xmalloc(nobj * sizeof(int));
    for (i = 0; i < nobj; i++) {
        sym_base[i] = total_syms;
        total_syms += objs[i]->nsyms;
    }

    /* Write header: a_flag=0 means relocation present */
    write_word(f, A_MAGIC);
    write_word(f, text_size);
    write_word(f, data_size);
    write_word(f, bss_size);
    write_word(f, total_syms * 4);  /* a_syms in words */
    write_word(f, 0);               /* a_entry (not meaningful for .o) */
    write_word(f, 0);               /* a_zp = 0 */
    write_word(f, 0);               /* a_flag = 0 (reloc present) */

    /* Write concatenated text segments (unmodified) */
    for (i = 0; i < nobj; i++) {
        for (j = 0; j < objs[i]->hdr.a_text; j++)
            write_word(f, objs[i]->text[j]);
    }

    /* Write concatenated data segments (unmodified) */
    for (i = 0; i < nobj; i++) {
        for (j = 0; j < objs[i]->hdr.a_data; j++)
            write_word(f, objs[i]->data[j]);
    }

    /* Write merged text relocation arrays.
     * For REL_UNDEXT entries, remap the symbol number. */
    for (i = 0; i < nobj; i++) {
        for (j = 0; j < objs[i]->hdr.a_text; j++) {
            uint16_t relword = objs[i]->trel ? objs[i]->trel[j] : 0;
            if ((relword & RELMSK) == REL_UNDEXT) {
                int old_symnum = relword >> 4;
                int new_symnum = sym_base[i] + old_symnum;
                relword = (new_symnum << 4) | (relword & 0x0F);
            }
            write_word(f, relword);
        }
    }

    /* Write merged data relocation arrays */
    for (i = 0; i < nobj; i++) {
        for (j = 0; j < objs[i]->hdr.a_data; j++) {
            uint16_t relword = objs[i]->drel ? objs[i]->drel[j] : 0;
            if ((relword & RELMSK) == REL_UNDEXT) {
                int old_symnum = relword >> 4;
                int new_symnum = sym_base[i] + old_symnum;
                relword = (new_symnum << 4) | (relword & 0x0F);
            }
            write_word(f, relword);
        }
    }

    /* Write all symbols with values adjusted by per-file offset.
     * Build a merged string table as we go. */
    strbuf = xmalloc(strbuf_cap);
    memset(strbuf, 0, 4);

    for (i = 0; i < nobj; i++) {
        for (j = 0; j < objs[i]->nsyms; j++) {
            const char *name;
            size_t namelen;
            uint32_t str_offset;
            uint16_t ntype = objs[i]->syms[j].n_type;
            uint16_t nvalue = objs[i]->syms[j].n_value;
            uint8_t base_type = ntype & N_TYPE_MASK;

            /* Adjust defined symbol values by per-file base offset */
            if (base_type == N_TEXT)
                nvalue += objs[i]->text_base;
            else if (base_type == N_DATA)
                nvalue = nvalue - objs[i]->hdr.a_text + objs[i]->data_base;
            else if (base_type == N_BSS)
                nvalue = nvalue - objs[i]->hdr.a_text - objs[i]->hdr.a_data + objs[i]->bss_base;
            /* N_ABS and N_UNDF: no adjustment */

            /* Get symbol name */
            name = aout16_sym_name(objs[i], j);
            namelen = strlen(name) + 1;

            str_offset = strbuf_size;
            while (strbuf_size + namelen > strbuf_cap) {
                strbuf_cap *= 2;
                strbuf = xrealloc(strbuf, strbuf_cap);
            }
            memcpy(strbuf + strbuf_size, name, namelen);
            strbuf_size += namelen;

            write_long(f, str_offset);
            write_word(f, ntype);
            write_word(f, nvalue);
        }
    }

    /* Pad string table to even size */
    if (strbuf_size & 1) {
        if (strbuf_size + 1 > strbuf_cap) {
            strbuf_cap *= 2;
            strbuf = xrealloc(strbuf, strbuf_cap);
        }
        strbuf[strbuf_size++] = 0;
    }

    /* Fill in the size field */
    strbuf[0] = strbuf_size & 0xFF;
    strbuf[1] = (strbuf_size >> 8) & 0xFF;
    strbuf[2] = (strbuf_size >> 16) & 0xFF;
    strbuf[3] = (strbuf_size >> 24) & 0xFF;

    /* Write string table */
    fwrite(strbuf, 1, strbuf_size, f);

    free(strbuf);
    free(sym_base);
    fclose(f);
    return 0;
}

/*
 * Free an object file and all its allocated memory.
 */
void
aout16_free(struct obj_file *obj)
{
    if (!obj)
        return;
    free(obj->filename);
    free(obj->text);
    free(obj->data);
    free(obj->trel);
    free(obj->drel);
    free(obj->syms);
    free(obj->strtab);
    free(obj);
}
