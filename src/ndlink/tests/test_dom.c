/*
 * test_dom.c - the domain file writer (dom.c), checked against TRAP2.DOM, a domain the
 * real ND Linker B01 wrote (tests/ndlink/TRAP2.DOM, made by tools/oracle/planc500-oracle.sh
 * from tests/oracle/traps/TRAP2.PLNC).
 *
 * LM nnnn = ND Linker manual ND-860289-2 EN, line nnnn of its Markdown copy.
 */
#include <stdlib.h>

#include "ntest.h"

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* What the loader hands the writer for TRAP2, as measured in the real domain: program
 * 757H bytes, data 8ACH bytes with the trap area at 4ACH, start at the first program
 * byte, a PLANC program. */
static void trap2_domain(ndl_domain *d, const uint8_t *program, const uint8_t *data)
{
    d->program              = program;
    d->program_size         = 0x757;
    d->data                 = data;
    d->data_size            = 0x8AC;
    d->start_address        = 0x08000004ul;
    d->trap_handler_address = 0x080004ACul;
    d->language_mask        = 0x20000000ul;
    d->msa_language         = NRF_LANG_PLANC;
    d->segment              = 1;
    d->link_info            = NULL;
    d->link_info_size       = 0;
    d->link_info_bytes      = 0;
    d->undefined            = 0;    /* nothing waits: the domain is complete */
    d->undefined_data       = 0;
}

/* The mask is worked out from the trap list of the manual (LM 7212-7260) and must come
 * out as the two words the real linker writes: TEMM2 = 0000001FH, TEMM1 = FFFFFA00H. */
static void trap_modification_mask(void)
{
    uint64_t m = dom_trap_modification_mask();
    CHECK_HEX((unsigned long)(m >> 32), 0x0000001Ful);
    CHECK_HEX((unsigned long)(m & 0xFFFFFFFFul), 0xFFFFFA00ul);
}

/* Each field, at the byte the manual gives for it (octal in the manual, LM 8587-8772). */
static void header_fields(void)
{
    uint8_t    h[DOM_HEADER_BYTES];
    ndl_domain d;
    const uint8_t *seg;

    trap2_domain(&d, NULL, NULL);
    dom_build_header(&d, h);

    CHECK_HEX(be32(h + 0), 0);                   /* 0000B LINKLOCK                    */
    CHECK_HEX(h[04], 'B');                       /* 0004B VERSION                     */
    CHECK_HEX(h[05], 1);                         /* 0005B REVISION                    */
    CHECK_HEX(h[06], 0xF0);                      /* 0006B FLAGS: ND-500, SINTRAN III,
                                                    root domain, :DOM; trap block NOT
                                                    valid                             */
    CHECK_HEX(h[07], 0);                         /* 0007B MACHINE: undefined          */
    CHECK_HEX(h[010], 0);                        /* 0010B OSId: SINTRAN III           */
    CHECK_HEX(h[020], 0x40);                     /* 0020B first privilege word 4000H  */
    CHECK_HEX(h[021], 0x00);
    CHECK_HEX(be32(h + 0310), 0x2000);           /* 0310B debug information starts    */
    CHECK_HEX(be32(h + 0314), 0);                /* 0314B ... and is empty            */
    CHECK_HEX(be32(h + 0320), 0x202000);         /* 0320B link information starts     */
    CHECK_HEX(be32(h + 0330), 0x08000004ul);     /* 0330B start address               */
    CHECK_HEX(be32(h + 0334), 0xFFFFFFFFul);     /* 0334B restart address: none       */
    CHECK_HEX(be32(h + 0340), 0x080004ACul);     /* 0340B THA                         */
    CHECK_HEX(be32(h + 0344), 0);                /* 0344B MTE2                        */
    CHECK_HEX(be32(h + 0350), 0);                /* 0350B MTE1                        */
    CHECK_HEX(be32(h + 0354), 0);                /* 0354B OTE2                        */
    CHECK_HEX(be32(h + 0360), 0);                /* 0360B OTE1                        */
    CHECK_HEX(be32(h + 0364), 0);                /* 0364B CTE2                        */
    CHECK_HEX(be32(h + 0370), 0);                /* 0370B CTE1                        */
    CHECK_HEX(be32(h + 0374), 0x0000001Ful);     /* 0374B TEMM2                       */
    CHECK_HEX(be32(h + 0400), 0xFFFFFA00ul);     /* 0400B TEMM1                       */
    CHECK_HEX(be32(h + 01110), 0x20000002ul);    /* 1110B language mask + MSA language */

    /* Segment 1: program part at 1214B, data part at 1250B (LM 9108). */
    seg = h + 01214;
    CHECK_HEX(be32(seg + 000), 0x402000);        /* 00B LB: where it is in the file   */
    CHECK_HEX(be32(seg + 004), 0x757);           /* 04B SZ                            */
    CHECK_HEX(be32(seg + 010), 0x10002000ul);    /* 10B ATT: program segment, used    */
    seg = h + 01250;
    CHECK_HEX(be32(seg + 000), 0x602000);
    CHECK_HEX(be32(seg + 004), 0x8AC);
    CHECK_HEX(be32(seg + 010), 0xE1002000ul);    /* write permit, parameter access,
                                                    swap on swap file, cache, used    */
    /* Segment 0 is not used: all zero (1124B to 1214B). */
    {
        unsigned i, nonzero = 0;
        for (i = 01124; i < 01214; i++)
            nonzero += h[i] != 0;
        CHECK_HEX(nonzero, 0);
    }
}

/* The whole header against the one the real linker wrote, byte for byte, except the four
 * bytes of the link information size, which the next case looks at. */
static void header_equals_real_trap2(void)
{
    uint8_t    h[DOM_HEADER_BYTES];
    ndl_domain d;
    size_t     len = 0;
    uint8_t   *real = ntest_read_data("TRAP2.DOM", &len);
    unsigned   i, different = 0;

    CHECK(real != NULL);
    if (real == NULL)
        return;
    CHECK(len >= DOM_HEADER_BYTES);
    trap2_domain(&d, NULL, NULL);
    dom_build_header(&d, h);
    for (i = 0; i < DOM_HEADER_BYTES; i++) {
        if (i >= DOM_OFF_LINK_SZ && i < DOM_OFF_LINK_SZ + 4)
            continue;
        if (h[i] != real[i]) {
            if (different < 8)
                printf("    header byte %XH is %02X, the real linker wrote %02X\n",
                       i, h[i], real[i]);
            different++;
        }
    }
    CHECK_HEX(different, 0);
    /* The real file is as long as the data area start plus the data segment. */
    CHECK_HEX(len, dom_file_size(&d));
    free(real);
}

/*
 * The size of the link information in the header (D4H) and the area in the file.
 *
 * The real linker writes the symbols of the domain into the link information area and the
 * size of the list into the header: D7H bytes for TRAP2. The writer takes the area and its
 * size from the domain it is given - here the first 215 bytes of the real area, which is
 * the list, and 18 bytes more, as the real linker leaves bytes behind the list that the
 * size does not count (linkinfo.h). The header then has D7H, and the file has all 233
 * bytes at 202000H. (That the LOADER makes this area for TRAP2 needs the PLANC library:
 * the oracle cases. Without a library: the cases of test_linkinfo.c.)
 * This was the case of BUGS.md "ndlink N14" while the area was not written.
 */
static void link_information_size_equals_real_trap2(void)
{
    uint8_t    h[DOM_HEADER_BYTES];
    uint8_t    back[0xD7 + 18 + 4];
    ndl_domain d;
    size_t     len = 0;
    uint8_t   *real = ntest_read_data("TRAP2.DOM", &len);
    FILE      *f;

    CHECK(real != NULL);
    if (real == NULL)
        return;
    CHECK(len > DOM_LINK_AT + sizeof back);
    trap2_domain(&d, NULL, NULL);
    d.link_info       = real + DOM_LINK_AT;
    d.link_info_size  = 0xD7;
    d.link_info_bytes = 0xD7 + 18;
    dom_build_header(&d, h);
    CHECK_HEX(be32(h + DOM_OFF_LINK_SZ), 0xD7);
    CHECK_HEX(be32(h + DOM_OFF_LINK_SZ), be32(real + DOM_OFF_LINK_SZ));
    CHECK_BYTES(h, real, DOM_HEADER_BYTES);     /* now the whole header, no byte left out */

    /* A domain with no symbol has size 0 and nothing in the area. */
    trap2_domain(&d, NULL, NULL);
    dom_build_header(&d, h);
    CHECK_HEX(be32(h + DOM_OFF_LINK_SZ), 0);

    /* The file: the area lies at 202000H, with the bytes behind the list. */
    trap2_domain(&d, NULL, NULL);
    d.program_size    = 0;
    d.data_size       = 0;
    d.link_info       = real + DOM_LINK_AT;
    d.link_info_size  = 0xD7;
    d.link_info_bytes = 0xD7 + 18;
    f = tmpfile();
    CHECK(f != NULL);
    if (f != NULL) {
        CHECK(dom_write(f, &d) == 0);
        CHECK(fseek(f, (long)DOM_LINK_AT, SEEK_SET) == 0);
        memset(back, 0xEE, sizeof back);
        CHECK(fread(back, 1, 0xD7 + 18, f) == 0xD7 + 18);
        CHECK_BYTES(back, real + DOM_LINK_AT, 0xD7 + 18);
        fclose(f);
    }
    free(real);
}

/* The file: header, then the program at 402000H and the data at 602000H, holes between,
 * and it ends with the last data byte (measured, dom.h). */
static void file_layout(void)
{
    static uint8_t program[0x757];
    static uint8_t data[0x8AC];
    ndl_domain d;
    FILE      *f = tmpfile();
    uint8_t    b[16];
    long       size;

    CHECK(f != NULL);
    if (f == NULL)
        return;
    memset(program, 0xC3, sizeof program);
    memset(data, 0, sizeof data);
    data[4] = 0xD1;
    trap2_domain(&d, program, data);
    CHECK(dom_write(f, &d) == 0);

    CHECK(fseek(f, 0, SEEK_END) == 0);
    size = ftell(f);
    CHECK_HEX(size, 0x602000 + 0x8AC);
    CHECK_HEX(size, 6301868);                    /* the size of the real TRAP2.DOM */

    /* A hole reads as zero. */
    CHECK(fseek(f, 0x2000, SEEK_SET) == 0);
    CHECK(fread(b, 1, 16, f) == 16);
    CHECK_HEX(b[0] | b[1] | b[15], 0);
    CHECK(fseek(f, DOM_PROGRAM_AT - 1, SEEK_SET) == 0);
    CHECK(fread(b, 1, 2, f) == 2);
    CHECK_HEX(b[0], 0x00);
    CHECK_HEX(b[1], 0xC3);
    CHECK(fseek(f, DOM_PROGRAM_AT + 0x756, SEEK_SET) == 0);
    CHECK(fread(b, 1, 2, f) == 2);
    CHECK_HEX(b[0], 0xC3);
    CHECK_HEX(b[1], 0x00);
    CHECK(fseek(f, DOM_DATA_AT + 4, SEEK_SET) == 0);
    CHECK(fread(b, 1, 1, f) == 1);
    CHECK_HEX(b[0], 0xD1);
    fclose(f);
}

const ntest_case dom_cases[] = {
    { "trap modification mask", trap_modification_mask },
    { "header fields", header_fields },
    { "header equals the real TRAP2.DOM", header_equals_real_trap2 },
    { "link information size equals the real TRAP2.DOM",
      link_information_size_equals_real_trap2 },
    { "file layout", file_layout },
    { NULL, NULL }
};
