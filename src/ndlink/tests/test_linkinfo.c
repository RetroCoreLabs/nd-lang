/*
 * test_linkinfo.c - the link information area against bytes ND Linker B01 wrote.
 *
 * Every expected area in this file was written by the real linker under the nd500x
 * emulator from a hand-made NRF file; the bytes are in linkinfo_real.inc, copied out of the
 * domain files by a script. Which file was loaded, the linker's commands, and what each
 * measurement shows: docs/ndlink/link-information-format.md, section 8.
 *
 * Two kinds of case:
 *
 *   table cases   call the routines of linkinfo.c in the order the groups of the file
 *                 stand in, and compare the area with the real one. They can also do what
 *                 ndlink as a whole refuses: a domain closed with undefined references
 *                 (BUGS.md A11) - the real linker writes those entries, and this is where
 *                 the bytes of an undefined entry are checked.
 *   link cases    load the NRF file with the whole loader and compare the area and the
 *                 size in the domain header.
 *
 * In both, the comparison goes over the WHOLE area the real linker wrote, that is the list
 * AND the bytes it leaves behind the list.
 */
#include <stdlib.h>

#include "linkinfo.h"
#include "ntest.h"

#include "linkinfo_real.inc"

/* Addresses of the real linker's own address space under nd500x (linkinfo.h, link.h). */
#define AREA_ADDRESS (((uint32_t)NDL_ND500X_FILE_SEGMENT << NDL_OFFSET_BITS) | NDL_LINK_AREA_AT)

/* Program and data addresses in segment 1, as the groups of the test files give them. */
#define A(offset) (((uint32_t)NDL_DEFAULT_SEGMENT << NDL_OFFSET_BITS) | (uint32_t)(offset))

#define PLANC NRF_LANG_PLANC

static const uint8_t *N(const char *s)
{
    return (const uint8_t *)s;
}

/* Build the area from `t` and compare it with the `want_len` bytes the real linker wrote
 * and with the size it put in the header. */
static void check_area(const lit_table *t, const uint8_t *want, size_t want_len, uint32_t want_size)
{
    uint8_t *bytes = NULL;
    uint32_t nbytes = 0;
    uint32_t size = 0;
    size_t i;

    CHECK(lit_build(t, AREA_ADDRESS, NDL_LINK_AREA_SPACE, &bytes, &nbytes, &size) == 0);
    CHECK_HEX(size, want_size);
    CHECK(bytes != NULL);
    if (bytes != NULL)
    {
        /* What ndlink writes is at least as long as the real bytes that are not zero,
         * and has nothing but zero after them. */
        CHECK(nbytes >= want_len);
        if (nbytes >= want_len)
        {
            CHECK_BYTES(bytes, want, want_len);
            for (i = want_len; i < nbytes; i++)
            {
                if (bytes[i] != 0)
                {
                    CHECK_HEX(bytes[i], 0);
                    break;
                }
            }
        }
    }
    free(bytes);
}

/* The list has the chains in order 0 to 127: the exclusive-or of the name, modulo 128. */
static void chains_in_order(void)
{
    lit_table *t = lit_create(LIT_ND500X_TABLE_SEGMENT);
    uint8_t *bytes = NULL;
    uint32_t nbytes = 0;
    uint32_t size = 0;

    CHECK(t != NULL);
    if (t == NULL)
    {
        return;
    }
    /* "A>" is 41H xor 3EH = 7FH, the last chain; "BA" and "AB" are both 03H; "ZZ" is 0.
     * A byte with the top bit set counts modulo 128: C1H 41H is 80H -> chain 0. */
    CHECK(lit_define(t, N("A>"), 2, 0, A(4), PLANC, 0) == 0);
    CHECK(lit_define(t, N("BA"), 2, 0, A(9), PLANC, 0) == 0);
    CHECK(lit_define(t, N("AB"), 2, 0, A(8), PLANC, 0) == 0);
    CHECK(lit_define(t, N("ZZ"), 2, 0, A(7), PLANC, 0) == 0);
    CHECK(lit_define(t,
                     N("\xC1"
                       "A"),
                     2, 0, A(6), PLANC, 0) == 0);
    CHECK(lit_build(t, AREA_ADDRESS, NDL_LINK_AREA_SPACE, &bytes, &nbytes, &size) == 0);
    CHECK_HEX(size, 5 * 20 + 4);
    if (bytes != NULL && size == 5 * 20 + 4)
    {
        /* chain 0 by value: C1H "A" (6) then ZZ (7); chain 3 by value: AB (8), BA (9) */
        CHECK_BYTES(bytes + 0 * 20 + LIT_OFF_NAME,
                    "\xC1"
                    "A",
                    2);
        CHECK_BYTES(bytes + 1 * 20 + LIT_OFF_NAME, "ZZ", 2);
        CHECK_BYTES(bytes + 2 * 20 + LIT_OFF_NAME, "AB", 2);
        CHECK_BYTES(bytes + 3 * 20 + LIT_OFF_NAME, "BA", 2);
        CHECK_BYTES(bytes + 4 * 20 + LIT_OFF_NAME, "A>", 2);
        /* each ELINK is the address of the next entry in the linker's address space */
        CHECK_HEX(((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
                      ((uint32_t)bytes[2] << 8) | bytes[3],
                  0x18202014ul);
        CHECK_HEX(bytes[100] | bytes[101] | bytes[102] | bytes[103], 0);
    }
    free(bytes);
    lit_destroy(t);
}

/* No symbol: nothing is written and the size is 0 (the real GEN04.DOM: size 0 at D4H and
 * the area all zero). */
static void empty_table(void)
{
    lit_table *t = lit_create(LIT_ND500X_TABLE_SEGMENT);
    uint8_t *bytes = (uint8_t *)1;
    uint32_t nbytes = 1;
    uint32_t size = 1;

    CHECK(t != NULL);
    if (t == NULL)
    {
        return;
    }
    CHECK(lit_build(t, AREA_ADDRESS, NDL_LINK_AREA_SPACE, &bytes, &nbytes, &size) == 0);
    CHECK(bytes == NULL);
    CHECK_HEX(nbytes, 0);
    CHECK_HEX(size, 0);
    lit_destroy(t);
}

/*
 * Measurement S2 - a definition entry and an undefined entry, and blocks used again.
 *
 *   DEF A>, REF BB, REF CC, REF BB, DEF BB, DRF DD, (data mode) DDF DD, REF EE
 *
 * BB gets the block of its own second reference (12H at 05B), DD the block of BB's first
 * (16H, flags 06H); CC and EE stay undefined (flags 01H, VAL = the place).
 */
static void table_s2(void)
{
    lit_table *t = lit_create(LIT_ND500X_TABLE_SEGMENT);
    CHECK(t != NULL);
    if (t == NULL)
    {
        return;
    }
    CHECK(lit_define(t, N("A>"), 2, 0, A(0x04), PLANC, 0) == 0);
    CHECK(lit_reference(t, N("BB"), 2, 0, A(0x05), 0, PLANC) == 0);
    CHECK(lit_reference(t, N("CC"), 2, 0, A(0x09), 0, PLANC) == 0);
    CHECK(lit_reference(t, N("BB"), 2, 0, A(0x0D), 0, PLANC) == 0);
    CHECK_HEX(lit_lookup(t, N("BB"), 2, 0), 2);
    CHECK(lit_define(t, N("BB"), 2, 0, A(0x11), PLANC, 0) == 0);
    CHECK_HEX(lit_lookup(t, N("BB"), 2, 0), 1);
    CHECK(lit_reference(t, N("DD"), 2, 1, A(0x12), 0, PLANC) == 0);
    CHECK(lit_define(t, N("DD"), 2, 1, A(0x05), PLANC, 0) == 0);
    CHECK(lit_reference(t, N("EE"), 2, 0, A(0x16), 0, PLANC) == 0);
    /* Five blocks of 20 bytes were taken from the end of the table; three were used a
     * second time. */
    CHECK_HEX(lit_next_address(t), 0x10000004ul + 5 * 20);
    check_area(t, real_s2_area, sizeof real_s2_area, REAL_S2_SIZE);
    lit_destroy(t);
}

/*
 * Measurement S3 - a reference to a symbol that is defined makes no entry, and of two
 * entries with one value the later one comes first.
 *
 *   DEF A>, DEF AA, REF AA, REF QQ, DEF RR, SLA RR, REF TT
 *
 * AA keeps 02H at 05B. TT (a place at 0DH, made last) stands in front of RR (value 0DH).
 */
static void table_s3(void)
{
    lit_table *t = lit_create(LIT_ND500X_TABLE_SEGMENT);
    CHECK(t != NULL);
    if (t == NULL)
    {
        return;
    }
    CHECK(lit_define(t, N("A>"), 2, 0, A(0x04), PLANC, 0) == 0);
    CHECK(lit_define(t, N("AA"), 2, 0, A(0x05), PLANC, 0) == 0);
    /* REF AA: defined, so the loader does not come here */
    CHECK(lit_reference(t, N("QQ"), 2, 0, A(0x09), 0, PLANC) == 0);
    CHECK(lit_define(t, N("RR"), 2, 0, A(0x0D), PLANC, 0) == 0);
    CHECK(lit_reference(t, N("TT"), 2, 0, A(0x0D), 0, PLANC) == 0);
    check_area(t, real_s3_area, sizeof real_s3_area, REAL_S3_SIZE);
    lit_destroy(t);
}

/* What lit_end_module() reported. */
static unsigned gone_count;
static uint8_t gone_first[2];
static void gone(void *ctx, const uint8_t *name, unsigned len, int data_symbol)
{
    (void)ctx;
    (void)data_symbol;
    if (gone_count == 0 && len == 2)
    {
        memcpy(gone_first, name, 2);
    }
    gone_count++;
}

/*
 * Measurement S4 - the flag byte of an undefined entry, RMV, and names that live for one
 * module.
 *
 *   module 1:  DEF A>
 *              (data mode) REF RD                    flags 03H: UDEF, DREF
 *              (program mode) DRF DP                 flags 05H: UDEF, DSYM
 *              (data mode) DRF DQ                    flags 07H
 *              (free mode over the data area) REF FF flags 03H
 *              (program mode) DEF RM, RMV RM         RM is gone
 *              (data mode) DDF RN, (program mode) RMV RN     RN stays: the other kind
 *              DEF 1EH "L"                           gone at END
 *   module 2:  REF 1EH "L"                           undefined, in the block of the DEF
 */
static void table_s4(void)
{
    lit_table *t = lit_create(LIT_ND500X_TABLE_SEGMENT);
    CHECK(t != NULL);
    if (t == NULL)
    {
        return;
    }
    CHECK(lit_define(t, N("A>"), 2, 0, A(0x04), PLANC, 0) == 0);
    CHECK(lit_reference(t, N("RD"), 2, 0, A(0x04), 1, PLANC) == 0);
    CHECK(lit_reference(t, N("DP"), 2, 1, A(0x05), 0, PLANC) == 0);
    CHECK(lit_reference(t, N("DQ"), 2, 1, A(0x08), 1, PLANC) == 0);
    CHECK(lit_reference(t, N("FF"), 2, 0, A(0x0C), 1, PLANC) == 0);
    CHECK(lit_define(t, N("RM"), 2, 0, A(0x09), PLANC, 0) == 0);
    CHECK_HEX(lit_remove(t, N("RM"), 2, 0), 1);
    CHECK_HEX(lit_lookup(t, N("RM"), 2, 0), 0);
    CHECK(lit_define(t, N("RN"), 2, 1, A(0x0D), PLANC, 0) == 0);
    CHECK_HEX(lit_remove(t, N("RN"), 2, 0), 0);
    CHECK_HEX(lit_lookup(t, N("RN"), 2, 1), 1);
    CHECK(lit_define(t,
                     N("\x1E"
                       "L"),
                     2, 0, A(0x09), PLANC, 0) == 0);
    gone_count = 0;
    lit_end_module(t, gone, NULL);
    CHECK_HEX(gone_count, 1);
    CHECK_BYTES(gone_first,
                "\x1E"
                "L",
                2);
    CHECK_HEX(lit_lookup(t,
                         N("\x1E"
                           "L"),
                         2, 0),
              0);
    CHECK(lit_reference(t,
                        N("\x1E"
                          "L"),
                        2, 0, A(0x0A), 0, PLANC) == 0);
    lit_end_module(t, gone, NULL);
    CHECK_HEX(gone_count, 1); /* an undefined one is not taken out */
    check_area(t, real_s4_area, sizeof real_s4_area, REAL_S4_SIZE);
    lit_destroy(t);
}

/* What lit_list() printed, in order: the second letter of every name, and the kinds. */
static char listed_names[16];
static unsigned listed_kinds[16];
static unsigned listed_count;
static uint32_t listed_values[16];

static void listed(void *ctx, const uint8_t *name, unsigned len, unsigned kind, uint32_t value)
{
    (void)ctx;
    if (listed_count < 15)
    {
        listed_names[listed_count] = len ? (char)name[len - 1] : '?';
        listed_kinds[listed_count] = kind;
        listed_values[listed_count] = value;
        listed_names[++listed_count] = '\0';
    }
}

/*
 * The list of entries and the mark it leaves (linkinfo.c, lit_list), on the table of S4.
 *
 * The real linker closed S4 with "CLOSE YES,NO": it printed the undefined entries (four
 * passes: 01H, 03H, 05H, 07H) and then the defined ones (three passes: 00H, 06H, 0EH).
 * Its console text (docs/ndlink/link-information-format.md, section 8):
 *       L................./pppp.......12B P01
 *       RD................./pppp........4B D01  FF................./pppp.......14B D01
 *       DP................./pppp........5B P01
 *       DQ................./pppp.......10B D01
 *       A>................./pppp........4B P01
 *       RN................./pppp.......15B D01
 * and the area it wrote has no mark: the last pass (0EH, common blocks) printed nothing.
 * After the four passes for the undefined entries alone - what a plain CLOSE does - the
 * entry of kind 07H (DQ) carries the mark: 17H. That is the state of the real domains
 * CHATCTST, CHATVT and CHATARR, which test_oracle.c compares whole.
 */
static void list_marks(void)
{
    static const unsigned undefined_kinds[4] = {0x01, 0x03, 0x05, 0x07};
    static const unsigned defined_kinds[3] = {0x00, 0x06, 0x0E};
    lit_table *t = lit_create(LIT_ND500X_TABLE_SEGMENT);
    uint8_t *bytes = NULL;
    uint32_t nbytes = 0;
    uint32_t size = 0;
    unsigned k;
    unsigned marks = 0;
    size_t i;

    CHECK(t != NULL);
    if (t == NULL)
    {
        return;
    }
    /* the table of S4, as in table_s4 above */
    CHECK(lit_define(t, N("A>"), 2, 0, A(0x04), PLANC, 0) == 0);
    CHECK(lit_reference(t, N("RD"), 2, 0, A(0x04), 1, PLANC) == 0);
    CHECK(lit_reference(t, N("DP"), 2, 1, A(0x05), 0, PLANC) == 0);
    CHECK(lit_reference(t, N("DQ"), 2, 1, A(0x08), 1, PLANC) == 0);
    CHECK(lit_reference(t, N("FF"), 2, 0, A(0x0C), 1, PLANC) == 0);
    CHECK(lit_define(t, N("RM"), 2, 0, A(0x09), PLANC, 0) == 0);
    CHECK_HEX(lit_remove(t, N("RM"), 2, 0), 1);
    CHECK(lit_define(t, N("RN"), 2, 1, A(0x0D), PLANC, 0) == 0);
    CHECK(lit_define(t,
                     N("\x1E"
                       "L"),
                     2, 0, A(0x09), PLANC, 0) == 0);
    lit_end_module(t, NULL, NULL);
    CHECK(lit_reference(t,
                        N("\x1E"
                          "L"),
                        2, 0, A(0x0A), 0, PLANC) == 0);
    lit_end_module(t, NULL, NULL);

    /* A plain CLOSE: the four passes over the undefined entries, in the real order. */
    listed_count = 0;
    for (k = 0; k < 4; k++)
    {
        lit_list(t, undefined_kinds[k], 1, listed, NULL); /* 1: by value, "NO" */
    }
    CHECK_HEX(listed_count, 5);
    CHECK_BYTES(listed_names, "LDFPQ", 5); /* 1EH "L"; RD, FF; DP; DQ */
    CHECK_HEX(listed_kinds[0], 0x01);
    CHECK_HEX(listed_kinds[1], 0x03);
    CHECK_HEX(listed_kinds[2], 0x03);
    CHECK_HEX(listed_kinds[3], 0x05);
    CHECK_HEX(listed_kinds[4], 0x07);
    CHECK_HEX(listed_values[1], A(0x04)); /* RD at 4B, FF at 14B */
    CHECK_HEX(listed_values[2], A(0x0C));

    /* The area now is the real S4 area but for the byte 07B of the entry DQ, 17H for 07H:
     * once in the list and once in the copy of that entry behind the list. */
    CHECK(lit_build(t, AREA_ADDRESS, NDL_LINK_AREA_SPACE, &bytes, &nbytes, &size) == 0);
    CHECK_HEX(size, REAL_S4_SIZE);
    CHECK(bytes != NULL && nbytes >= sizeof real_s4_area);
    if (bytes != NULL && nbytes >= sizeof real_s4_area)
    {
        for (i = 0; i < sizeof real_s4_area; i++)
        {
            if (bytes[i] != real_s4_area[i])
            {
                marks++;
                CHECK_HEX(real_s4_area[i], 0x07);
                CHECK_HEX(bytes[i], 0x17);
                /* the byte 07B of an entry whose name, at 22B, is "DQ" */
                CHECK(i + 12 < sizeof real_s4_area && memcmp(real_s4_area + i + 11, "DQ", 2) == 0);
            }
        }
    }
    CHECK_HEX(marks, 2);
    free(bytes);

    /* "CLOSE YES,NO" goes on with the defined entries: A> (00H), RN (06H), and a pass
     * for common blocks (0EH) that prints nothing and so leaves no mark at all. */
    listed_count = 0;
    for (k = 0; k < 3; k++)
    {
        lit_list(t, defined_kinds[k], 1, listed, NULL);
    }
    CHECK_HEX(listed_count, 2);
    CHECK_BYTES(listed_names, ">N", 2);
    check_area(t, real_s4_area, sizeof real_s4_area, REAL_S4_SIZE);
    lit_destroy(t);
}

/* Two names with the same start: the shorter one is printed first; one name's places come
 * in the order of the chain, rising address (B01 1EC0D-1ECC5). */
static void list_order(void)
{
    lit_table *t = lit_create(LIT_ND500X_TABLE_SEGMENT);
    CHECK(t != NULL);
    if (t == NULL)
    {
        return;
    }
    CHECK(lit_reference(t, N("WANTB"), 5, 0, A(0x30), 0, PLANC) == 0);
    CHECK(lit_reference(t, N("WANT"), 4, 0, A(0x20), 0, PLANC) == 0);
    CHECK(lit_reference(t, N("WANTB"), 5, 0, A(0x10), 0, PLANC) == 0);
    CHECK(lit_reference(t, N("CMENC"), 5, 0, A(0x40), 0, PLANC) == 0);
    listed_count = 0;
    lit_list(t, 0x01, 0, listed, NULL);
    CHECK_HEX(listed_count, 4);
    CHECK_BYTES(listed_names, "CTBB", 4); /* CMENC, WANT, WANTB, WANTB */
    CHECK_HEX(listed_values[2], A(0x10));
    CHECK_HEX(listed_values[3], A(0x30));
    listed_count = 0;
    lit_list(t, 0x01, 1, listed, NULL); /* by value: 10H, 20H, 30H, 40H */
    CHECK_BYTES(listed_names, "BTBC", 4);
    lit_list(t, 0x05, 0, listed, NULL); /* a pass that finds nothing */
    CHECK_HEX(listed_count, 4);
    lit_destroy(t);
}

/* An outside reference of an nd500-as object does not say its kind: the definition of a
 * data symbol takes it out all the same (BUGS.md N18). An NRF reference of the wrong kind
 * stays. */
static void any_kind_reference(void)
{
    lit_table *t = lit_create(LIT_ND500X_TABLE_SEGMENT);
    CHECK(t != NULL);
    if (t == NULL)
    {
        return;
    }
    CHECK(lit_reference(t, N("XX"), 2, 0, A(0x10), 0, PLANC) == 0);
    CHECK(lit_define(t, N("XX"), 2, 1, A(0x20), PLANC, 0) == 0);
    CHECK_HEX(lit_lookup(t, N("XX"), 2, 0), 2);
    CHECK_HEX(lit_lookup(t, N("XX"), 2, 1), 1);
    CHECK(lit_reference(t, N("YY"), 2, 0, A(0x14), 0, PLANC) == 0);
    CHECK(lit_define(t, N("YY"), 2, 1, A(0x24), PLANC, 1) == 0);
    CHECK_HEX(lit_lookup(t, N("YY"), 2, 0), 0);
    CHECK_HEX(lit_lookup(t, N("YY"), 2, 1), 1);
    lit_destroy(t);
}

/* The list must fit in the area: the real linker stops with error 457H. */
static void area_full(void)
{
    lit_table *t = lit_create(LIT_ND500X_TABLE_SEGMENT);
    uint8_t *bytes = NULL;
    uint32_t nbytes = 0;
    uint32_t size = 0;
    CHECK(t != NULL);
    if (t == NULL)
    {
        return;
    }
    CHECK(lit_define(t, N("AA"), 2, 0, A(4), PLANC, 0) == 0);
    CHECK(lit_define(t, N("BB"), 2, 0, A(5), PLANC, 0) == 0);
    /* Two entries of 20 bytes: 40 bytes fit, 39 do not. */
    CHECK(lit_build(t, AREA_ADDRESS, 40, &bytes, &nbytes, &size) == 0);
    free(bytes);
    CHECK(lit_build(t, AREA_ADDRESS, 39, &bytes, &nbytes, &size) == -2);
    lit_destroy(t);
}

/* The table segment can be another one only while the table is empty; the addresses left
 * behind the list then carry that segment. */
static void other_segments(void)
{
    lit_table *t = lit_create(LIT_ND500X_TABLE_SEGMENT);
    CHECK(t != NULL);
    if (t == NULL)
    {
        return;
    }
    CHECK(lit_set_segment(t, 5) == 0);
    CHECK_HEX(lit_next_address(t), 0x28000004ul);
    CHECK(lit_define(t, N("AA"), 2, 0, A(4), PLANC, 0) == 0);
    CHECK(lit_set_segment(t, 2) == -1);
    lit_destroy(t);
}

/* The groups of S2 on a table in segment `segment`; the list (not what lies behind it)
 * is copied to `list`, its size returned. */
static uint32_t s2_list_in_segment(unsigned segment, uint8_t *list, size_t cap)
{
    lit_table *t = lit_create(segment);
    uint8_t *bytes = NULL;
    uint32_t nbytes = 0;
    uint32_t size = 0;

    CHECK(t != NULL);
    if (t == NULL)
    {
        return 0;
    }
    CHECK(lit_define(t, N("A>"), 2, 0, A(0x04), PLANC, 0) == 0);
    CHECK(lit_reference(t, N("BB"), 2, 0, A(0x05), 0, PLANC) == 0);
    CHECK(lit_reference(t, N("CC"), 2, 0, A(0x09), 0, PLANC) == 0);
    CHECK(lit_reference(t, N("BB"), 2, 0, A(0x0D), 0, PLANC) == 0);
    CHECK(lit_define(t, N("BB"), 2, 0, A(0x11), PLANC, 0) == 0);
    CHECK(lit_reference(t, N("DD"), 2, 1, A(0x12), 0, PLANC) == 0);
    CHECK(lit_define(t, N("DD"), 2, 1, A(0x05), PLANC, 0) == 0);
    CHECK(lit_reference(t, N("EE"), 2, 0, A(0x16), 0, PLANC) == 0);
    CHECK_HEX(lit_lookup(t, N("BB"), 2, 0), 1); /* defined: both references are out */
    CHECK_HEX(lit_lookup(t, N("CC"), 2, 0), 2);
    CHECK(lit_build(t, AREA_ADDRESS, NDL_LINK_AREA_SPACE, &bytes, &nbytes, &size) == 0);
    CHECK(bytes != NULL && size <= cap);
    if (bytes != NULL && size <= cap)
    {
        memcpy(list, bytes, size);
    }
    free(bytes);
    lit_destroy(t);
    return size;
}

/*
 * The table in segment 0. A real SINTRAN gives the linker segment 0 for its table
 * (tests/ndlink/sintran/LIST), so an entry has an address like 00000004H - a number as
 * small as a chain number. The list must come out as with the table in segment 2: in the
 * list itself no address of the table segment stands (only behind it), so the two lists
 * are the same bytes. Until 2026-10-12 a chain and an entry were told apart by the size
 * of the number, and with segment 0 the chains were taken for entries.
 */
static void table_in_segment_zero(void)
{
    uint8_t in2[256];
    uint8_t in0[256];
    uint32_t size2 = s2_list_in_segment(LIT_ND500X_TABLE_SEGMENT, in2, sizeof in2);
    uint32_t size0 = s2_list_in_segment(0, in0, sizeof in0);

    CHECK_HEX(size2, REAL_S2_SIZE);
    CHECK_HEX(size0, size2);
    if (size0 == size2 && size2 <= sizeof in2)
    {
        CHECK_BYTES(in0, in2, size2);
    }
}

/* ---- Link cases: the whole loader ---- */

typedef struct
{
    const uint8_t *nrf;
    size_t len;
} nrf_file;

static void link_case(const nrf_file *files, unsigned nfiles, const uint8_t *want, size_t want_len,
                      uint32_t want_size)
{
    ndl_linker *l = ndl_create(NULL, NULL);
    ndl_domain d;
    uint8_t header[DOM_HEADER_BYTES];
    unsigned i;
    int ok = 1;

    CHECK(l != NULL);
    if (l == NULL)
    {
        return;
    }
    /* The areas measured here were written by ND Linker B01 under nd500x: table segment 2,
     * domain file segment 3 (ndlink's default is SINTRAN III's 0 and 1, PLAN.md Q5). */
    CHECK(ndl_set_linker_segments(l, LIT_ND500X_TABLE_SEGMENT, NDL_ND500X_FILE_SEGMENT) == 0);
    for (i = 0; i < nfiles && ok; i++)
    {
        if (ndl_load(l, "measurement", files[i].nrf, files[i].len, NDL_LOAD) != 0)
        {
            ok = 0;
        }
    }
    if (ok && ndl_close(l, &d) != 0)
    {
        ok = 0;
    }
    if (!ok)
    {
        printf("    link failed: %s\n", ndl_error(l));
        CHECK(ok);
    }
    else
    {
        size_t k;
        CHECK_HEX(d.link_info_size, want_size);
        CHECK(d.link_info != NULL && d.link_info_bytes >= want_len);
        if (d.link_info != NULL && d.link_info_bytes >= want_len)
        {
            CHECK_BYTES(d.link_info, want, want_len);
            for (k = want_len; k < d.link_info_bytes; k++)
            {
                if (d.link_info[k] != 0)
                {
                    CHECK_HEX(d.link_info[k], 0);
                    break;
                }
            }
        }
        dom_build_header(&d, header);
        CHECK_HEX(((uint32_t)header[DOM_OFF_LINK_SZ] << 24) |
                      ((uint32_t)header[DOM_OFF_LINK_SZ + 1] << 16) |
                      ((uint32_t)header[DOM_OFF_LINK_SZ + 2] << 8) | header[DOM_OFF_LINK_SZ + 3],
                  want_size);
    }
    ndl_destroy(l);
}

/* M1: one program symbol nobody refers to. 24 bytes: the entry and the four zero bytes. */
static void link_m1(void)
{
    nrf_file f[1];
    f[0].nrf = real_m1_nrf;
    f[0].len = sizeof real_m1_nrf;
    link_case(f, 1, real_m1_area, sizeof real_m1_area, REAL_M1_SIZE);
}

/* S5: two modules; the second defines what the first referred to. BB and CC come to lie
 * in the blocks of the references, EE in a block a reference to BB had; DD is a data
 * symbol. Behind the list the real file has four whole entries of the table. */
static void link_s5(void)
{
    nrf_file f[1];
    f[0].nrf = real_s5_nrf;
    f[0].len = sizeof real_s5_nrf;
    link_case(f, 1, real_s5_area, sizeof real_s5_area, REAL_S5_SIZE);
}

/* S6: the same two files in both orders. The list has the same names in the same order
 * (the chains do not depend on the order of loading); the values and the byte at 05B
 * differ: MAIN is 02H when it is defined first and 12H when it was referred to first. */
static void link_s6_both_orders(void)
{
    nrf_file f[2];
    f[0].nrf = real_s6ab_nrf1;
    f[0].len = sizeof real_s6ab_nrf1;
    f[1].nrf = real_s6ab_nrf2;
    f[1].len = sizeof real_s6ab_nrf2;
    link_case(f, 2, real_s6ab_area, sizeof real_s6ab_area, REAL_S6AB_SIZE);
    f[0].nrf = real_s6ba_nrf1;
    f[0].len = sizeof real_s6ba_nrf1;
    f[1].nrf = real_s6ba_nrf2;
    f[1].len = sizeof real_s6ba_nrf2;
    link_case(f, 2, real_s6ba_area, sizeof real_s6ba_area, REAL_S6BA_SIZE);
}

/* S7: names of 8, 10, 11 and 33 letters, two with the same first ten, and a symbol that
 * is only data. The linker keeps every name whole; an entry is 18 bytes and the name. */
static void link_s7_long_names(void)
{
    nrf_file f[1];
    f[0].nrf = real_s7_nrf;
    f[0].len = sizeof real_s7_nrf;
    link_case(f, 1, real_s7_area, sizeof real_s7_area, REAL_S7_SIZE);
}

/* The two segment numbers of the real linker can be given; they change the addresses in
 * the area and nothing else. */
static void link_other_segments(void)
{
    ndl_linker *l = ndl_create(NULL, NULL);
    ndl_domain d;

    CHECK(l != NULL);
    if (l == NULL)
    {
        return;
    }
    CHECK(ndl_set_linker_segments(l, 32, 3) == -1);
    CHECK(ndl_set_linker_segments(l, 5, 7) == 0);
    CHECK(ndl_load(l, "S5", real_s5_nrf, sizeof real_s5_nrf, NDL_LOAD) == 0);
    CHECK(ndl_set_linker_segments(l, 2, 3) == -1);
    CHECK(ndl_close(l, &d) == 0);
    CHECK_HEX(d.link_info_size, REAL_S5_SIZE);
    if (d.link_info != NULL && d.link_info_bytes >= sizeof real_s5_area)
    {
        size_t k;
        size_t different = 0;
        /* the first ELINK: segment 7 in place of 3 */
        CHECK_HEX(d.link_info[0], 0x38);
        CHECK_BYTES(d.link_info + 1, real_s5_area + 1, 3);
        /* an address of the table behind the list: segment 5 in place of 2 */
        CHECK_HEX(real_s5_area[0x78], 0x10);
        CHECK_HEX(d.link_info[0x78], 0x28);
        for (k = 0; k < sizeof real_s5_area; k++)
        {
            different += d.link_info[k] != real_s5_area[k];
        }
        /* five ELINKs of the list and three addresses behind it */
        CHECK_HEX(different, 8);
    }
    ndl_destroy(l);
}

const ntest_case linkinfo_cases[] = {
    {"the chains in order", chains_in_order},
    {"no symbol: size 0 and nothing written", empty_table},
    {"measured S2: definition, undefined entry, blocks used again", table_s2},
    {"measured S3: reference to a defined symbol; equal values", table_s3},
    {"measured S4: flags of a reference, RMV by kind, names of one module", table_s4},
    {"the list of entries: its order, and the mark it leaves (S4)", list_marks},
    {"the list of entries: a shorter name first, one name by address", list_order},
    {"a reference without a kind (nd500-as object)", any_kind_reference},
    {"the table in segment 0, as on real SINTRAN", table_in_segment_zero},
    {"the list must fit in the area", area_full},
    {"the table in another segment", other_segments},
    {"measured M1: one symbol, whole loader", link_m1},
    {"measured S5: two modules, whole loader", link_s5},
    {"measured S6: two files in both orders", link_s6_both_orders},
    {"measured S7: long names and a data symbol", link_s7_long_names},
    {"the two segments of the real linker can be given", link_other_segments},
    {NULL, NULL}};
