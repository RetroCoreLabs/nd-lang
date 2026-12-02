/*
 * test_dom.c - the domain file writer (dom.c), checked against TRAP2.DOM, a domain the
 * real ND Linker B01 wrote (tests/ndlink/TRAP2.DOM, made by tools/oracle/planc500-oracle.sh
 * from tests/oracle/traps/TRAP2.PLNC).
 *
 * LM nnnn = ND Linker manual ND-860289-2 EN, line nnnn of its Markdown copy.
 */
#include <stdlib.h>

#include "ntest.h"
#include "packed.h"

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* What the loader hands the writer for TRAP2, as measured in the real domain: program
 * 757H bytes, data 8ACH bytes with the trap area at 4ACH, start at the first program
 * byte, a PLANC program. */
static void trap2_domain(ndl_domain *d, const uint8_t *program, const uint8_t *data)
{
    /* Every field not set below must be zero: the caller's struct lives on the stack, and
     * dom_write reads program_bytes, data_bytes, machine and os_id. */
    memset(d, 0, sizeof *d);
    d->program = program;
    d->program_size = 0x757;
    d->data = data;
    d->data_size = 0x8AC;
    d->start_address = 0x08000004u;
    d->trap_handler_address = 0x080004ACu;
    d->language_mask = 0x20000000u;
    d->msa_language = NRF_LANG_PLANC;
    d->segment = 1;
    d->link_info = NULL;
    d->link_info_size = 0;
    d->link_info_bytes = 0;
    d->undefined = 0; /* nothing waits: the domain is complete */
    d->undefined_data = 0;
}

/* The mask is worked out from the trap list of the manual (LM 7212-7260) and must come
 * out as the two words the real linker writes: TEMM2 = 0000001FH, TEMM1 = FFFFFA00H. */
static void trap_modification_mask(void)
{
    uint64_t m = dom_trap_modification_mask();
    CHECK_HEX(m >> 32, 0x0000001Fu);
    CHECK_HEX(m & 0xFFFFFFFFu, 0xFFFFFA00u);
}

/* Each field, at the byte the manual gives for it (octal in the manual, LM 8587-8772). */
static void header_fields(void)
{
    uint8_t h[DOM_HEADER_BYTES];
    ndl_domain d;
    const uint8_t *seg;

    trap2_domain(&d, NULL, NULL);
    dom_build_header(&d, h);

    CHECK_HEX(be32(h + 0), 0); /* 0000B LINKLOCK                    */
    CHECK_HEX(h[04], 'B');     /* 0004B VERSION                     */
    CHECK_HEX(h[05], 1);       /* 0005B REVISION                    */
    CHECK_HEX(h[06], 0xF0);    /* 0006B FLAGS: ND-500, SINTRAN III,
                                                    root domain, :DOM; trap block NOT
                                                    valid                             */
    CHECK_HEX(h[07], 0);       /* 0007B MACHINE: undefined          */
    CHECK_HEX(h[010], 0);      /* 0010B OSId: SINTRAN III           */
    CHECK_HEX(h[020], 0x40);   /* 0020B first privilege word 4000H  */
    CHECK_HEX(h[021], 0x00);
    CHECK_HEX(be32(h + 0310), 0x2000);       /* 0310B debug information starts    */
    CHECK_HEX(be32(h + 0314), 0);            /* 0314B ... and is empty            */
    CHECK_HEX(be32(h + 0320), 0x202000);     /* 0320B link information starts     */
    CHECK_HEX(be32(h + 0330), 0x08000004u);  /* 0330B start address               */
    CHECK_HEX(be32(h + 0334), 0xFFFFFFFFu);  /* 0334B restart address: none       */
    CHECK_HEX(be32(h + 0340), 0x080004ACu);  /* 0340B THA                         */
    CHECK_HEX(be32(h + 0344), 0);            /* 0344B MTE2                        */
    CHECK_HEX(be32(h + 0350), 0);            /* 0350B MTE1                        */
    CHECK_HEX(be32(h + 0354), 0);            /* 0354B OTE2                        */
    CHECK_HEX(be32(h + 0360), 0);            /* 0360B OTE1                        */
    CHECK_HEX(be32(h + 0364), 0);            /* 0364B CTE2                        */
    CHECK_HEX(be32(h + 0370), 0);            /* 0370B CTE1                        */
    CHECK_HEX(be32(h + 0374), 0x0000001Fu);  /* 0374B TEMM2                       */
    CHECK_HEX(be32(h + 0400), 0xFFFFFA00u);  /* 0400B TEMM1                       */
    CHECK_HEX(be32(h + 01110), 0x20000002u); /* 1110B language mask + MSA language */

    /* Segment 1: program part at 1214B, data part at 1250B (LM 9108). */
    seg = h + 01214;
    CHECK_HEX(be32(seg + 000), 0x402000);    /* 00B LB: where it is in the file   */
    CHECK_HEX(be32(seg + 004), 0x757);       /* 04B SZ                            */
    CHECK_HEX(be32(seg + 010), 0x10002000u); /* 10B ATT: program segment, used    */
    seg = h + 01250;
    CHECK_HEX(be32(seg + 000), 0x602000);
    CHECK_HEX(be32(seg + 004), 0x8AC);
    CHECK_HEX(be32(seg + 010), 0xE1002000u); /* write permit, parameter access,
                                                    swap on swap file, cache, used    */
    /* Segment 0 is not used: all zero (1124B to 1214B). */
    {
        unsigned i;
        unsigned nonzero = 0;
        for (i = 01124; i < 01214; i++)
        {
            nonzero += h[i] != 0;
        }
        CHECK_HEX(nonzero, 0);
    }
}

/* The whole header against the one the real linker wrote, byte for byte, except the four
 * bytes of the link information size, which the next case looks at. */
static void header_equals_real_trap2(void)
{
    uint8_t h[DOM_HEADER_BYTES];
    ndl_domain d;
    size_t len = 0;
    uint8_t *real = ntest_read_data("TRAP2.DOM", &len);
    unsigned i;
    unsigned different = 0;

    CHECK(real != NULL);
    if (real == NULL)
    {
        return;
    }
    CHECK(len >= DOM_HEADER_BYTES);
    trap2_domain(&d, NULL, NULL);
    dom_build_header(&d, h);
    for (i = 0; i < DOM_HEADER_BYTES; i++)
    {
        if (i >= DOM_OFF_LINK_SZ && i < DOM_OFF_LINK_SZ + 4)
        {
            continue;
        }
        if (h[i] != real[i])
        {
            if (different < 8)
            {
                printf("    header byte %XH is %02X, the real linker wrote %02X\n", i, h[i],
                       real[i]);
            }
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
    uint8_t h[DOM_HEADER_BYTES];
    uint8_t back[0xD7 + 18 + 4];
    ndl_domain d;
    size_t len = 0;
    uint8_t *real = ntest_read_data("TRAP2.DOM", &len);
    FILE *f;

    CHECK(real != NULL);
    if (real == NULL)
    {
        return;
    }
    CHECK(len > DOM_LINK_AT + sizeof back);
    trap2_domain(&d, NULL, NULL);
    d.link_info = real + DOM_LINK_AT;
    d.link_info_size = 0xD7;
    d.link_info_bytes = 0xD7 + 18;
    dom_build_header(&d, h);
    CHECK_HEX(be32(h + DOM_OFF_LINK_SZ), 0xD7);
    CHECK_HEX(be32(h + DOM_OFF_LINK_SZ), be32(real + DOM_OFF_LINK_SZ));
    CHECK_BYTES(h, real, DOM_HEADER_BYTES); /* now the whole header, no byte left out */

    /* A domain with no symbol has size 0 and nothing in the area. */
    trap2_domain(&d, NULL, NULL);
    dom_build_header(&d, h);
    CHECK_HEX(be32(h + DOM_OFF_LINK_SZ), 0);

    /* The file: the area lies at 202000H, with the bytes behind the list. */
    trap2_domain(&d, NULL, NULL);
    d.program_size = 0;
    d.data_size = 0;
    d.link_info = real + DOM_LINK_AT;
    d.link_info_size = 0xD7;
    d.link_info_bytes = 0xD7 + 18;
    f = tmpfile();
    CHECK(f != NULL);
    if (f != NULL)
    {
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
    FILE *f = tmpfile();
    uint8_t b[16];
    long size;

    CHECK(f != NULL);
    if (f == NULL)
    {
        return;
    }
    memset(program, 0xC3, sizeof program);
    memset(data, 0, sizeof data);
    data[4] = 0xD1;
    trap2_domain(&d, program, data);
    CHECK(dom_write(f, &d) == 0);

    CHECK(fseek(f, 0, SEEK_END) == 0);
    size = ftell(f);
    CHECK_HEX(size, 0x602000 + 0x8AC);
    CHECK_HEX(size, 6301868); /* the size of the real TRAP2.DOM */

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

/*
 * COMPRESS, against the real one. tests/ndlink/compress holds, for TRAP2, BE29 and PKR01,
 * the domain ND Linker B01 wrote at CLOSE on lane 2 (NAME.packed) and the same file after
 * the service program's COMPRESS (NAMEC.DOM); its LIST says how they were made. dom_compress
 * on the first must give the second, every byte and the length - the LINKLOCK included,
 * since it is the same file before and after.
 */
static void compress_real(const char *name)
{
    char file[64];
    size_t packed_len = 0;
    size_t sparse_len = 0;
    size_t real_len = 0;
    size_t len = 0;
    uint8_t *packed;
    uint8_t *sparse = NULL;
    uint8_t *real;
    uint8_t *ours = NULL;
    const char *why = NULL;

    snprintf(file, sizeof file, "compress/%s.packed", name);
    packed = ntest_read_data(file, &packed_len);
    snprintf(file, sizeof file, "compress/%sC.DOM", name);
    real = ntest_read_data(file, &real_len);
    CHECK(packed != NULL);
    CHECK(real != NULL);
    if (packed != NULL)
    {
        sparse = packed_expand(packed, packed_len, &sparse_len);
    }
    CHECK(sparse != NULL);
    if (sparse != NULL && real != NULL)
    {
        CHECK(dom_compress(sparse, sparse_len, &ours, &len, &why) == 0);
        if (why != NULL)
        {
            printf("    %s: %s\n", name, why);
        }
        if (ours != NULL)
        {
            size_t i;
            unsigned different = 0;
            CHECK_HEX(len, real_len);
            for (i = 0; i < len && i < real_len; i++)
            {
                if (ours[i] != real[i])
                {
                    if (different < 8)
                    {
                        printf("    %s: byte %XH is %02X, COMPRESS wrote %02X\n", name,
                               (unsigned)i, ours[i], real[i]);
                    }
                    different++;
                }
            }
            CHECK_HEX(different, 0);
        }
    }
    free(packed);
    free(sparse);
    free(real);
    free(ours);
}

static void compress_trap2(void)
{
    compress_real("TRAP2");
}

static void compress_be29(void)
{
    compress_real("BE29");
}

static void compress_pkr01(void)
{
    compress_real("PKR01");
}

/*
 * The rules of the compressed layout, on a domain made here: header 2 pages; debug and link
 * information at 1000H; the link list copied without what lies behind it, its ELINKs
 * rebased; each used segment part on the next 2048-byte page; the file ends on a page.
 */
static void compress_rules(void)
{
    static uint8_t program[0x801];
    static uint8_t data[0x10];
    /* Two link entries of 18 bytes + a 1-byte name; the first points at the second, the
     * second one past the list, in segment 1's address space at 202000H; then 4 bytes the
     * real linker leaves behind the list. */
    static const uint8_t link[] = {0x08, 0x20, 0x20, 0x13, 1, 0, 2, 0, 0, 0, 0, 1, 0, 0, 0,
                                   0,    0,    0,    'A',  0x08, 0x20, 0x20, 0x26, 1, 0, 2,
                                   0,    0,    0,    0,    2,    0,    0,    0,    0, 0, 0,
                                   'B',  0xEE, 0xEE, 0xEE, 0xEE};
    ndl_domain d;
    uint8_t *sparse = NULL;
    uint8_t *out = NULL;
    size_t sparse_len = 0;
    size_t len = 0;
    const char *why = NULL;

    trap2_domain(&d, program, data);
    program[0] = 0x11;
    program[0x800] = 0x22;
    data[0] = 0x33;
    d.program_size = sizeof program;
    d.data_size = sizeof data;
    d.link_info = link;
    d.link_info_bytes = sizeof link;
    d.link_info_size = sizeof link - 4;
    CHECK(dom_image(&d, &sparse, &sparse_len) == 0);
    CHECK_HEX(sparse_len, dom_file_size(&d));
    CHECK(dom_compress(sparse, sparse_len, &out, &len, &why) == 0);
    if (out != NULL)
    {
        const uint8_t *prog_part = out + DOM_OFF_SEGMENT_TABLE + DOM_SEGMENT_ENTRY;
        CHECK_HEX(be32(out + DOM_OFF_DEBUG_LB), 0x1000);
        CHECK_HEX(be32(out + DOM_OFF_DEBUG_SZ), 0);
        CHECK_HEX(be32(out + DOM_OFF_LINK_LB), 0x1000);
        CHECK_HEX(be32(out + DOM_OFF_LINK_SZ), sizeof link - 4);
        CHECK_HEX(be32(out + 0x1000), 0x1013);         /* first ELINK rebased */
        CHECK_HEX(be32(out + 0x1013), 0x1026);         /* second: one past the list */
        CHECK_HEX(be32(out + 0x1026), 0);              /* what lay behind: not copied */
        CHECK_HEX(be32(prog_part + DOM_SEG_LB), 0x1800);
        CHECK_HEX(be32(prog_part + DOM_SEG_SZ), 0x801);
        CHECK_HEX(out[0x1800], 0x11);
        CHECK_HEX(out[0x2000], 0x22);
        CHECK_HEX(be32(prog_part + DOM_SEGMENT_PART + DOM_SEG_LB), 0x2800); /* 2 pages on */
        CHECK_HEX(out[0x2800], 0x33);
        CHECK_HEX(len, 0x3000);
        /* The rest of the header is as before. */
        CHECK(memcmp(out, sparse, DOM_OFF_DEBUG_LB) == 0);
    }
    free(out);
    out = NULL;

    /* Not measured, so refused: debug information that is not empty. */
    if (sparse != NULL)
    {
        sparse[DOM_OFF_DEBUG_SZ + 3] = 1;
        CHECK(dom_compress(sparse, sparse_len, &out, &len, &why) != 0);
        CHECK(why != NULL);
        free(out);
        out = NULL;
    }
    free(sparse);
}

const ntest_case dom_cases[] = {
    {"COMPRESS: TRAP2 gives the real compressed file", compress_trap2},
    {"COMPRESS: BE29 gives the real compressed file", compress_be29},
    {"COMPRESS: PKR01 gives the real compressed file", compress_pkr01},
    {"COMPRESS: the layout rules", compress_rules},
    {"trap modification mask", trap_modification_mask},
    {"header fields", header_fields},
    {"header equals the real TRAP2.DOM", header_equals_real_trap2},
    {"link information size equals the real TRAP2.DOM", link_information_size_equals_real_trap2},
    {"file layout", file_layout},
    {NULL, NULL}};
