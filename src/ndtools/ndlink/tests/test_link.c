/*
 * test_link.c - the loader (link.c): what each NRF group does, library loading, and the
 * cases that must stop the link.
 *
 * LM nnnn = ND Linker manual ND-860289-2 EN, line nnnn of its Markdown copy.
 * "measured" = the expected bytes were taken from what the real ND Linker B01 made of the
 * same input; the runs are written up in docs/ndlink/measurements.md.
 */
#include <stdlib.h>

#include "linkinfo.h"
#include "ntest.h"
#include "packed.h"

/* Segment 1, the segment LOAD uses: addresses are 08000000H + offset. */
#define A(offset) ((uint32_t)0x08000000u + (uint32_t)(offset))

static nrf_writer w, w2;
static ndl_linker *lk;
static ndl_domain dom;

/* Start a module the way PLANC-500 does: BEG (PLANC), and a main start address at the
 * first program byte. */
static void begin_program(nrf_writer *x)
{
    nw_reset(x);
    nw_beg(x, NRF_LANG_PLANC);
    nw_group(x, NRF_MSA, 0, 0, NULL);
}

/* Load `x` and close. Returns what ndl_load / ndl_close returned. */
static int link_one(nrf_writer *x)
{
    lk = ndl_create(NULL, NULL);
    if (ndl_load(lk, "test", x->b, x->n, NDL_LOAD) != 0)
    {
        return -1;
    }
    return ndl_close(lk, &dom);
}

static void done(void)
{
    ndl_destroy(lk);
    lk = NULL;
}

/* The link must stop, and the reason must contain `part`. */
static void expect_failure(nrf_writer *x, const char *part)
{
    int r = link_one(x);
    CHECK(r == -1);
    if (r == -1)
    {
        CHECK_CONTAINS(ndl_error(lk), part);
    }
    done();
}

/* ------------------------------------------------------------------------------------ */
/* Loading bytes                                                                         */
/* ------------------------------------------------------------------------------------ */

/* Loading starts at byte 4 of segment 1 in both segments (LM 10962); bytes 0 to 3 stay
 * zero. LDI loads its numeric bytes, LDN the raw bytes after it (LM 8369, 8419). */
static void ldi_and_ldn_load_bytes(void)
{
    static const uint8_t raw[] = {0xC1, 0xC2, 0xC3, 0xC4, 0xC5};
    static const uint8_t want_p[] = {0, 0, 0, 0, 0xA1, 0xA2, 0xA3, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5};
    static const uint8_t want_d[] = {0, 0, 0, 0, 0x11};
    begin_program(&w);
    nw_ldi(&w, 3, 0xA1A2A3);
    nw_ldn(&w, raw, 5);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_ldi(&w, 1, 0x11);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.start_address, A(4));
    CHECK_HEX(dom.program_size, 12);
    CHECK_BYTES(dom.program, want_p, 12);
    CHECK_BYTES(dom.data, want_d, 5);
    CHECK_HEX(dom.segment, 1);
    done();
}

/* The trap area: 2000B bytes at the data load address, rounded up to a multiple of four
 * first; THA points to it (LM 7206; the rounding is measured, see link.h). */
static void close_allocates_the_trap_area(void)
{
    begin_program(&w);
    nw_ldi(&w, 1, 0x80);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_ldi(&w, 1, 0x11); /* data address is now 5 */
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.trap_handler_address, A(8));
    CHECK_HEX(dom.data_size, 8 + 02000);
    CHECK_HEX(dom.program_size, 5);
    done();
}

/* PMO and DMO add their numeric value to PP and DP (LM 8344, 8350); AJS adds to BP
 * (LM 8332). */
static void pmo_dmo_ajs_move_the_pointers(void)
{
    static const uint8_t want_p[] = {0, 0, 0, 0, 0, 0, 0, 0xA1, 0, 0, 0xA2};
    static const uint8_t want_d[] = {0, 0, 0, 0, 0, 0, 0x11};
    begin_program(&w);
    nw_group(&w, NRF_PMO, 1, 3, NULL); /* PP = 7 */
    nw_ldi(&w, 1, 0xA1);               /* at 7, PP = 8 */
    nw_group(&w, NRF_AJS, 1, 2, NULL); /* PP = 10 */
    nw_ldi(&w, 1, 0xA2);               /* at 10 */
    nw_group(&w, NRF_DMO, 1, 2, NULL); /* DP = 6 */
    nw_ldi(&w, 1, 0x11);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 11);
    CHECK_BYTES(dom.program, want_p, 11);
    CHECK_BYTES(dom.data, want_d, 7);
    done();
}

/* APA stores PP + N and ADA stores DP + N, as full addresses, in four bytes (LM 8377,
 * 8382). In TRAP2 the compiler writes ADA -338H while DP is 0800033CH and the real domain
 * holds 08000004H there. */
static void apa_and_ada_store_addresses(void)
{
    static const uint8_t want_p[] = {
        0,    0,    0,    0,   0x08, 0x00, 0x00, 0x14, /* APA +10H at PP 4: 08000004H + 10H */
        0x08, 0x00, 0x00, 0x06                         /* ADA -2 with DP at 8: 08000006H */
    };
    begin_program(&w);
    nw_group(&w, NRF_DMO, 1, 4, NULL); /* DP = 8 */
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_group(&w, NRF_APA, 1, 0x10, NULL);
    nw_group(&w, NRF_ADA, 4, -2, NULL);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_BYTES(dom.program, want_p, 12);
    done();
}

/* FMO goes back without moving PP, ADI adds into what is there, PMO goes on where PP was
 * (LM 8356-8361, 8373). This is how PLANC-500 fills in the address of a literal: TRAP2 has
 * FMO -19EH, ADI 344H onto a stored 08000004H, and the real domain holds 08000348H. */
static void fmo_and_adi_patch_loaded_bytes(void)
{
    static const uint8_t want_p[] = {0,    0,    0,    0,    0xC4,
                                     0x08, 0x00, 0x03, 0x48, /* C4, then 08000004H + 344H */
                                     0x77};
    begin_program(&w);
    nw_ldi(&w, 1, 0xC4);
    nw_group(&w, NRF_ADA, 1, 0, NULL); /* 08000004H at 5..8 */
    nw_group(&w, NRF_FMO, 4, -4, "");  /* XP = PP - 4 = 5 */
    nw_group(&w, NRF_ADI, 4, 0x344, NULL);
    nw_group(&w, NRF_PMO, 0, 0, NULL); /* back to PP = 9 */
    nw_ldi(&w, 1, 0x77);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 10);
    CHECK_BYTES(dom.program, want_p, 10);
    done();
}

/* ADI treats its NL bytes as one number; a carry out of the top byte is dropped. */
static void adi_carries_between_bytes(void)
{
    static const uint8_t want_p[] = {0, 0, 0, 0, 0x01, 0x00, 0x00, 0x00};
    begin_program(&w);
    nw_ldi(&w, 2, 0x00FF);
    nw_ldi(&w, 2, 0xFFFF);
    nw_group(&w, NRF_FMO, 1, -4, "");
    nw_group(&w, NRF_ADI, 2, 0x0001, NULL); /* 00FF + 1 = 0100 */
    nw_group(&w, NRF_ADI, 2, 0x0001, NULL); /* FFFF + 1 = 0000, carry dropped */
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_BYTES(dom.program, want_p, 8);
    done();
}

/* FMO in data mode works in the data segment ("the area in use at the time", LM 8360).
 * The last module of PLANC-LIB-F00 does this. */
static void fmo_in_data_mode_patches_data(void)
{
    /* ADA stores 08000004H at data 4. ADI with NL 1 then adds 0CH to the ONE byte at XP,
     * which holds 08H: 14H. */
    static const uint8_t want_d[] = {0, 0, 0, 0, 0x14, 0x00, 0x00, 0x04, 0x55};
    begin_program(&w);
    nw_ldi(&w, 1, 0x80);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_group(&w, NRF_ADA, 1, 0, NULL);
    nw_group(&w, NRF_FMO, 1, -4, "");
    nw_group(&w, NRF_ADI, 1, 0x0C, NULL);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_ldi(&w, 1, 0x55);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_BYTES(dom.data, want_d, 9);
    CHECK_HEX(dom.program_size, 5);
    done();
}

/* SLA sets BP to its number, plus the value of its symbol if it has one (LM 8324-8327). */
static void sla_sets_the_load_address(void)
{
    static const uint8_t want_p[] = {0, 0, 0, 0, 0xA1, 0xEE, 0xA3};
    begin_program(&w);
    nw_group(&w, NRF_DEF, 0, 0, "S"); /* S = 08000004H */
    nw_ldi(&w, 3, 0xA1A2A3);
    nw_group(&w, NRF_SLA, 1, 1, "S"); /* BP = S + 1 */
    nw_ldi(&w, 1, 0xEE);
    nw_group(&w, NRF_SLA, 4, A(7), ""); /* BP = 08000007H */
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 7);
    CHECK_BYTES(dom.program, want_p, 7);
    done();
}

/* ------------------------------------------------------------------------------------ */
/* REP                                                                                   */
/* ------------------------------------------------------------------------------------ */

/* REP repeats the next group (LM 8365). PLANC-500 clears arrays this way: TRAP2 starts
 * with REP 324H, LDI 00. */
static void rep_repeats_one_group(void)
{
    static const uint8_t want_p[] = {0, 0, 0, 0, 0xAB, 0xCD, 0xAB, 0xCD, 0xAB, 0xCD, 0x77};
    begin_program(&w);
    nw_group(&w, NRF_REP, 1, 3, NULL);
    nw_ldi(&w, 2, 0xABCD);
    nw_ldi(&w, 1, 0x77);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 11);
    CHECK_BYTES(dom.program, want_p, 11);
    done();
}

/* REP of a compound group, MIS CGR0 ... MIS CGR1, also nested (LM 8410-8411). */
static void rep_repeats_compound_groups(void)
{
    static const uint8_t want_p[] = {0,    0,    0,    0,    0x11, 0x22,
                                     0x11, 0x22,                         /* REP 2 (11 22) */
                                     0x01, 0x02, 0x02, 0x01, 0x02, 0x02, /* REP 2 (01 REP 2 (02)) */
                                     0x77};
    begin_program(&w);
    nw_group(&w, NRF_REP, 1, 2, NULL);
    nw_group(&w, NRF_MIS, 1, NRF_MIS_CGR0, NULL);
    nw_ldi(&w, 1, 0x11);
    nw_ldi(&w, 1, 0x22);
    nw_group(&w, NRF_MIS, 1, NRF_MIS_CGR1, NULL);

    nw_group(&w, NRF_REP, 1, 2, NULL);
    nw_group(&w, NRF_MIS, 1, NRF_MIS_CGR0, NULL);
    nw_ldi(&w, 1, 0x01);
    nw_group(&w, NRF_REP, 1, 2, NULL);
    nw_group(&w, NRF_MIS, 1, NRF_MIS_CGR0, NULL);
    nw_ldi(&w, 1, 0x02);
    nw_group(&w, NRF_MIS, 1, NRF_MIS_CGR1, NULL);
    nw_group(&w, NRF_MIS, 1, NRF_MIS_CGR1, NULL);

    nw_ldi(&w, 1, 0x77);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 15);
    CHECK_BYTES(dom.program, want_p, 15);
    done();
}

/* ------------------------------------------------------------------------------------ */
/* Symbols                                                                               */
/* ------------------------------------------------------------------------------------ */

/* DEF without a number takes PP; with a number it takes the number, extended to four
 * bytes with its sign (LM 8271-8272). DDF takes DP (LM 8302). */
static void def_and_ddf_values(void)
{
    uint32_t v = 0;
    begin_program(&w);
    nw_ldi(&w, 3, 0);
    nw_group(&w, NRF_DEF, 0, 0, "HERE");
    nw_group(&w, NRF_DEF, 2, 0x1234, "K");
    nw_group(&w, NRF_DEF, 1, -1, "MINUS");
    nw_group(&w, NRF_DMO, 1, 6, NULL);
    nw_group(&w, NRF_DDF, 0, 0, "DATA");
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK(ndl_symbol_value(lk, "HERE", &v) == 1);
    CHECK_HEX(v, A(7));
    CHECK(ndl_symbol_value(lk, "K", &v) == 1);
    CHECK_HEX(v, 0x1234);
    CHECK(ndl_symbol_value(lk, "MINUS", &v) == 1);
    CHECK_HEX(v, 0xFFFFFFFFu);
    CHECK(ndl_symbol_value(lk, "DATA", &v) == 1);
    CHECK_HEX(v, A(10));
    CHECK(ndl_symbol_value(lk, "NOPE", &v) == 0);
    /* Names are compared byte for byte: "here" is another name (NRF.md 64-65). */
    CHECK(ndl_symbol_value(lk, "here", &v) == 0);
    done();
}

/* REF stores numeric value + symbol value in four bytes, whether the symbol is defined
 * before or after (LM 8278-8285). A numeric field of two bytes does what ND Linker B01
 * does, not what LM 8280-8285 says (link.c, "A SHORT NUMERIC FIELD"; BUGS.md N19): four
 * bytes, the top two of the number written now (00 00 for 5), the value of F added to
 * all four when F is defined. */
static void ref_before_and_after_def(void)
{
    static const uint8_t want_p[] = {
        0,    0,    0,    0,    0x08, 0x00, 0x00, 0x15, /* REF "F": F is defined later, at 15H */
        0x08, 0x00, 0x00, 0x15, /* REF "F" + 5, NL 2: four bytes, the 5 not added */
        0x08, 0x00, 0x00, 0x04, /* REF "B": defined before */
        0x08, 0x00, 0x00, 0x07, /* REF "B" + 3 in four bytes */
        0x99, 0xF0};
    begin_program(&w);
    nw_group(&w, NRF_DEF, 0, 0, "B");
    nw_group(&w, NRF_REF, 0, 0, "F");
    nw_group(&w, NRF_REF, 2, 5, "F");
    nw_group(&w, NRF_REF, 0, 0, "B");
    nw_group(&w, NRF_REF, 4, 3, "B");
    nw_ldi(&w, 1, 0x99);
    nw_group(&w, NRF_DEF, 0, 0, "F");
    nw_ldi(&w, 1, 0xF0);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 22);
    CHECK_BYTES(dom.program, want_p, 22);
    done();
}

/* DRF and DDF are the same for data symbols (LM 8302, 8314); a reference may also sit in
 * the data segment. */
static void drf_and_ddf(void)
{
    static const uint8_t want_p[] = {0, 0, 0, 0, 0x08, 0x00, 0x00, 0x08};
    static const uint8_t want_d[] = {0, 0, 0, 0, 0x08, 0x00, 0x00, 0x04, 0x11};
    begin_program(&w);
    nw_group(&w, NRF_DRF, 0, 0, "D"); /* in the program: address of D */
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_group(&w, NRF_REF, 0, 0, "P"); /* in the data: address of P */
    nw_group(&w, NRF_DDF, 0, 0, "D");
    nw_ldi(&w, 1, 0x11);
    nw_group(&w, NRF_PMO, 1, -4, NULL); /* PP back to 4 */
    nw_group(&w, NRF_DEF, 0, 0, "P");
    nw_group(&w, NRF_PMO, 1, 4, NULL);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_BYTES(dom.program, want_p, 8);
    CHECK_BYTES(dom.data, want_d, 9);
    done();
}

/* RMV takes a name out of the table, so that the next module can use it again (LM 8318).
 * The assembly modules of PLANC-LIB-F00 all use "#(+PROG0+)" this way. */
static void rmv_frees_a_name(void)
{
    uint32_t v = 0;
    begin_program(&w);
    nw_group(&w, NRF_DEF, 0, 0, "LOCAL");
    nw_ldi(&w, 2, 0);
    nw_group(&w, NRF_RMV, 0, 0, "LOCAL");
    nw_group(&w, NRF_DEF, 0, 0, "LOCAL");
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK(ndl_symbol_value(lk, "LOCAL", &v) == 1);
    CHECK_HEX(v, A(6));
    done();

    begin_program(&w);
    nw_group(&w, NRF_DEF, 0, 0, "LOCAL");
    nw_group(&w, NRF_RMV, 0, 0, "LOCAL");
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK(ndl_symbol_value(lk, "LOCAL", &v) == 0);
    done();
}

/* MSA: BP, plus its number; the first one counts (LM 8239). The language of the module
 * that gives it is the MSA language (LM 1508). */
static void msa_first_one_counts(void)
{
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_ldi(&w, 2, 0);
    nw_group(&w, NRF_MSA, 1, 3, NULL); /* PP 6 + 3 */
    nw_ldi(&w, 4, 0);
    nw_group(&w, NRF_MSA, 0, 0, NULL); /* ignored */
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.start_address, A(9));
    CHECK_HEX(dom.msa_language, NRF_LANG_PLANC);
    done();
}

/* MSA: the message about a second one is ND Linker B01's, with the address the ignored
 * one would have had. MEASURED on B01 (probe tests/oracle/dcl/QR01, two PROGRAMs; the
 * second MSA at #PCLC 23B of the module, program from byte 4 of the segment):
 * "*** WARNING - Redefinition of Main Start Address = 1000000027B ignored." */
static void msa_second_one_message(void)
{
    FILE *msg = tmpfile();
    char text[128];
    size_t got;

    CHECK(msg != NULL);
    if (msg == NULL)
    {
        return;
    }
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_ldi(&w, 2, 0);
    nw_group(&w, NRF_MSA, 1, 3, NULL); /* PP 6 + 3: the one that counts */
    nw_ldi(&w, 4, 0);
    nw_group(&w, NRF_MSA, 0, 0, NULL); /* PP 10: ignored */
    nw_end(&w);
    lk = ndl_create(msg, NULL);
    CHECK(ndl_load(lk, "test", w.b, w.n, NDL_LOAD) == 0);
    CHECK(ndl_close(lk, &dom) == 0);
    CHECK_HEX(dom.start_address, A(9));
    done();
    rewind(msg);
    got = fread(text, 1, sizeof text - 1, msg);
    text[got] = '\0';
    CHECK(strcmp(text, "*** WARNING - Redefinition of Main Start Address = 1000000012B "
                       "ignored.\n") == 0);
    fclose(msg);
}

/* The language mask has one bit per language loaded, bit 31 for code 0 (LM 9040-9055).
 * Measured: 20000000H for PLANC alone, A0000000H for PLANC plus an assembly module. */
static void language_mask(void)
{
    begin_program(&w);
    nw_ldi(&w, 1, 0);
    nw_end(&w);
    nw_beg(&w, NRF_LANG_ASSEMBLY);
    nw_ldi(&w, 1, 0);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.language_mask, 0xA0000000u);
    CHECK_HEX(dom.msa_language, NRF_LANG_PLANC);
    done();

    begin_program(&w);
    nw_ldi(&w, 1, 0);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.language_mask, 0x20000000u);
    done();
}

/* ------------------------------------------------------------------------------------ */
/* Modules and files                                                                     */
/* ------------------------------------------------------------------------------------ */

/* Add the END group with a two-byte checksum of the module that starts at `beg`: the sum
 * of all bytes from BEG up to and including the END control byte (measured, link.c). */
static void end_with_checksum(nrf_writer *x, size_t beg, int spoil)
{
    unsigned sum = 0;
    size_t i;
    for (i = beg; i < x->n; i++)
    {
        sum += x->b[i];
    }
    sum += (NRF_END << 3) | 2;
    if (spoil)
    {
        sum++;
    }
    nw_group(x, NRF_END, 2, (sum & 0xFFFFu), NULL);
}

static void checksum_is_checked(void)
{
    begin_program(&w);
    nw_ldi(&w, 3, 0xA1A2A3);
    end_with_checksum(&w, 0, 0);
    CHECK(link_one(&w) == 0);
    done();

    begin_program(&w);
    nw_ldi(&w, 3, 0xA1A2A3);
    end_with_checksum(&w, 0, 1);
    expect_failure(&w, "checksum");
}

/* The checksum rule was measured on the real PLANC-LIB-F00 (its END group at 3A07H reads
 * 12 80 7F, and 807FH is the sum of the module's bytes up to and including the 12). That
 * file is not in the repository, so the rule is shown here on a module small enough to add
 * up by hand:
 *   0A 00 02 (BEG)  18 (MSA)  89 A1 (LDI)  12 (END control)
 *   0A + 00 + 02 + 18 + 89 + A1 + 12 = 0160H. */
static void checksum_by_hand(void)
{
    static const uint8_t good[] = {0x0A, 0x00, 0x02, 0x18, 0x89, 0xA1, 0x12, 0x01, 0x60};
    static const uint8_t bad[] = {0x0A, 0x00, 0x02, 0x18, 0x89, 0xA1, 0x12, 0x01, 0x61};
    lk = ndl_create(NULL, NULL);
    CHECK(ndl_load(lk, "good", good, sizeof good, NDL_LOAD) == 0);
    done();
    lk = ndl_create(NULL, NULL);
    CHECK(ndl_load(lk, "bad", bad, sizeof bad, NDL_LOAD) == -1);
    CHECK_CONTAINS(ndl_error(lk), "checksum");
    done();
}

/* A file may end with EOF or just stop after an END (measured: TRAP2.NRF has no EOF group
 * and the real linker loads it). Nothing after EOF is looked at. */
static void eof_ends_the_file(void)
{
    begin_program(&w);
    nw_ldi(&w, 1, 0xA1);
    nw_end(&w);
    nw_group(&w, NRF_EOF, 0, 0, NULL);
    nw_ldi(&w, 4, 0x12345678); /* rubbish after EOF */
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 5);
    done();
}

/*
 * The data load address is rounded up to a multiple of four before each module, and
 * before the trap area; the program address is not.
 *
 * MEASURED on ND Linker B01: these are the two files of the run in measurements.md section 5.
 * The real linker printed "Program: 10B  Data: 11B" after the first file and
 * "Program: 11B  Data: 15B" after the second, gave P2 = 7B, P3 = 10B (program), D2 = 10B,
 * D3 = 14B (data), put THA at 08000010H and wrote a data segment of 410H bytes.
 */
static void measured_data_alignment(void)
{
    static const uint8_t want_p[] = {0, 0, 0, 0, 0xA1, 0xA2, 0xA3, 0xB1, 0xC1};
    static const uint8_t want_d[] = {0, 0, 0, 0, 0x11, 0, 0, 0, 0x22, 0, 0, 0, 0x33, 0, 0, 0};
    uint32_t v = 0;

    /* File A: two modules. */
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_ldi(&w, 1, 0x11);
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_group(&w, NRF_MSA, 0, 0, NULL);
    nw_ldi(&w, 3, 0xA1A2A3);
    nw_end(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_group(&w, NRF_DDF, 0, 0, "D2");
    nw_ldi(&w, 1, 0x22);
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_group(&w, NRF_DEF, 0, 0, "P2");
    nw_ldi(&w, 1, 0xB1);
    nw_end(&w);
    /* File B: one module. */
    nw_reset(&w2);
    nw_beg(&w2, NRF_LANG_PLANC);
    nw_group(&w2, NRF_DMO, 0, 0, NULL);
    nw_group(&w2, NRF_DDF, 0, 0, "D3");
    nw_ldi(&w2, 1, 0x33);
    nw_group(&w2, NRF_PMO, 0, 0, NULL);
    nw_group(&w2, NRF_DEF, 0, 0, "P3");
    nw_ldi(&w2, 1, 0xC1);
    nw_end(&w2);

    lk = ndl_create(NULL, NULL);
    CHECK(ndl_load(lk, "A", w.b, w.n, NDL_LOAD) == 0);
    CHECK_HEX(ndl_program_address(lk), A(010));
    CHECK_HEX(ndl_data_address(lk), A(011));
    CHECK(ndl_load(lk, "B", w2.b, w2.n, NDL_LOAD) == 0);
    CHECK_HEX(ndl_program_address(lk), A(011));
    CHECK_HEX(ndl_data_address(lk), A(015));
    CHECK(ndl_close(lk, &dom) == 0);

    CHECK(ndl_symbol_value(lk, "P2", &v) == 1);
    CHECK_HEX(v, A(007));
    CHECK(ndl_symbol_value(lk, "P3", &v) == 1);
    CHECK_HEX(v, A(010));
    CHECK(ndl_symbol_value(lk, "D2", &v) == 1);
    CHECK_HEX(v, A(010));
    CHECK(ndl_symbol_value(lk, "D3", &v) == 1);
    CHECK_HEX(v, A(014));
    CHECK_HEX(dom.start_address, A(4));
    CHECK_HEX(dom.trap_handler_address, A(0x10));
    CHECK_HEX(dom.program_size, 9);
    CHECK_HEX(dom.data_size, 0x410);
    CHECK_BYTES(dom.program, want_p, 9);
    CHECK_BYTES(dom.data, want_d, 16);
    done();
}

/*
 * References and definitions across two modules of one file.
 *
 * MEASURED on ND Linker B01 (measurements.md section 7): the real linker made exactly these
 * program and data bytes from this file, with AB = 25B, BA = 26B, CD = 27B, DC = 4B (data),
 * ZZ = 10B (data), program size 18H and THA at 0800000CH.
 */
static void measured_references(void)
{
    static const uint8_t want_p[] = {0,    0,    0,    0,    0xA1,
                                     0x08, 0x00, 0x00, 0x16, /* REF BA */
                                     0x08, 0x00, 0x00, 0x15, /* REF AB */
                                     0x08, 0x00, 0x00, 0x15, /* REF AB */
                                     0x08, 0x00, 0x00, 0x04, /* DRF DC */
                                     0xB1, 0xB2, 0xB3};
    static const uint8_t want_d[] = {0, 0, 0, 0, 0x22, 0x22, 0x22, 0x22, 0x33, 0, 0, 0};

    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_group(&w, NRF_MSA, 0, 0, NULL);
    nw_ldi(&w, 1, 0xA1);
    nw_group(&w, NRF_REF, 0, 0, "BA");
    nw_group(&w, NRF_REF, 0, 0, "AB");
    nw_group(&w, NRF_REF, 0, 0, "AB");
    nw_group(&w, NRF_DRF, 0, 0, "DC");
    nw_end(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_group(&w, NRF_DDF, 0, 0, "DC");
    nw_ldi(&w, 4, 0x22222222);
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_group(&w, NRF_DEF, 0, 0, "AB");
    nw_ldi(&w, 1, 0xB1);
    nw_group(&w, NRF_DEF, 0, 0, "BA");
    nw_ldi(&w, 1, 0xB2);
    nw_group(&w, NRF_DEF, 0, 0, "CD");
    nw_ldi(&w, 1, 0xB3);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_group(&w, NRF_DDF, 0, 0, "ZZ");
    nw_ldi(&w, 1, 0x33);
    nw_end(&w);

    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 0x18);
    CHECK_HEX(dom.trap_handler_address, A(0x0C));
    CHECK_HEX(dom.data_size, 0x40C);
    CHECK_BYTES(dom.program, want_p, 0x18);
    CHECK_BYTES(dom.data, want_d, 12);
    done();
}

/* A module with LIB groups is loaded only if one of the symbols is referenced and not
 * defined (LM 8245). In a file without a fast load vector the modules are taken in file
 * order, once. */
static void lib_modules_load_only_when_wanted(void)
{
    uint32_t v = 0;
    begin_program(&w);
    nw_ldi(&w, 1, 0xA1);
    nw_group(&w, NRF_REF, 0, 0, "X");
    nw_end(&w);
    /* Wanted: X is referenced and undefined. LIBs in data mode, as PLANC-LIB has them. */
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_group(&w, NRF_LIB, 0, 0, "X");
    nw_group(&w, NRF_LIB, 0, 0, "X2");
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_group(&w, NRF_DEF, 0, 0, "X");
    nw_ldi(&w, 1, 0xB1);
    nw_group(&w, NRF_DEF, 0, 0, "X2");
    nw_ldi(&w, 1, 0xB2);
    nw_end(&w);
    /* Not wanted: nobody refers to Y. */
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_LIB, 0, 0, "Y");
    nw_group(&w, NRF_DEF, 0, 0, "Y");
    nw_ldi(&w, 4, 0xCCCCCCCC);
    nw_end(&w);
    /* Not wanted either: X is defined by now. */
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_LIB, 0, 0, "X");
    nw_group(&w, NRF_DEF, 0, 0, "X");
    nw_ldi(&w, 4, 0xDDDDDDDD);
    nw_end(&w);

    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 11); /* 4 + 1 + 4 + 1 + 1 */
    CHECK(ndl_symbol_value(lk, "X", &v) == 1);
    CHECK_HEX(v, A(9));
    CHECK(ndl_symbol_value(lk, "X2", &v) == 1);
    CHECK(ndl_symbol_value(lk, "Y", &v) == 0);
    CHECK_HEX(dom.program[5 + 3], 0x09); /* the REF got X */
    done();
}

/*
 * A library with a fast load vector (LM 8397), and a program that needs two passes over
 * it.
 *
 * MEASURED on ND Linker B01 (measurements.md section 8): these are the exact bytes of the two
 * files of that run. The library holds a message, the vector (A, B, N) and three modules:
 *
 *   module at 2BH: LIB A, DEF A, loads AA
 *   module at 37H: LIB B, DEF B, loads BB, REF A
 *   module at 46H: LIB N, DEF N, loads 99
 *
 * The program loads A1 and refers to B. In the first pass A is not wanted when its entry
 * is reached; B is, and loading B makes A wanted; a second pass loads A. N is never
 * wanted. The real linker printed "LIB-1" twice (once per pass), "Program: 17B", B = 11B,
 * A = 16B, and wrote the program bytes below.
 */
static const uint8_t vector_library[] = {
    0xC8, 0x06, 'L',  'I',  'B',  '-',  '1',  '$', /* MSG "LIB-1$"                */
    0xC4, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,      /* LBB 0, NUL: start of vector */
    0xC4, 0x00, 0x00, 0x00, 0x2B, 0x01, 'A',       /* LBB 2BH "A"                 */
    0xC4, 0x00, 0x00, 0x00, 0x37, 0x01, 'B',       /* LBB 37H "B"                 */
    0xC4, 0x00, 0x00, 0x00, 0x46, 0x01, 'N',       /* LBB 46H "N"                 */
    0xC4, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00,      /* LBB -1, NUL: end of vector  */
    0x0A, 0x00, 0x02,                              /* 2BH: BEG, PLANC             */
    0x20, 0x01, 'A',  0x28, 0x01, 'A',             /* LIB A, DEF A                */
    0x89, 0xAA, 0x10,                              /* LDI AA, END                 */
    0x0A, 0x00, 0x02,                              /* 37H: BEG, PLANC             */
    0x20, 0x01, 'B',  0x28, 0x01, 'B',             /* LIB B, DEF B                */
    0x89, 0xBB, 0x30, 0x01, 'A',  0x10,            /* LDI BB, REF A, END          */
    0x0A, 0x00, 0x02,                              /* 46H: BEG, PLANC             */
    0x20, 0x01, 'N',  0x28, 0x01, 'N',             /* LIB N, DEF N                */
    0x89, 0x99, 0x10                               /* LDI 99, END                 */
};
static const uint8_t vector_program[] = {
    0x0A, 0x00, 0x02, 0x18,           /* BEG, PLANC; MSA             */
    0x89, 0xA1, 0x30, 0x01, 'B', 0x10 /* LDI A1, REF B, END          */
};

static void measured_fast_load_vector(void)
{
    static const uint8_t want_p[] = {
        0,    0,    0,    0,    0xA1, 0x08, 0x00, 0x00, 0x09, /* REF B */
        0xBB,                                                 /* B, loaded in the first pass */
        0x08, 0x00, 0x00, 0x0E,                               /* its REF A */
        0xAA                                                  /* A, loaded in the second pass */
    };
    FILE *msg = tmpfile();
    char text[32];
    size_t got;
    uint32_t v = 0;

    CHECK(msg != NULL);
    lk = ndl_create(msg, NULL);
    CHECK(ndl_load(lk, "prog", vector_program, sizeof vector_program, NDL_LOAD) == 0);
    CHECK_HEX(ndl_program_address(lk), A(011));
    CHECK(ndl_load(lk, "lib", vector_library, sizeof vector_library, NDL_LOAD_LIBRARY) == 0);
    CHECK_HEX(ndl_program_address(lk), A(017));
    CHECK(ndl_close(lk, &dom) == 0);
    CHECK_HEX(dom.program_size, 15);
    CHECK_BYTES(dom.program, want_p, 15);
    CHECK(ndl_symbol_value(lk, "B", &v) == 1);
    CHECK_HEX(v, A(011));
    CHECK(ndl_symbol_value(lk, "A", &v) == 1);
    CHECK_HEX(v, A(016));
    CHECK(ndl_symbol_value(lk, "N", &v) == 0); /* not wanted, not loaded */
    done();

    /* The message in front of the vector, once per pass, with $ as a new line. */
    if (msg != NULL)
    {
        rewind(msg);
        got = fread(text, 1, sizeof text - 1, msg);
        text[got] = '\0';
        CHECK(strcmp(text, "LIB-1\nLIB-1\n") == 0);
        fclose(msg);
    }
}

/*
 * A module of a library with a fast load vector that runs to the end of the file, with no
 * END (link.c, "A MODULE THAT ENDS WITH THE FILE"; BUGS.md N8).
 *
 * MEASURED on ND Linker B01: tests/ndlink/order holds the program NZ.NRF (BEG, LDI A1,
 * REF ZZ, END), six libraries written by hand - a vector and one module "LIB ZZ, DEF ZZ,
 * LDI 11" with another tail each - and the domain file B01 wrote for each link
 * (OPEN-DOMAIN, LOAD NZ, SPECIAL-LOAD the library LIBRARY, CLOSE). The load address of the
 * area in use ends higher by the bytes of the last group, except behind LDN; the whole
 * files are compared, and the two load addresses with what B01 printed:
 *
 *     NVEND   ... LDI 31 32, END    Program: 14B  Data:  4B     (the module closed)
 *     NVLDN   ... LDN 21 22         Program: 14B  Data:  4B
 *     NVLDI2  ... LDI 31 32         Program: 16B  Data:  4B
 *     NVREF   ... REF ZZ            Program: 22B  Data:  4B
 *     NVAPA   ... APA 0             Program: 22B  Data:  4B
 *     NVLDI3  ... DMO, LDI 41 42 43 Program: 12B  Data: 12B
 *
 * These need no file from outside the repository. (The same with the real PLANC-LIB, whose
 * last module is such a one, is the link N8 of test_oracle.c.)
 */
static void measured_module_that_ends_with_the_file(void)
{
    static const struct
    {
        const char *library;
        uint32_t program;
        uint32_t data;
    } links[6] = {{"NVEND", 014, 04}, {"NVLDN", 014, 04}, {"NVLDI2", 016, 04},
                  {"NVREF", 022, 04}, {"NVAPA", 022, 04}, {"NVLDI3", 012, 012}};
    size_t nz_len = 0;
    uint8_t *nz = ntest_read_data("order/NZ.NRF", &nz_len);
    unsigned i;

    CHECK(nz != NULL);
    for (i = 0; nz != NULL && i < 6; i++)
    {
        char path[64];
        size_t lib_len = 0;
        size_t packed_len = 0;
        size_t len;
        uint8_t *lib;
        uint8_t *packed;
        uint8_t *file = NULL;
        FILE *f;

        snprintf(path, sizeof path, "order/%s.NRF", links[i].library);
        lib = ntest_read_data(path, &lib_len);
        snprintf(path, sizeof path, "order/%s.packed", links[i].library);
        packed = ntest_read_data(path, &packed_len);
        CHECK(lib != NULL);
        CHECK(packed != NULL);
        lk = ndl_create(NULL, NULL);
        if (lib != NULL && packed != NULL && lk != NULL)
        {
            /* made under nd500x: table segment 2, domain file segment 3 (ndlink's
             * default is SINTRAN III's 0 and 1, PLAN.md Q5) */
            CHECK(ndl_set_linker_segments(lk, LIT_ND500X_TABLE_SEGMENT, NDL_ND500X_FILE_SEGMENT) ==
                  0);
            CHECK(ndl_load(lk, "NZ", nz, nz_len, NDL_LOAD) == 0);
            CHECK(ndl_load(lk, links[i].library, lib, lib_len, NDL_LOAD_LIBRARY) == 0);
            CHECK_HEX(ndl_program_address(lk), A(links[i].program));
            CHECK_HEX(ndl_data_address(lk), A(links[i].data));
            CHECK(ndl_close(lk, &dom) == 0);
            len = dom_file_size(&dom);
            file = (uint8_t *)malloc(len);
            f = tmpfile();
            CHECK(file != NULL && f != NULL);
            if (file != NULL && f != NULL && dom_write(f, &dom) == 0 &&
                (rewind(f), fread(file, 1, len, f)) == len)
            {
                uint64_t diff = packed_differences(file, len, packed, packed_len, 3);
                if (diff != 0)
                {
                    printf("    %s: %" PRIu64 " bytes are not the real linker's\n",
                           links[i].library, diff);
                }
                CHECK(diff == 0);
            }
            else
            {
                CHECK(0);
            }
            if (f != NULL)
            {
                fclose(f);
            }
        }
        done();
        free(file);
        free(lib);
        free(packed);
    }
    free(nz);
}

/*
 * A fast load vector entry without a symbol (link.c, load_by_vector, "AN ENTRY WITHOUT A
 * SYMBOL"; BUGS.md N15, closed): its module is loaded in the first pass, whoever refers
 * to what, and the entries behind it are read as always.
 *
 * MEASURED on ND Linker B01: tests/ndlink/order holds three libraries written by hand
 * and the domain file B01 wrote for each, loaded behind a program of this folder with
 * SPECIAL-LOAD ... LIBRARY (plain LOAD gave the same files):
 *
 *     NUONE   start mark, the entry, end mark        behind NP (BEG, LDI A1, END):
 *             the module "LDI 55" is loaded: program A1 55, ends at 6B
 *     NUTWO   ... the entry, an entry ZZ, end mark   behind NZ (BEG, LDI A1, REF ZZ, END):
 *             A1, the address of ZZ, 55, 66 (the module of ZZ): 13B
 *     NULAST  ... the entry ZZ, the entry, end mark  behind NZ: A1, the address, 66, 55
 *
 * The whole files are compared.
 */
static void measured_vector_entry_without_a_symbol(void)
{
    static const struct
    {
        const char *library;
        const char *program;
        uint32_t ends;
    } links[3] = {{"NUONE", "NP", 06}, {"NUTWO", "NZ", 013}, {"NULAST", "NZ", 013}};
    unsigned i;

    for (i = 0; i < 3; i++)
    {
        char path[64];
        size_t prog_len = 0;
        size_t lib_len = 0;
        size_t packed_len = 0;
        size_t len;
        uint8_t *prog;
        uint8_t *lib;
        uint8_t *packed;
        uint8_t *file = NULL;
        FILE *f;

        snprintf(path, sizeof path, "order/%s.NRF", links[i].program);
        prog = ntest_read_data(path, &prog_len);
        snprintf(path, sizeof path, "order/%s.NRF", links[i].library);
        lib = ntest_read_data(path, &lib_len);
        snprintf(path, sizeof path, "order/%s.packed", links[i].library);
        packed = ntest_read_data(path, &packed_len);
        CHECK(prog != NULL && lib != NULL && packed != NULL);
        lk = ndl_create(NULL, NULL);
        if (prog != NULL && lib != NULL && packed != NULL && lk != NULL)
        {
            /* made under nd500x: table segment 2, domain file segment 3 (ndlink's
             * default is SINTRAN III's 0 and 1, PLAN.md Q5) */
            CHECK(ndl_set_linker_segments(lk, LIT_ND500X_TABLE_SEGMENT, NDL_ND500X_FILE_SEGMENT) ==
                  0);
            CHECK(ndl_load(lk, links[i].program, prog, prog_len, NDL_LOAD) == 0);
            CHECK(ndl_load(lk, links[i].library, lib, lib_len, NDL_LOAD_LIBRARY) == 0);
            CHECK_HEX(ndl_program_address(lk), A(links[i].ends));
            CHECK(ndl_close(lk, &dom) == 0);
            len = dom_file_size(&dom);
            file = (uint8_t *)malloc(len);
            f = tmpfile();
            CHECK(file != NULL && f != NULL);
            if (file != NULL && f != NULL && dom_write(f, &dom) == 0 &&
                (rewind(f), fread(file, 1, len, f)) == len)
            {
                uint64_t diff = packed_differences(file, len, packed, packed_len, 3);
                if (diff != 0)
                {
                    printf("    %s: %" PRIu64 " bytes are not the real linker's\n",
                           links[i].library, diff);
                }
                CHECK(diff == 0);
            }
            else
            {
                CHECK(0);
            }
            if (f != NULL)
            {
                fclose(f);
            }
        }
        done();
        free(file);
        free(prog);
        free(lib);
        free(packed);
    }
}

/*
 * A link that ends with names nobody defines makes one pass more over a library with a
 * vector, which loads nothing (link.c, load_by_vector, "WHEN ANOTHER PASS IS MADE"): the
 * message in front of the vector is printed twice. Seen in the text of ND Linker B01 for
 * the corpus program CHATCTST ("PLANC-LIB-F00" twice, 34 names left undefined). Here the
 * library of the measured vector case: the program refers to A and to NOBODY.
 */
static void undefined_names_make_one_more_pass(void)
{
    FILE *msg = tmpfile();
    char text[32];
    size_t got;

    begin_program(&w);
    nw_group(&w, NRF_REF, 0, 0, "A");
    nw_group(&w, NRF_REF, 0, 0, "NOBODY");
    nw_end(&w);
    CHECK(msg != NULL);
    lk = ndl_create(msg, NULL);
    CHECK(ndl_load(lk, "prog", w.b, w.n, NDL_LOAD) == 0);
    CHECK(ndl_load(lk, "lib", vector_library, sizeof vector_library, NDL_LOAD_LIBRARY) == 0);
    CHECK(ndl_close(lk, &dom) == 0);
    CHECK_HEX(dom.undefined, 1);
    CHECK_HEX(dom.program_size, 13); /* 4, two places, the module of A */
    done();
    if (msg != NULL)
    {
        rewind(msg);
        got = fread(text, 1, sizeof text - 1, msg);
        text[got] = '\0';
        CHECK(strcmp(text, "LIB-1\nLIB-1\n") == 0);
        fclose(msg);
    }
}

/*
 * LRF is carried out as REF (link.c, "LRF IS REF"; BUGS.md N4, closed).
 *
 * MEASURED on ND Linker B01: these are the groups of tests/ndlink/order/N4A.NRF, and the
 * program bytes, the size 17B and the one undefined entry are what B01 wrote and printed
 * ("BB................./pppp.......12B P01"). The whole domain file is compared by the
 * link N4A of test_oracle.c.
 */
static void measured_lrf_is_ref(void)
{
    static const uint8_t want_p[] = {
        0,    0,    0,    0,    0x11,
        0x08, 0x00, 0x00, 0x04,       /* LRF AA: defined, its value                    */
        0x22, 0x00, 0x00, 0x00, 0x00, /* LRF BB: not defined, the place waits          */
        0x33};
    const uint8_t *name;
    unsigned len;
    int data_symbol;
    char area;
    uint32_t offset;

    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_DEF, 0, 0, "AA");
    nw_ldi(&w, 1, 0x11);
    nw_group(&w, NRF_LRF, 0, 0, "AA");
    nw_ldi(&w, 1, 0x22);
    nw_group(&w, NRF_LRF, 0, 0, "BB");
    nw_ldi(&w, 1, 0x33);
    nw_end(&w);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 017);
    CHECK_BYTES(dom.program, want_p, sizeof want_p);
    CHECK_HEX(dom.undefined, 1);
    CHECK(ndl_undefined_at(lk, 0, &name, &len, &data_symbol, &area, &offset) == 1);
    CHECK_HEX(len, 2);
    CHECK_BYTES(name, "BB", 2);
    CHECK_HEX(offset, 012);
    CHECK(area == 'P' && data_symbol == 0);
    done();
}

/*
 * A REF with a numeric field of 1 to 3 bytes (BUGS.md N19; link.c, "A SHORT NUMERIC
 * FIELD").
 *
 * MEASURED on ND Linker B01: the groups below are those of the hand-made files N19O,
 * N19OU and N19OF of tests/ndlink/order (make-f-cases.py there), and the bytes are what
 * B01 wrote at 10203H of the program segment (docs/ndlink/measurements.md section 16).
 * Sixteen bytes EEH are loaded first and the load address set back over them, so the
 * bytes a reference leaves alone show. (Here the module has an MSA, the files have not;
 * that changes no byte of the segment.)
 */
static void short_fields_program(const char *sym, int define_after)
{
    unsigned i;
    begin_program(&w);
    nw_group(&w, NRF_SLA, 4, 0x08010203u, "");
    if (!define_after && strcmp(sym, "AA") == 0)
    {
        nw_group(&w, NRF_DEF, 0, 0, "AA");
    }
    for (i = 0; i < 4; i++)
    {
        nw_ldi(&w, 4, 0xEEEEEEEEu);
    }
    nw_group(&w, NRF_SLA, 4, 0x08010203u, "");
    nw_group(&w, NRF_REF, 1, 0x22, sym);
    nw_group(&w, NRF_REF, 2, 0x4455, sym);
    nw_group(&w, NRF_REF, 3, 0x778899, sym);
    if (define_after || strcmp(sym, "AA") != 0)
    {
        nw_group(&w, NRF_REF, 1, 0x81, sym);
    }
    nw_ldi(&w, 1, 0xBB);
    if (define_after)
    {
        nw_group(&w, NRF_SLA, 4, 0x08020000u, "");
        nw_group(&w, NRF_DEF, 0, 0, "AA");
        nw_ldi(&w, 1, 0xCC);
    }
    nw_end(&w);
}

static void measured_short_numeric_fields(void)
{
    /* N19O: AA = 08010203H defined first. Each place takes four bytes; only the first NL
     * are written: the top NL bytes of (AA << 8 * (4 - NL)) + the number, sign-extended. */
    static const uint8_t want_def[] = {0x03, 0xEE, 0xEE, 0xEE, 0x02, 0x03, 0xEE,
                                       0xEE, 0x01, 0x79, 0x8B, 0xEE, 0xBB};
    /* N19OU: ZZ never defined. The first NL bytes get the top NL bytes of the number,
     * sign-extended to four bytes (81H gives FFH). */
    static const uint8_t want_undef[] = {0x00, 0xEE, 0xEE, 0xEE, 0x00, 0x00, 0xEE, 0xEE, 0x00,
                                         0x77, 0x88, 0xEE, 0xFF, 0xEE, 0xEE, 0xEE, 0xBB};
    /* N19OF: AA = 08020000H defined after: the value is added to all four bytes. */
    static const uint8_t want_after[] = {0x08, 0xF0, 0xEE, 0xEE, 0x08, 0x02, 0xEE, 0xEE, 0x08,
                                         0x79, 0x88, 0xEE, 0x07, 0xF0, 0xEE, 0xEE, 0xBB};

    short_fields_program("AA", 0);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 0x10203u + 13u);
    if (dom.program_size >= 0x10203u + 13u)
    {
        CHECK_BYTES(dom.program + 0x10203u, want_def, sizeof want_def);
    }
    CHECK_HEX(dom.undefined, 0);
    done();

    short_fields_program("ZZ", 0);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 0x10203u + 17u);
    if (dom.program_size >= 0x10203u + 17u)
    {
        CHECK_BYTES(dom.program + 0x10203u, want_undef, sizeof want_undef);
    }
    CHECK_HEX(dom.undefined, 4);
    done();

    short_fields_program("AA", 1);
    CHECK(link_one(&w) == 0);
    CHECK_HEX(dom.program_size, 0x20001u);
    if (dom.program_size >= 0x10203u + 17u)
    {
        CHECK_BYTES(dom.program + 0x10203u, want_after, sizeof want_after);
    }
    CHECK_HEX(dom.undefined, 0);
    done();
}

/* A link that needs only one pass prints the message once (measured: the real linker
 * printed "PLANC-LIB-F00" once for TRAP2). Here the program refers to A only. */
static void one_pass_prints_the_message_once(void)
{
    FILE *msg = tmpfile();
    char text[32];
    size_t got;

    begin_program(&w);
    nw_group(&w, NRF_REF, 0, 0, "A");
    nw_end(&w);
    CHECK(msg != NULL);
    lk = ndl_create(msg, NULL);
    CHECK(ndl_load(lk, "prog", w.b, w.n, NDL_LOAD) == 0);
    CHECK(ndl_load(lk, "lib", vector_library, sizeof vector_library, NDL_LOAD_LIBRARY) == 0);
    CHECK(ndl_close(lk, &dom) == 0);
    CHECK_HEX(dom.program_size, 9);
    CHECK_HEX(dom.program[8], 0xAA);
    done();
    if (msg != NULL)
    {
        rewind(msg);
        got = fread(text, 1, sizeof text - 1, msg);
        text[got] = '\0';
        CHECK(strcmp(text, "LIB-1\n") == 0);
        fclose(msg);
    }
}

/* ------------------------------------------------------------------------------------ */
/* Links that must stop                                                                  */
/* ------------------------------------------------------------------------------------ */

/* A reference nobody defines: the domain is closed all the same, the place is counted and
 * named, and both parts of the segment are marked "insufficiently loaded" - as ND Linker
 * B01 does (link.c, ndl_close; the real files are compared whole in test_oracle.c). */
static void undefined_reference_is_counted_and_marked(void)
{
    uint8_t header[DOM_HEADER_BYTES];
    const uint8_t *name = NULL;
    unsigned len = 0;
    int data_symbol = 9;
    char area = 0;
    uint32_t offset = 0;

    begin_program(&w);
    nw_ldi(&w, 2, 0);
    nw_group(&w, NRF_REF, 0, 0, "#UTBY");
    nw_end(&w);
    lk = ndl_create(NULL, NULL);
    CHECK(ndl_load(lk, "test", w.b, w.n, NDL_LOAD) == 0);
    CHECK(ndl_close(lk, &dom) == 0);
    CHECK_HEX(dom.undefined, 1);
    CHECK(ndl_undefined_at(lk, 0, &name, &len, &data_symbol, &area, &offset) == 1);
    CHECK(len == 5 && name != NULL && memcmp(name, "#UTBY", 5) == 0);
    CHECK(data_symbol == 0);
    CHECK(area == 'P');
    CHECK_HEX(offset, 6); /* "#UTBY.../pppp...6B P01" in the list */
    CHECK(ndl_undefined_at(lk, 1, &name, &len, &data_symbol, &area, &offset) == 0);
    /* the place stays as it was loaded: nothing */
    CHECK_HEX(dom.program[6] | dom.program[7] | dom.program[8] | dom.program[9], 0);
    dom_build_header(&dom, header);
    /* a REF waits: the program part is marked, the data part is not (dom.c) */
    CHECK_HEX(header[DOM_OFF_SEGMENT_TABLE + DOM_SEGMENT_ENTRY + DOM_SEG_ATT + 1] & 1, 1);
    CHECK_HEX(
        header[DOM_OFF_SEGMENT_TABLE + DOM_SEGMENT_ENTRY + DOM_SEGMENT_PART + DOM_SEG_ATT + 1] & 1,
        0);
    done();
}

/* No module gives a main start address: FFFFFFFFH in the start address, FFH for its
 * language (measured on B01: tests/ndlink/order/LK05.packed, compared whole in
 * test_oracle.c). */
static void no_main_start_address(void)
{
    uint8_t header[DOM_HEADER_BYTES];

    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_ldi(&w, 1, 0);
    nw_end(&w);
    lk = ndl_create(NULL, NULL);
    CHECK(ndl_load(lk, "test", w.b, w.n, NDL_LOAD) == 0);
    CHECK(ndl_close(lk, &dom) == 0);
    CHECK_HEX(dom.undefined, 0);
    CHECK_HEX(dom.start_address, 0xFFFFFFFFu);
    dom_build_header(&dom, header);
    CHECK_HEX(header[DOM_OFF_STADDR], 0xFF);
    CHECK_HEX(header[DOM_OFF_LANGUAGE_MSAL], 0x20);
    CHECK_HEX(header[DOM_OFF_LANGUAGE_MSAL + 3], 0xFF);
    CHECK_HEX(header[DOM_OFF_SEGMENT_TABLE + DOM_SEGMENT_ENTRY + DOM_SEG_ATT + 1] & 1, 0);
    done();
}

/* Each of these is a point the manual leaves open, or a part that is not written yet.
 * BUGS.md lists them under the same numbers. The link must stop, not guess. */
static void open_points_stop_the_link(void)
{
    /* (N1, MIS ADD / SUB / MUL / DIV, N2, REP with count 0, N5, N6, N7, N8 without a
     * vector, N10 with a machine below 32, N11 and N12 are no refusals any more: each is
     * measured on ND Linker B01 and compared whole, tests/ndlink/order F1A to N12K.) */

    /* N1 that is left: a MIS operation before a reference with a numeric field of one to
     * three bytes. */
    begin_program(&w);
    nw_ldi(&w, 4, 0);
    nw_group(&w, NRF_DEF, 0, 0, "OPA");
    nw_group(&w, NRF_MIS, 1, NRF_MIS_ADD, NULL);
    nw_group(&w, NRF_REF, 1, 3, "OPA");
    nw_end(&w);
    expect_failure(&w, "N1");

    /* N3: common blocks - a data LIB with a size (LM 8247) ... */
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_FORTRAN);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_group(&w, NRF_LIB, 1, 8, "BLK");
    nw_end(&w);
    lk = ndl_create(NULL, NULL);
    /* the module is only loaded if BLK is wanted, so refer to it first */
    begin_program(&w2);
    nw_group(&w2, NRF_DRF, 0, 0, "BLK");
    nw_end(&w2);
    CHECK(ndl_load(lk, "p", w2.b, w2.n, NDL_LOAD) == 0);
    CHECK(ndl_load(lk, "f", w.b, w.n, NDL_LOAD) == -1);
    CHECK_CONTAINS(ndl_error(lk), "N3");
    done();
    /* ... and DDF with a size in FORTRAN, C, COBOL or PASCAL (LM 8303-8311). */
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_FORTRAN);
    nw_group(&w, NRF_MSA, 0, 0, NULL);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_group(&w, NRF_DDF, 1, 8, "BLK");
    nw_end(&w);
    expect_failure(&w, "N3");

    /* (N4, LRF, is no refusal any more: ND Linker B01 carries an LRF out as a REF - the
     * case "measured: LRF is carried out as REF" below.) */

    /* N9: debug information (LM 8396). */
    begin_program(&w);
    nw_group(&w, NRF_DBG, 0, 0, NULL);
    nw_end(&w);
    expect_failure(&w, "N9");

    /* N10 that is left: a BEG that names a target machine from 32 to 63 (the real
     * linker then writes a domain with no data part). */
    nw_reset(&w);
    nw_group(&w, NRF_BEG, 4, 0x00020420, NULL);
    nw_end(&w);
    expect_failure(&w, "N10");

    /* (N15, a fast load vector entry without a symbol, is no refusal any more: the case
     * "measured: a vector entry without a symbol" below.) */

    /* N12 that is left: a group behind the END of a module that ended in data mode. */
    begin_program(&w);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_end(&w);
    nw_ldi(&w, 1, 0);
    expect_failure(&w, "N12");
}

/* Things the manual forbids. */
static void illegal_files_stop_the_link(void)
{
    /* IHB: the compiler found errors (LM 8394). */
    begin_program(&w);
    nw_group(&w, NRF_IHB, 0, 0, NULL);
    nw_end(&w);
    expect_failure(&w, "IHB");

    /* (A BEG inside a module, "BEG - END may not be nested" (LM 8216), is accepted by the
     * real linker: tests/ndlink/order F1Q to F1T.) */

    /* Only LBB and MSG may stand outside BEG - END (LM 8216). */
    nw_reset(&w);
    nw_ldi(&w, 1, 0);
    expect_failure(&w, "outside BEG..END");

    /* "All LIBs in a module must appear immediately after the BEG" (LM 8243). */
    begin_program(&w);
    nw_ldi(&w, 1, 0);
    nw_group(&w, NRF_LIB, 0, 0, "LATE");
    nw_end(&w);
    expect_failure(&w, "LIB after other groups");

    /* (A LIB symbol "must be defined ... before the end of the module" (LM 8249): the
     * real linker loads a module that does not, with no message - tests/ndlink/order
     * F1O.) */

    /* NUL with a numeric field (LM 8149). */
    begin_program(&w);
    nw_group(&w, NRF_NUL, 1, 0, NULL);
    nw_end(&w);
    expect_failure(&w, "NUL group with NL");

    /* IL1 (LM 8421). */
    begin_program(&w);
    nw_group(&w, NRF_IL1, 0, 0, NULL);
    nw_end(&w);
    expect_failure(&w, "illegal control number");

    /* Loading at an address in another segment: only segment 1 is open. */
    begin_program(&w);
    nw_group(&w, NRF_SLA, 4, 0xF8000000u, "");
    nw_ldi(&w, 1, 0);
    nw_end(&w);
    expect_failure(&w, "segment 31");

    /* A group cut short by the end of the file. */
    begin_program(&w);
    nw_ldi(&w, 4, 0);
    w.n -= 2;
    expect_failure(&w, "ends inside a LDI group");

    /* Nothing loaded at all. */
    nw_reset(&w);
    expect_failure(&w, "nothing was loaded");
}

const ntest_case link_cases[] = {
    {"LDI and LDN load bytes", ldi_and_ldn_load_bytes},
    {"close allocates the trap area", close_allocates_the_trap_area},
    {"PMO, DMO, AJS move the pointers", pmo_dmo_ajs_move_the_pointers},
    {"APA and ADA store addresses", apa_and_ada_store_addresses},
    {"FMO and ADI patch loaded bytes", fmo_and_adi_patch_loaded_bytes},
    {"ADI carries between bytes", adi_carries_between_bytes},
    {"FMO in data mode patches data", fmo_in_data_mode_patches_data},
    {"SLA sets the load address", sla_sets_the_load_address},
    {"REP repeats one group", rep_repeats_one_group},
    {"REP repeats compound groups", rep_repeats_compound_groups},
    {"DEF and DDF values", def_and_ddf_values},
    {"REF before and after DEF", ref_before_and_after_def},
    {"DRF and DDF", drf_and_ddf},
    {"RMV frees a name", rmv_frees_a_name},
    {"MSA: the first one counts", msa_first_one_counts},
    {"MSA: the message about a second one", msa_second_one_message},
    {"language mask", language_mask},
    {"checksum is checked", checksum_is_checked},
    {"checksum by hand", checksum_by_hand},
    {"EOF ends the file", eof_ends_the_file},
    {"measured: data alignment", measured_data_alignment},
    {"measured: references across modules", measured_references},
    {"LIB modules load only when wanted", lib_modules_load_only_when_wanted},
    {"measured: fast load vector", measured_fast_load_vector},
    {"measured: LRF is carried out as REF", measured_lrf_is_ref},
    {"measured: REF with a numeric field of 1 to 3 bytes", measured_short_numeric_fields},
    {"measured: a vector entry without a symbol", measured_vector_entry_without_a_symbol},
    {"names left undefined make one more pass over a vector", undefined_names_make_one_more_pass},
    {"measured: a module of a vector library that ends with the file, without END",
     measured_module_that_ends_with_the_file},
    {"one pass prints the message once", one_pass_prints_the_message_once},
    {"undefined reference: counted, named, the domain marked",
     undefined_reference_is_counted_and_marked},
    {"no main start address", no_main_start_address},
    {"open points stop the link", open_points_stop_the_link},
    {"illegal files stop the link", illegal_files_stop_the_link},
    {NULL, NULL}};
