/*
 * reloc.c - Relocation processing for the ND-100 linker.
 *
 * For each word in text/data segments, the corresponding relocation
 * word specifies how to adjust the value:
 *
 *   bits 0:    REL_8 flag (8-bit range check)
 *   bits 1-3:  relocation type (RELMSK)
 *   bits 4-15: symbol number (for REL_UNDEXT only)
 *
 * Relocation types:
 *   0          no relocation
 *   REL_TEXT   add file's text_base
 *   REL_DATA   add file's data_base
 *   REL_BSS    add file's bss_base
 *   REL_ABS    absolute (no adjustment)
 *   REL_UNDEXT resolve via global symbol table
 *   REL_BPTR   byte pointer (segment-relative, doubled)
 */

#include <stdio.h>
#include <string.h>

#include "reloc.h"
#include "symbol.h"
#include "util.h"

/*
 * Look up the symbol name from the object file's local symbol table
 * entry, then find it in the global symbol table.
 */
static const char *
sym_name_from_obj(struct obj_file *obj, int symnum)
{
    uint32_t strx;

    if (symnum < 0 || symnum >= obj->nsyms)
        return NULL;
    strx = obj->syms[symnum].n_strx;
    if (!obj->strtab || strx >= obj->strtab_size)
        return NULL;
    return obj->strtab + strx;
}

/*
 * Apply relocations to a segment (text or data).
 *
 * words:   the segment data (modified in-place)
 * relocs:  the relocation array (parallel to words)
 * nwords:  number of words in the segment
 * obj:     the object file (for base addresses and symbols)
 * segname: "text" or "data" (for error messages)
 *
 * Returns 0 on success, -1 on error.
 */
static int
apply_segment(uint16_t *words, uint16_t *relocs, int nwords,
              struct obj_file *obj, const char *segname)
{
    int i;
    int errors = 0;

    for (i = 0; i < nwords; i++) {
        uint16_t relword = relocs[i];
        uint16_t rtype;
        int is_8bit;
        int symnum;
        const char *symname = NULL;
        struct ld_symbol *sym;
        uint16_t word;
        uint16_t delta = 0;

        if (relword == 0)
            continue;   /* no relocation */

        rtype = relword & RELMSK;
        is_8bit = relword & REL_8;
        word = words[i];

        switch (rtype) {
        case 0:
            /* No relocation (but REL_8 was set alone?) */
            break;

        case REL_ZP:
            /* Zero-page reference, not used on ND-100 */
            warning("%s: %s[%d]: unexpected REL_ZP relocation",
                    obj->filename, segname, i);
            break;

        case REL_TEXT:
            delta = obj->text_base;
            /*
             * For overlay objects: DATA section TEXT-type references
             * need thunk VA substitution.  Without this, function
             * pointers in struct initializers (e.g., struct fileops)
             * get the overlay VA instead of the thunk VA.  Calls
             * through such pointers jump into the overlay window
             * without dispatch, causing crashes when the wrong
             * overlay is mapped.
             *
             * Look up the resolved address in the symbol table.
             * If it matches a thunked symbol's sovalue, substitute
             * with the thunk VA.
             */
            if (obj->overlay_no != 0 &&
                segname[0] == 'd') {  /* "data" segment */
                uint16_t target = (uint16_t)(word + delta);
                extern struct ld_symbol *sym_lookup_by_sovalue(uint16_t);
                struct ld_symbol *sp = sym_lookup_by_sovalue(target);
                if (sp) {
                    delta = sp->value - word;
                    if (trace_flag)
                        fprintf(stderr, "  %s: data[%d]: TEXT->thunk "
                                "'%s' sovalue=0%o -> thunk=0%o\n",
                                obj->filename, i, sp->name,
                                (unsigned)target,
                                (unsigned)sp->value);
                }
            }
            break;

        case REL_DATA:
            delta = obj->data_base - obj->hdr.a_text;
            break;

        case REL_BSS:
            delta = obj->bss_base - obj->hdr.a_text - obj->hdr.a_data;
            break;

        case REL_ABS:
            /* Absolute: no adjustment needed */
            break;

        case REL_UNDEXT:
            symnum = relword >> 4;
            symname = sym_name_from_obj(obj, symnum);
            if (!symname) {
                warning("%s: %s[%d]: invalid symbol number %d",
                        obj->filename, segname, i, symnum);
                errors++;
                break;
            }
            sym = sym_lookup(symname);
            if (!sym || !sym->defined) {
                warning("%s: %s[%d]: unresolved symbol '%s'",
                        obj->filename, segname, i, symname);
                errors++;
                break;
            }
            delta = sym->value;
            if (trace_flag)
                fprintf(stderr, "  %s: %s[%d]: UNDEXT '%s' -> 0%o\n",
                        obj->filename, segname, i, symname,
                        (unsigned)(word + delta));
            break;

        case REL_BPTR:
            /*
             * Byte pointer relocation.  The code word contains a
             * byte address (word address * 2).  Determine whether
             * it refers to text or data by converting back to a
             * word address and comparing against a_text.
             *
             * When layout is contiguous (no -D), data_base equals
             * text_base + a_text, so both paths give the same result.
             */
            {
                uint16_t word_addr = word / 2;
                if (word_addr < obj->hdr.a_text)
                    delta = obj->text_base * 2;
                else
                    delta = (obj->data_base - obj->hdr.a_text) * 2;
            }
            break;

        default:
            warning("%s: %s[%d]: unknown relocation type 0%o",
                    obj->filename, segname, i, rtype);
            errors++;
            break;
        }

        /*
         * Apply the relocation delta.
         *
         * ND-100 memory reference instructions encode the opcode in
         * the high 8 bits and an address displacement in the low 8
         * bits.  When REL_8 is set with a segment-relative type
         * (REL_TEXT, REL_DATA, REL_BSS), the 8-bit field is a
         * PC-relative displacement already resolved by the assembler.
         * These displacements are fixed within the file (the distance
         * between the instruction and its target doesn't change when
         * the file is relocated), so we must NOT add the segment base.
         *
         * REL_8 + REL_UNDEXT resolves a symbol into the low 8 bits.
         * The current assembler emits externals via [.word sym] literal
         * pools (16-bit, no REL_8), but hand-written assembly or other
         * toolchains may produce this combination.  Overflow is fatal
         * since it corrupts the instruction opcode.
         */
        if (is_8bit && (rtype == REL_TEXT || rtype == REL_DATA ||
                        rtype == REL_BSS)) {
            /* P-relative displacement: already correct, skip */
            continue;
        }
        if (is_8bit) {
            uint16_t opcode = word & 0xFF00;
            uint16_t disp = (word & 0x00FF) + delta;
            if (delta != 0 && disp > 0xFF) {
                if (rtype == REL_UNDEXT && symname)
                    warning("%s: %s[%d]: 8-bit displacement overflow "
                            "for '%s' (word 0%o + delta 0%o = 0%o)",
                            obj->filename, segname, i, symname,
                            (unsigned)word, (unsigned)delta,
                            (unsigned)disp);
                else
                    warning("%s: %s[%d]: 8-bit displacement overflow "
                            "(word 0%o + delta 0%o = 0%o)",
                            obj->filename, segname, i,
                            (unsigned)word, (unsigned)delta,
                            (unsigned)disp);
                errors++;
            }
            words[i] = opcode | (disp & 0x00FF);
        } else {
            words[i] = word + delta;
        }
    }

    return errors ? -1 : 0;
}

int
reloc_apply(struct obj_file *obj)
{
    int ret = 0;

    if (obj->hdr.a_text > 0 && obj->trel) {
        if (apply_segment(obj->text, obj->trel, obj->hdr.a_text,
                          obj, "text") < 0)
            ret = -1;
    }

    if (obj->hdr.a_data > 0 && obj->drel) {
        if (apply_segment(obj->data, obj->drel, obj->hdr.a_data,
                          obj, "data") < 0)
            ret = -1;
    }

    return ret;
}
