/*
 * test_aout.c - object files from the nd500-as assembler: taking them apart (aout.c) and
 * loading them (ndl_load_aout in link.c).
 *
 * Both objects used here were written by the real nd500-as:
 *
 *   rel_o      assembled for this test from the twelve lines below; it has one
 *              relocation of every kind nd500-as wrote in any object looked at
 *              (docs/ndlink/measurements.md section 12).
 *   LEX22.o    tests/ndlink/LEX22.o: tests/oracle/lex/LEX22.PLNC through planc and
 *              nd500-as, as they were on 2026-10-11.
 */
#include <stdlib.h>
#include <string.h>

#include "aorder.h"
#include "aout.h"
#include "ntest.h"

#define A(offset) ((uint32_t)0x08000000u + (uint32_t)(offset))

/*
 *         .data
 * dat0:   .long 7
 * dat1:   .long lab1, dat0+2, ext+8, ext
 *         .globl gdat
 * gdat:   .long 1
 *         .text
 *         .globl planc_start
 * planc_start:
 *         w1 := dat1
 * lab1:   w1 := gdat
 *         call ext,$0
 *         call lab1,$0
 */
const uint8_t aout_test_rel_o[256] = {
#define rel_o aout_test_rel_o
    /* header: magic 0411, text 18H, data 18H, bss 0, symbols 48H, entry 4,
     * text relocations 20H, data relocations 20H */
    0x00, 0x00, 0x01, 0x09, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x48, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x20,
    /* text, 18H bytes */
    0x0c, 0xc4, 0x00, 0x00, 0x00, 0x04, /* w1 := dat1    (data + 4)      */
    0x0c, 0xc4, 0x00, 0x00, 0x00, 0x14, /* w1 := gdat    (data + 14H)    */
    0xc3, 0x00, 0x00, 0x00, 0x00, 0x00, /* call ext,$0                   */
    0xc3, 0x00, 0x00, 0x00, 0x06, 0x00, /* call lab1,$0  (text + 6)      */
    /* data, 18H bytes */
    0x00, 0x00, 0x00, 0x07,                         /* dat0: 7                       */
    0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x02, /* dat1: lab1, dat0+2            */
    0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, /*       ext+8, ext              */
    0x00, 0x00, 0x00, 0x01,                         /* gdat: 1                       */
    /* text relocations: address, then symbolnum(24) pcrel(1) length(2) extern(1) pad(4) */
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x06, 0x40, /* at 2:   data, four bytes      */
    0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x07, 0x40, /* at 8:   data (a global one)   */
    0x00, 0x00, 0x00, 0x13, 0x00, 0x00, 0x04, 0x40, /* at 13H: text                  */
    0x00, 0x00, 0x00, 0x0d, 0x00, 0x00, 0x04, 0x50, /* at 0DH: external, symbol 4    */
    /* data relocations */
    0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x06, 0x40, /* at 8:   data                  */
    0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x04, 0x40, /* at 4:   text                  */
    0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x04, 0x50, /* at 0CH: external, symbol 4    */
    0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x04, 0x50, /* at 10H: external, symbol 4    */
    /* symbols: name offset, type, other, desc, value */
    0x00, 0x00, 0x00, 0x04, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14, /* gdat   */
    0x00, 0x00, 0x00, 0x09, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, /* lab1   */
    0x00, 0x00, 0x00, 0x0e, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, /* planc_start */
    0x00, 0x00, 0x00, 0x1a, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, /* dat0   */
    0x00, 0x00, 0x00, 0x1f, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, /* ext    */
    0x00, 0x00, 0x00, 0x23, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, /* dat1   */
    /* string table: its size 28H, then the names */
    0x00, 0x00, 0x00, 0x28, 'g', 'd', 'a', 't', 0, 'l', 'a', 'b', '1', 0, 'p', 'l', 'a', 'n', 'c',
    '_', 's', 't', 'a', 'r', 't', 0, 'd', 'a', 't', '0', 0, 'e', 'x', 't', 0, 'd', 'a', 't', '1',
    0};

static void recognised_by_its_first_bytes(void)
{
    static const uint8_t nrf[] = {0x0A, 0x00, 0x02, 0x10};
    CHECK(aout_is_object(rel_o, sizeof rel_o) == 1);
    CHECK(aout_is_object(nrf, sizeof nrf) == 0);
    CHECK(aout_is_object(rel_o, 3) == 0);
}

static void header_and_tables(void)
{
    aout_file f;
    aout_symbol s;
    aout_reloc r;
    const char *why = "";

    CHECK(aout_open(rel_o, sizeof rel_o, &f, &why) == 0);
    CHECK_HEX(f.header.magic, 0411);
    CHECK_HEX(f.header.text, 0x18);
    CHECK_HEX(f.header.data, 0x18);
    CHECK_HEX(f.header.bss, 0);
    CHECK_HEX(f.header.entry, 4); /* always 4, whatever the program is */
    CHECK_HEX(f.nsymbols, 6);
    CHECK_HEX(f.ntext_relocs, 4);
    CHECK_HEX(f.ndata_relocs, 4);
    CHECK_HEX(f.text[0], 0x0C);
    CHECK_HEX(f.data[3], 0x07);

    CHECK(aout_symbol_at(&f, 0, &s) == 0);
    CHECK(strcmp(s.name, "gdat") == 0);
    CHECK_HEX(s.type, AOUT_N_DATA | AOUT_N_EXT);
    CHECK_HEX(s.value, 0x14); /* counted from the start of the DATA */
    CHECK(aout_symbol_at(&f, 2, &s) == 0);
    CHECK(strcmp(s.name, "planc_start") == 0);
    CHECK_HEX(s.type, AOUT_N_TEXT | AOUT_N_EXT);
    CHECK(aout_symbol_at(&f, 4, &s) == 0);
    CHECK(strcmp(s.name, "ext") == 0);
    CHECK_HEX(s.type, AOUT_N_UNDF | AOUT_N_EXT);

    aout_reloc_at(&f, 0, 1, &r); /* text: the reference to gdat */
    CHECK_HEX(r.address, 8);
    CHECK_HEX(r.symbolnum, 7); /* a segment type: data, with the global bit */
    CHECK_HEX(r.is_extern, 0);
    CHECK_HEX(r.length, 2);
    CHECK_HEX(r.pcrel, 0);
    aout_reloc_at(&f, 0, 3, &r); /* text: the call of ext */
    CHECK_HEX(r.address, 0x0D);
    CHECK_HEX(r.symbolnum, 4); /* a symbol number */
    CHECK_HEX(r.is_extern, 1);
    aout_reloc_at(&f, 1, 1, &r); /* data: the address of lab1 */
    CHECK_HEX(r.address, 4);
    CHECK_HEX(r.symbolnum, AOUT_N_TEXT);
    CHECK_HEX(r.is_extern, 0);
}

static void damaged_files_are_refused(void)
{
    uint8_t copy[sizeof rel_o];
    aout_file f;
    aout_symbol s;
    const char *why = "";

    CHECK(aout_open(rel_o, 31, &f, &why) == -1);
    CHECK(aout_open(rel_o, 200, &f, &why) == -1); /* cut inside the tables */
    memcpy(copy, rel_o, sizeof copy);
    copy[3] = 0x0B; /* magic 0413: a program */
    CHECK(aout_open(copy, sizeof copy, &f, &why) == -1);
    CHECK_CONTAINS(why, "0411");
    memcpy(copy, rel_o, sizeof copy);
    copy[19] = 0x47; /* symbols: 47H bytes */
    CHECK(aout_open(copy, sizeof copy, &f, &why) == -1);
    memcpy(copy, rel_o, sizeof copy);
    copy[0x90 + 3] = 0xF0; /* gdat: name far outside */
    CHECK(aout_open(copy, sizeof copy, &f, &why) == 0);
    CHECK(aout_symbol_at(&f, 0, &s) == -1);
}

/* Add to `w` an NRF module that defines the program symbol `name` and loads one byte. */
static void module_defining(nrf_writer *w, const char *name)
{
    nw_reset(w);
    nw_beg(w, NRF_LANG_PLANC);
    nw_group(w, NRF_DEF, 0, 0, name);
    nw_ldi(w, 1, 0x99);
    nw_end(w);
}

/*
 * Every kind of relocation, applied by the rule of nd500-ld (ld.c, load2td): the number
 * in the field, plus where the thing it refers to was loaded. Text and data both start
 * at byte 4 of segment 1 here, each in its own address space.
 */
static void relocations(void)
{
    static const uint8_t want_text[0x18] = {
        0x0c, 0xc4, 0x08, 0x00, 0x00, 0x08, /* dat1: data address 4 + 4            */
        0x0c, 0xc4, 0x08, 0x00, 0x00, 0x18, /* gdat: data address 4 + 14H          */
        0xc3, 0x08, 0x00, 0x00, 0x1c, 0x00, /* ext: defined later, at program 1CH  */
        0xc3, 0x08, 0x00, 0x00, 0x0a, 0x00  /* lab1: program address 4 + 6         */
    };
    static const uint8_t want_data[0x18] = {
        0x00, 0x00, 0x00, 0x07, 0x08, 0x00, 0x00, 0x0a, /* lab1: a PROGRAM address in the data */
        0x08, 0x00, 0x00, 0x06,                         /* dat0+2: data address 4 + 2          */
        0x08, 0x00, 0x00, 0x24,                         /* ext+8                               */
        0x08, 0x00, 0x00, 0x1c,                         /* ext                                 */
        0x00, 0x00, 0x00, 0x01};
    nrf_writer w;
    ndl_linker *l = ndl_create(NULL, NULL);
    ndl_domain d;
    uint32_t v = 0;

    CHECK(ndl_load_aout(l, "rel.o", rel_o, sizeof rel_o, NRF_LANG_PLANC) == 0);
    CHECK_HEX(ndl_program_address(l), A(0x1C));
    CHECK_HEX(ndl_data_address(l), A(0x1C));
    module_defining(&w, "ext");
    CHECK(ndl_load(l, "ext", w.b, w.n, NDL_LOAD) == 0);
    CHECK(ndl_close(l, &d) == 0);

    CHECK_BYTES(d.program + 4, want_text, sizeof want_text);
    CHECK_BYTES(d.data + 4, want_data, sizeof want_data);
    /* planc_start is the main start address, and is not a symbol of the link. */
    CHECK_HEX(d.start_address, A(4));
    CHECK_HEX(d.msa_language, NRF_LANG_PLANC);
    CHECK_HEX(d.language_mask, 0x20000000u);
    CHECK(ndl_symbol_value(l, "planc_start", &v) == 0);
    /* A global the object defines is a symbol of the link; a local one is not. */
    CHECK(ndl_symbol_value(l, "gdat", &v) == 1);
    CHECK_HEX(v, A(0x18));
    CHECK(ndl_symbol_value(l, "dat1", &v) == 0);
    ndl_destroy(l);
}

/* The object is loaded where the load addresses stand, the data rounded up to four
 * first, like an NRF module. Here an NRF module with 3 program and 1 data byte comes
 * first. */
static void loaded_after_another_module(void)
{
    nrf_writer w;
    ndl_linker *l = ndl_create(NULL, NULL);
    ndl_domain d;

    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_DEF, 0, 0, "ext");
    nw_ldi(&w, 3, 0x111213);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_ldi(&w, 1, 0x21);
    nw_end(&w);
    CHECK(ndl_load(l, "first", w.b, w.n, NDL_LOAD) == 0);
    CHECK(ndl_load_aout(l, "rel.o", rel_o, sizeof rel_o, NRF_LANG_PLANC) == 0);
    CHECK(ndl_close(l, &d) == 0);

    /* text at program 7, data at data 8 (5 rounded up) */
    CHECK_HEX(d.start_address, A(7));
    CHECK_HEX(d.program[7 + 5], 0x0C);    /* dat1 = data 8 + 4 */
    CHECK_HEX(d.program[7 + 0x10], 0x04); /* ext = program 4, defined before */
    CHECK_HEX(d.program[7 + 0x16], 0x0D); /* lab1 = program 7 + 6 */
    CHECK_HEX(d.data[8 + 7], 0x0D);       /* lab1 again, in the data */
    CHECK_HEX(d.data[8 + 11], 0x0A);      /* dat0+2 = data 8 + 2 */
    CHECK_HEX(d.data[8 + 15], 0x0C);      /* ext+8 */
    ndl_destroy(l);
}

/* An undefined "ndlib_X" is the library routine "#X". LEX22.o calls ndlib_UTI4. */
static void library_names(void)
{
    size_t len = 0;
    uint8_t *obj = ntest_read_data("LEX22.o", &len);
    nrf_writer w;
    ndl_linker *l;
    ndl_domain d;
    aout_file f;
    const char *why = "";

    CHECK(obj != NULL);
    if (obj == NULL)
    {
        return;
    }
    CHECK(aout_open(obj, len, &f, &why) == 0);
    CHECK_HEX(f.header.text, 0x46); /* 69 bytes of code and one to make it even */
    CHECK_HEX(f.header.data, 0x34C);

    l = ndl_create(NULL, NULL);
    CHECK(ndl_load_aout(l, "LEX22.o", obj, len, NRF_LANG_PLANC) == 0);
    /* Without "#UTI4" the domain is closed with one waiting place, and the place is named
     * by the real name of the symbol. */
    CHECK(ndl_close(l, &d) == 0);
    CHECK_HEX(d.undefined, 1);
    {
        const uint8_t *sym = NULL;
        unsigned sl = 0;
        int data_symbol = 9;
        char area = 0;
        uint32_t offset = 0;
        CHECK(ndl_undefined_at(l, 0, &sym, &sl, &data_symbol, &area, &offset) == 1);
        CHECK(sl == 5 && sym != NULL && memcmp(sym, "#UTI4", 5) == 0);
        CHECK(area == 'P');
        CHECK_HEX(offset, 4 + 0x38 + 1); /* the address field of CALL at text 38H */
    }
    ndl_destroy(l);

    l = ndl_create(NULL, NULL);
    CHECK(ndl_load_aout(l, "LEX22.o", obj, len, NRF_LANG_PLANC) == 0);
    module_defining(&w, "#UTI4");
    CHECK(ndl_load(l, "lib", w.b, w.n, NDL_LOAD) == 0);
    CHECK(ndl_close(l, &d) == 0);
    /* INIT d_STACK: DC, then the address of the stack, data 4. */
    CHECK_HEX(d.program[4], 0xDC);
    CHECK_HEX(d.program[4 + 4], 0x04);
    /* CALL ndlib_UTI4 at text 38H: C3, then the address of #UTI4 = program 4 + 46H. */
    CHECK_HEX(d.program[4 + 0x38], 0xC3);
    CHECK_HEX(d.program[4 + 0x38 + 4], 0x4A);
    /* The last instruction, CALL 0F8000000H, has no relocation and stays as it is. */
    CHECK_HEX(d.program[4 + 0x3F], 0xC3);
    CHECK_HEX(d.program[4 + 0x40], 0xF8);
    CHECK_HEX(d.program[4 + 0x43], 0x00);
    /* The descriptor of the format string points at the string: data 4 + 330H. */
    CHECK_HEX(d.data[4 + 0x340 + 2], 0x03);
    CHECK_HEX(d.data[4 + 0x340 + 3], 0x34);
    ndl_destroy(l);
    free(obj);
}

/* What is not done stops the link (BUGS.md, ndlink N16 and N17). */
static void open_points_stop_the_link(void)
{
    uint8_t copy[sizeof rel_o];
    ndl_linker *l;

    memcpy(copy, rel_o, sizeof copy);
    copy[15] = 8; /* a_bss = 8 */
    l = ndl_create(NULL, NULL);
    CHECK(ndl_load_aout(l, "bss.o", copy, sizeof copy, NRF_LANG_PLANC) == -1);
    CHECK_CONTAINS(ndl_error(l), "N16");
    ndl_destroy(l);

    memcpy(copy, rel_o, sizeof copy);
    copy[0x50 + 7] = 0x20; /* first text relocation: two bytes long */
    l = ndl_create(NULL, NULL);
    CHECK(ndl_load_aout(l, "short.o", copy, sizeof copy, NRF_LANG_PLANC) == -1);
    CHECK_CONTAINS(ndl_error(l), "N17");
    ndl_destroy(l);

    memcpy(copy, rel_o, sizeof copy);
    copy[0x50 + 0x18 + 7] = 0xD0; /* the external one: relative */
    l = ndl_create(NULL, NULL);
    CHECK(ndl_load_aout(l, "pcrel.o", copy, sizeof copy, NRF_LANG_PLANC) == -1);
    CHECK_CONTAINS(ndl_error(l), "N17");
    ndl_destroy(l);

    memcpy(copy, rel_o, sizeof copy);
    copy[0x50 + 3] = 0x16; /* a field that runs past the text */
    l = ndl_create(NULL, NULL);
    CHECK(ndl_load_aout(l, "far.o", copy, sizeof copy, NRF_LANG_PLANC) == -1);
    CHECK_CONTAINS(ndl_error(l), "outside the segment");
    ndl_destroy(l);

    memcpy(copy, rel_o, sizeof copy);
    copy[0x90 + 4] = 0x03; /* gdat: a global absolute symbol */
    l = ndl_create(NULL, NULL);
    CHECK(ndl_load_aout(l, "abs.o", copy, sizeof copy, NRF_LANG_PLANC) == -1);
    CHECK_CONTAINS(ndl_error(l), "N16");
    ndl_destroy(l);
}

/* The true length of an object (link.c, AOUT_TEXT_END_SYMBOL). TRUELEN.o was made by
 * nd500-as -L from: one data byte, three RET, and the labels planc_text_end and
 * planc_data_end at the ends. The assembler rounded both parts: the header says 4 bytes of
 * text and 2 of data. The loader must move the load addresses by 3 and by 1 - as the real
 * linker does for a real module of those lengths - and must load LEX22.o, which has no
 * such labels, with the sizes of its header. */
static void true_length(void)
{
    size_t len = 0;
    uint8_t *obj = ntest_read_data("TRUELEN.o", &len);
    ndl_linker *l;
    aout_file f;
    const char *why = "";
    uint32_t pp;
    uint32_t dp;

    CHECK(obj != NULL);
    if (obj == NULL)
    {
        return;
    }
    CHECK(aout_open(obj, len, &f, &why) == 0);
    CHECK_HEX(f.header.text, 4);
    CHECK_HEX(f.header.data, 2);

    l = ndl_create(NULL, NULL);
    pp = ndl_program_address(l);
    dp = ndl_data_address(l);
    CHECK(ndl_load_aout(l, "TRUELEN.o", obj, len, NRF_LANG_PLANC) == 0);
    CHECK_HEX(ndl_program_address(l) - pp, 3);
    CHECK_HEX(ndl_data_address(l) - dp, 1);
    ndl_destroy(l);
    free(obj);

    obj = ntest_read_data("LEX22.o", &len);
    CHECK(obj != NULL);
    if (obj == NULL)
    {
        return;
    }
    l = ndl_create(NULL, NULL);
    pp = ndl_program_address(l);
    CHECK(ndl_load_aout(l, "LEX22.o", obj, len, NRF_LANG_PLANC) == 0);
    CHECK_HEX(ndl_program_address(l) - pp, 0x46);
    ndl_destroy(l);
    free(obj);
}

/* "ndnum_X" is the name X that starts with a digit: nd500-as takes no such name, so our
 * compiler writes "ndnum_5STCO" for ALIAS '5STCO' (probe exp/QP01; G's object defines
 * 5STCO). "ndlib_X" is "#X"; any other name stays as it is. */
static void digit_names(void)
{
    uint8_t out[256];
    int n = aout_link_name("ndnum_5STCO", out);
    CHECK(n == 5 && memcmp(out, "5STCO", 5) == 0);
    n = aout_link_name("ndlib_UTI4", out);
    CHECK(n == 5 && memcmp(out, "#UTI4", 5) == 0);
    n = aout_link_name("ndnum_", out);
    CHECK(n == 6 && memcmp(out, "ndnum_", 6) == 0);
}

/* planc_start and planc_start_K mark a main start address (aorder.c, aout_is_start_symbol;
 * probe dcl/QR01: two PROGRAMs in one module); nothing else does. */
static void start_symbols(void)
{
    CHECK(aout_is_start_symbol("planc_start") == 1);
    CHECK(aout_is_start_symbol("planc_start_2") == 1);
    CHECK(aout_is_start_symbol("planc_start_17") == 1);
    CHECK(aout_is_start_symbol("planc_start_") == 0);
    CHECK(aout_is_start_symbol("planc_start_2x") == 0);
    CHECK(aout_is_start_symbol("planc_startx") == 0);
    CHECK(aout_is_start_symbol("planc_star") == 0);
    CHECK(aout_is_start_symbol("p_MAIN") == 0);
}

const ntest_case aout_cases[] = {{"recognised by its first bytes", recognised_by_its_first_bytes},
                                 {"header and tables", header_and_tables},
                                 {"damaged files are refused", damaged_files_are_refused},
                                 {"relocations", relocations},
                                 {"loaded after another module", loaded_after_another_module},
                                 {"library names", library_names},
                                 {"digit names", digit_names},
                                 {"start symbols", start_symbols},
                                 {"open points stop the link", open_points_stop_the_link},
                                 {"true length", true_length},
                                 {NULL, NULL}};
