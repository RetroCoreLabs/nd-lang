/*
 * dom.c - writing a domain file. See dom.h for the layout and where each number is from.
 */
#include "dom.h"
#include "linkinfo.h"

#include <stdlib.h>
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
    uint64_t mask = (uint64_t)1 << (unsigned)DOM_TRAP_OVERFLOW; /* trap 9, enum dom_trap */
    unsigned n;
    for (n = (unsigned)DOM_TRAP_FIRST_IGNORABLE; n <= (unsigned)DOM_TRAP_LAST_NON_IGNORABLE; n++)
    {
        mask |= (uint64_t)1 << n;
    }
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

/* The file header part of the domain header (dom_build_header, "File header"). */
static void put_file_header(const ndl_domain *d, uint8_t *header)
{
    put32(header + DOM_OFF_LINKLOCK, DOM_LINKLOCK);
    header[DOM_OFF_VERSION] = DOM_VERSION_B01;
    header[DOM_OFF_REVISION] = DOM_REVISION_B01;
    /* FLAGS: a :DOM file, a root domain, for SINTRAN III, for the ND-500.
     *
     * "TrapBlock is valid" is NOT set. Measured: B01 writes F0H, not F8H, when the load
     * session had no SET-TRAP-CONDITION, although it fills in THA and TEMM. That fits the
     * manual: only SET-TRAP-CONDITION "sets up a valid trap block" (LM 1530); the area
     * that CLOSE allocates on its own (LM 7206) does not make the block valid. The PLANC
     * auto job has no SET-TRAP-CONDITION, so PLANC domains have no valid trap block.
     *
     * MACHINE and OSID are the first non-zero 4th and 5th numeric bytes of the BEG groups
     * loaded (link.c, "THE 4TH AND 5TH BYTE OF BEG"); 0, "undefined" (LM 8968), when no
     * module names one, as no PLANC module does. */
    header[DOM_OFF_FLAGS] = (uint8_t)(DOM_FLAG_ND500 | DOM_FLAG_SINTRAN_III | DOM_FLAG_ROOT_DOMAIN |
                                      DOM_FLAG_IS_DOMAIN);
    header[DOM_OFF_MACHINE] = d->machine;
    header[DOM_OFF_OSID] = d->os_id; /* 0 - 9: "ND-OS (SINTRAN-III)" (LM 9011) */
    put16(header + DOM_OFF_PRIVILEGES, DOM_PRIVILEGES_WORD0_B01);
}

/* The common part of the domain header (dom_build_header, "Common part"). */
static void put_common_part(const ndl_domain *d, uint8_t *header)
{
    uint64_t temm = dom_trap_modification_mask();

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
}

/* The segment table of the domain header (dom_build_header, "Segment table"). */
static void put_segment_table(const ndl_domain *d, uint8_t *header)
{
    /* Entry n describes logical segment n: program part, then data part (LM 9103-9122). */
    uint8_t *seg = header + DOM_OFF_SEGMENT_TABLE + d->segment * DOM_SEGMENT_ENTRY;
    /*
     * "INSUFFICIENTLY LOADED"
     *
     * Rule: when the domain was closed with places that still wait for a symbol, bit 16
     *   of the attributes ("Insuff loaded segment", LM 8730-8766) is set in the PROGRAM
     *   part if a reference to a program symbol waits (REF), and in the DATA part if a
     *   reference to a data symbol waits (DRF). Where the waiting place itself lies does
     *   not count.
     * Why: that is how ND Linker B01 marks it. Its routine at B0008888H puts one bit per
     *   part (28 bytes each, two per segment) out of a bit map of 64 bits into bit 16 of
     *   the attributes ("W2 PUTBI R.8,16"). The map is filled by the routine that counts
     *   the undefined entries (B001D5ADH), for every entry with UDEF: the segment number
     *   is taken from the entry's value - the address of the waiting place - ("W2 := R.8,
     *   W SHL R2,-27, AND 1FH" at 1D605), and the bit is 2 * segment for a reference to a
     *   program symbol and 2 * segment + 1 for one to a data symbol ("BY3 := R.7, AND 4"
     *   at 1D60F, "BI SET1" at 1D61B and 1D623). So the SEGMENT is the one the place lies
     *   in, and the PART is picked by the kind of symbol, not by the area of the place.
     * Evidence (attributes of the program part at 294H and of the data part at 2B0H; all
     *   waiting places lie in the program part in every one of them):
     *     LK02   REF and DRF wait            10012000H  E1012000H   tests/ndlink/order
     *     LK03   REF and DRF wait            10012000H  E1012000H   tests/ndlink/order
     *     T1404  REF NOBODY, DRF NOWHERE     10012000H  E1012000H   oracle-out
     *     T1311  one DRF (with no name)      10002000H  E1012000H   oracle-out
     *     U1     one REF (with no name)      10012000H  E1002000H   hand-made
     *     U2,U3  two REFs                    10012000H  E1002000H   hand-made
     *   docs/ndlink/measurements.md section 13.
     * Limit: one segment. A reference out of an nd500-as object that does not say its
     *   kind counts as one to a program symbol (BUGS.md N18).
     */
    {
        uint32_t program_waits = d->undefined > d->undefined_data ? DOM_ATT_INSUFF_LOADED : 0;
        uint32_t data_waits = d->undefined_data != 0 ? DOM_ATT_INSUFF_LOADED : 0;
        /* A program segment with size 0 was never loaded upon: not "used" (link.c,
         * "A PROGRAM SEGMENT THAT WAS NEVER LOADED UPON"). */
        put_segment_part(seg, DOM_PROGRAM_AT, d->program_size,
                         (d->program_size != 0 ? DOM_ATT_PROGRAM_DEFAULT
                                               : DOM_ATT_PROGRAM_DEFAULT & ~DOM_ATT_SEGMENT_USED) |
                             program_waits);
        put_segment_part(seg + DOM_SEGMENT_PART, DOM_DATA_AT, d->data_size,
                         DOM_ATT_DATA_DEFAULT | data_waits);
    }
}

void dom_build_header(const ndl_domain *d, uint8_t *header)
{
    /* Everything not set below is zero: no mother and no child domains (LM 8617-8624), no
     * indirect segments (LM 8698-8707), an empty name pool with FREIND 0, priority 0,
     * machine and operating system 0. Measured: the 74 real headers differ from each other
     * only in the fields this function takes from `d`, and in the size of the link
     * information. */
    memset(header, 0, DOM_HEADER_BYTES);

    put_file_header(d, header);
    put_common_part(d, header);

    /* ---- Language ---- */
    /* Bits 31 down to 22: one per source language loaded. Bits 7 to 0: the language of
     * the main start address (LM 9040-9055). Measured: 20000002H for a PLANC program, and
     * A0000002H for one that also pulled an assembly module out of the library. */
    put32(header + DOM_OFF_LANGUAGE_MSAL,
          d->language_mask | ((d->msa_language & DOM_LANG_MSA_MASK) << DOM_LANG_MSA_SHIFT));

    put_segment_table(d, header);
}

uint32_t dom_file_size(const ndl_domain *d)
{
    /* Measured: TRAP2.DOM is 6301868 bytes = 602000H + 8ACH, its data segment size. The
     * trap area at the end of the data segment is all zero but counts. */
    return DOM_DATA_AT + (d->data_bytes > d->data_size ? d->data_bytes : d->data_size);
}

int dom_write(FILE *f, const ndl_domain *d)
{
    uint8_t header[DOM_HEADER_BYTES];
    uint32_t pbytes;
    uint32_t dbytes;

    dom_build_header(d, header);
    if (fwrite(header, 1, sizeof header, f) != sizeof header)
    {
        return -1;
    }

    /* The areas between are holes: seek over them. On a file system without holes the C
     * library fills them with zero bytes, which reads the same. */
    if (d->link_info != NULL && d->link_info_bytes > 0)
    {
        if (fseek(f, (long)DOM_LINK_AT, SEEK_SET) != 0)
        {
            return -1;
        }
        if (fwrite(d->link_info, 1, d->link_info_bytes, f) != d->link_info_bytes)
        {
            return -1;
        }
    }
    /* The bytes above the load address are in the file too (BUGS.md N12). */
    pbytes = d->program_bytes > d->program_size ? d->program_bytes : d->program_size;
    dbytes = d->data_bytes > d->data_size ? d->data_bytes : d->data_size;
    if (pbytes > 0)
    {
        if (fseek(f, (long)DOM_PROGRAM_AT, SEEK_SET) != 0)
        {
            return -1;
        }
        if (fwrite(d->program, 1, pbytes, f) != pbytes)
        {
            return -1;
        }
    }
    if (dbytes > 0)
    {
        if (fseek(f, (long)DOM_DATA_AT, SEEK_SET) != 0)
        {
            return -1;
        }
        if (fwrite(d->data, 1, dbytes, f) != dbytes)
        {
            return -1;
        }
    }
    return fflush(f) == 0 ? 0 : -1;
}

int dom_image(const ndl_domain *d, uint8_t **out, size_t *len)
{
    size_t size = dom_file_size(d);
    uint32_t pbytes = d->program_bytes > d->program_size ? d->program_bytes : d->program_size;
    uint32_t dbytes = d->data_bytes > d->data_size ? d->data_bytes : d->data_size;
    uint8_t *b = (uint8_t *)calloc(size, 1);
    if (b == NULL)
    {
        return -1;
    }
    /* The same places dom_write() writes to; the holes are the zeros of calloc. */
    dom_build_header(d, b);
    if (d->link_info != NULL && d->link_info_bytes > 0)
    {
        memcpy(b + DOM_LINK_AT, d->link_info, d->link_info_bytes);
    }
    if (pbytes > 0)
    {
        memcpy(b + DOM_PROGRAM_AT, d->program, pbytes);
    }
    if (dbytes > 0)
    {
        memcpy(b + DOM_DATA_AT, d->data, dbytes);
    }
    *out = b;
    *len = size;
    return 0;
}

static uint32_t get32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* The place after `size` bytes from `at`, rounded up to the next 2048-byte page. */
static uint32_t next_page(uint32_t at, uint32_t size)
{
    return at + (size + DOM_COMPRESS_PAGE_BYTES - 1u) / DOM_COMPRESS_PAGE_BYTES *
                    DOM_COMPRESS_PAGE_BYTES;
}

/* The bits of an address in the real linker's address space that give the offset in the
 * segment (the segment number is in the top 5 bits; NDL_OFFSET_BITS = 27). */
#define DOM_ADDRESS_OFFSET_MASK 0x07FFFFFFu

int dom_compress(const uint8_t *in, size_t in_len, uint8_t **out, size_t *out_len,
                 const char **why)
{
    uint32_t link_lb;
    uint32_t link_sz;
    uint32_t at;
    uint32_t off;
    uint8_t *b;
    unsigned seg;
    unsigned part;

    *why = NULL;
    if (in_len < DOM_HEADER_BYTES)
    {
        *why = "the file is shorter than a domain header";
        return -1;
    }
    if (get32(in + DOM_OFF_DEBUG_SZ) != 0)
    {
        *why = "the debug information is not empty; COMPRESS of debug information was not measured";
        return -1;
    }
    link_lb = get32(in + DOM_OFF_LINK_LB);
    link_sz = get32(in + DOM_OFF_LINK_SZ);
    if ((size_t)link_lb + link_sz > in_len)
    {
        *why = "the link information lies outside the file";
        return -1;
    }

    /* The longest the output can be: the header and every area, each a page longer. */
    b = (uint8_t *)calloc(in_len + DOM_HEADER_BYTES + 2u * DOM_SEGMENTS * DOM_COMPRESS_PAGE_BYTES +
                              DOM_COMPRESS_PAGE_BYTES,
                          1);
    if (b == NULL)
    {
        *why = "no memory";
        return -1;
    }
    memcpy(b, in, DOM_HEADER_BYTES);

    /* Debug information: size 0, at the first byte after the header (DEBUG_LB 1000H). */
    at = DOM_HEADER_BYTES;
    put32(b + DOM_OFF_DEBUG_LB, at);

    /* Link information: the list only, its ELINKs rebased to the new place. An empty one
     * (size 0) takes no page: measured on TRAP2N, COMPRESS with link information left out
     * gave LINK_LB 1000H, LINK_SZ 0 and the program part at 1000H. */
    put32(b + DOM_OFF_LINK_LB, at);
    memcpy(b + at, in + link_lb, link_sz);
    for (off = 0; off + LIT_ENTRY_HEAD <= link_sz;
         off += LIT_ENTRY_HEAD + in[link_lb + off + LIT_OFF_SL])
    {
        uint32_t elink = get32(in + link_lb + off);
        if (elink != 0)
        {
            uint32_t to = (elink & DOM_ADDRESS_OFFSET_MASK) - (link_lb & DOM_ADDRESS_OFFSET_MASK);
            if ((elink & DOM_ADDRESS_OFFSET_MASK) < link_lb || to > link_sz)
            {
                free(b);
                *why = "an entry of the link information points outside the list";
                return -1;
            }
            put32(b + at + off, at + to);
        }
    }
    at = next_page(at, link_sz);

    /* The segments, program part before data part, in segment order. */
    for (seg = 0; seg < DOM_SEGMENTS; seg++)
    {
        for (part = 0; part < 2u; part++)
        {
            uint32_t entry = DOM_OFF_SEGMENT_TABLE + seg * DOM_SEGMENT_ENTRY + part * DOM_SEGMENT_PART;
            uint32_t lb = get32(in + entry + DOM_SEG_LB);
            uint32_t sz = get32(in + entry + DOM_SEG_SZ);
            if ((get32(in + entry + DOM_SEG_ATT) & DOM_ATT_SEGMENT_USED) == 0)
            {
                continue;
            }
            if (sz == 0)
            {
                free(b);
                *why = "a used segment part has size 0; COMPRESS of that was not measured";
                return -1;
            }
            if ((size_t)lb + sz > in_len)
            {
                free(b);
                *why = "a segment lies outside the file";
                return -1;
            }
            put32(b + entry + DOM_SEG_LB, at);
            memcpy(b + at, in + lb, sz);
            at = next_page(at, sz);
        }
    }
    *out = b;
    *out_len = at;
    return 0;
}
