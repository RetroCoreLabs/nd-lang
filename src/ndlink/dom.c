/*
 * dom.c - writing a domain file. See dom.h for the layout and where each number is from.
 */
#include "dom.h"

#include <string.h>

/* Store a number most significant byte first. */
static void put16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

uint64_t dom_trap_modification_mask(void)
{
    /*
     * The traps of SET-TRAP-CONDITION (LM 7212-7260):
     *
     *    9        OVERFLOW                                   ignorable
     *   11 - 29   INVALID-OPERATION ... PROGRAMMED-TRAP      ignorable
     *   30 - 36   DISABLE-PROCESS-SWITCH-TIMEOUT ...
     *             PROTECT-VIOLATION                          non-ignorable
     *   37 - 41   TRAP-HANDLER-MISSING ... HARDWARE-FAULT    fatal
     *
     * A program may enable or disable the ignorable and the non-ignorable ones. The fatal
     * ones it may not: "These bits are always reset anyway. You are not actually allowed
     * to change them." (LM 7266). Trap number n is bit n.
     *
     * The result is 0000001F FFFFFA00H, which is what ND Linker B01 writes into TEMM2 and
     * TEMM1 of every domain measured.
     */
    uint64_t mask = (uint64_t)1 << 9;
    unsigned n;
    for (n = 11; n <= 36; n++)
        mask |= (uint64_t)1 << n;
    return mask;
}

/* Fill one 28-byte segment part (LM 8730-8766). */
static void put_segment_part(uint8_t *p, uint32_t file_offset, uint32_t size, uint32_t att)
{
    put32(p + DOM_SEG_LB, file_offset);
    put32(p + DOM_SEG_SZ, size);
    put32(p + DOM_SEG_ATT, att);
    /* FLA, FUA, AFA, MINP, MAXP: all 0 in a domain loaded with plain LOAD (measured).
     * They belong to the fixed-segment attributes (bits 10 to 12), which are not set. */
    put32(p + DOM_SEG_FLA, 0);
    put32(p + DOM_SEG_FUA, 0);
    put32(p + DOM_SEG_AFA, 0);
    put16(p + DOM_SEG_MINP, 0);
    put16(p + DOM_SEG_MAXP, 0);
}

void dom_build_header(const ndl_domain *d, uint8_t *header)
{
    uint64_t temm = dom_trap_modification_mask();
    uint8_t *seg;

    /* Everything not set below is zero: no mother and no child domains (LM 8617-8624), no
     * indirect segments (LM 8698-8707), an empty name pool with FREIND 0, priority 0,
     * machine and operating system 0. Measured: the 74 real headers differ from each other
     * only in the fields this function takes from `d`, and in the size of the link
     * information. */
    memset(header, 0, DOM_HEADER_BYTES);

    /* ---- File header ---- */
    put32(header + DOM_OFF_LINKLOCK, DOM_LINKLOCK);
    header[DOM_OFF_VERSION]  = DOM_VERSION_B01;
    header[DOM_OFF_REVISION] = DOM_REVISION_B01;
    /* FLAGS: a :DOM file, a root domain, for SINTRAN III, for the ND-500.
     *
     * "TrapBlock is valid" is NOT set. Measured: B01 writes F0H, not F8H, when the load
     * session had no SET-TRAP-CONDITION, although it fills in THA and TEMM. That fits the
     * manual: only SET-TRAP-CONDITION "sets up a valid trap block" (LM 1530); the area
     * that CLOSE allocates on its own (LM 7206) does not make the block valid. The PLANC
     * auto job has no SET-TRAP-CONDITION, so PLANC domains have no valid trap block.
     *
     * MACHINE stays 0, "undefined" (LM 8968): no PLANC module names a target machine in
     * its BEG (the loader refuses modules that do, link.c). */
    header[DOM_OFF_FLAGS] = (uint8_t)(DOM_FLAG_ND500 | DOM_FLAG_SINTRAN_III |
                                      DOM_FLAG_ROOT_DOMAIN | DOM_FLAG_IS_DOMAIN);
    header[DOM_OFF_MACHINE] = 0;
    header[DOM_OFF_OSID]    = 0; /* 0 - 9: "ND-OS (SINTRAN-III)" (LM 9011) */
    put16(header + DOM_OFF_PRIVILEGES, DOM_PRIVILEGES_WORD0_B01);

    /* ---- Common part ---- */
    put16(header + DOM_OFF_FREIND, 0);
    /* Both areas start where the real linker puts them. The debug area is empty. */
    put32(header + DOM_OFF_DEBUG_LB, DOM_DEBUG_AT);
    put32(header + DOM_OFF_DEBUG_SZ, 0);
    put32(header + DOM_OFF_LINK_LB, DOM_LINK_AT);
    /* The size of the link information is what the routine that writes the area gives
     * back: the bytes of the list with the four zero bytes that end it, and 0 for a domain
     * without symbols (linkinfo.c, lit_build; measured: D7H for TRAP2, 0 for GEN04). The
     * bytes the real linker leaves behind the list are not counted. */
    put32(header + DOM_OFF_LINK_SZ, d->link_info_size);
    put32(header + DOM_OFF_STADDR, d->start_address);
    put32(header + DOM_OFF_RESTADDR, DOM_NO_ADDRESS);
    /* The trap block (LM 1526): THA, then the enable registers. No trap is enabled for
     * the mother (MTE), the domain itself (OTE) or children (CTE): the load session had no
     * SET-TRAP-CONDITION. Measured, and written up in
     * docs/measurements/nd500-traps-2026-10-11.md. */
    put32(header + DOM_OFF_THA, d->trap_handler_address);
    put32(header + DOM_OFF_MTE2, 0);
    put32(header + DOM_OFF_MTE1, 0);
    put32(header + DOM_OFF_OTE2, 0);
    put32(header + DOM_OFF_OTE1, 0);
    put32(header + DOM_OFF_CTE2, 0);
    put32(header + DOM_OFF_CTE1, 0);
    put32(header + DOM_OFF_TEMM2, (uint32_t)(temm >> 32));
    put32(header + DOM_OFF_TEMM1, (uint32_t)temm);
    put32(header + DOM_OFF_PRIORITY, 0);

    /* ---- Language ---- */
    /* Bits 31 down to 22: one per source language loaded. Bits 7 to 0: the language of
     * the main start address (LM 9040-9055). Measured: 20000002H for a PLANC program, and
     * A0000002H for one that also pulled an assembly module out of the library. */
    put32(header + DOM_OFF_LANGUAGE_MSAL, d->language_mask | (d->msa_language & 0xFFu));

    /* ---- Segment table ---- */
    /* Entry n describes logical segment n: program part, then data part (LM 9103-9122). */
    seg = header + DOM_OFF_SEGMENT_TABLE + d->segment * DOM_SEGMENT_ENTRY;
    put_segment_part(seg, DOM_PROGRAM_AT, d->program_size, DOM_ATT_PROGRAM_DEFAULT);
    put_segment_part(seg + DOM_SEGMENT_PART, DOM_DATA_AT, d->data_size, DOM_ATT_DATA_DEFAULT);
}

uint32_t dom_file_size(const ndl_domain *d)
{
    /* Measured: TRAP2.DOM is 6301868 bytes = 602000H + 8ACH, its data segment size. The
     * trap area at the end of the data segment is all zero but counts. */
    return DOM_DATA_AT + d->data_size;
}

int dom_write(FILE *f, const ndl_domain *d)
{
    uint8_t header[DOM_HEADER_BYTES];

    dom_build_header(d, header);
    if (fwrite(header, 1, sizeof header, f) != sizeof header)
        return -1;

    /* The areas between are holes: seek over them. On a file system without holes the C
     * library fills them with zero bytes, which reads the same. */
    if (d->link_info != NULL && d->link_info_bytes > 0) {
        if (fseek(f, (long)DOM_LINK_AT, SEEK_SET) != 0)
            return -1;
        if (fwrite(d->link_info, 1, d->link_info_bytes, f) != d->link_info_bytes)
            return -1;
    }
    if (d->program_size > 0) {
        if (fseek(f, (long)DOM_PROGRAM_AT, SEEK_SET) != 0)
            return -1;
        if (fwrite(d->program, 1, d->program_size, f) != d->program_size)
            return -1;
    }
    if (d->data_size > 0) {
        if (fseek(f, (long)DOM_DATA_AT, SEEK_SET) != 0)
            return -1;
        if (fwrite(d->data, 1, d->data_size, f) != d->data_size)
            return -1;
    }
    return fflush(f) == 0 ? 0 : -1;
}
