/*
 * test_nrfdump.c - the lines `ndlink --dump-nrf` prints (nrfdump.c).
 *
 * Each case writes a small NRF module with the writer in test_main.c, dumps it and
 * compares the WHOLE printed text with the lines the rules in nrfdump.h give.
 *
 * LM nnnn = ND Linker manual ND-860289-2 EN, line nnnn of its Markdown copy.
 */
#include <stdlib.h>

#include "nrfdump.h"
#include "ntest.h"

/* Dump w to a scratch file, return the text (to be freed) and the return value in *rc. */
static char *dump_text(const nrf_writer *w, int *rc)
{
    FILE *f = tmpfile();
    char *text;
    long size;

    if (f == NULL)
    {
        return NULL;
    }
    *rc = ndl_dump_nrf(w->b, w->n, f);
    size = ftell(f);
    if (size < 0 || fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }
    text = (char *)malloc((size_t)size + 1u);
    if (text == NULL || fread(text, 1, (size_t)size, f) != (size_t)size)
    {
        free(text);
        fclose(f);
        return NULL;
    }
    text[size] = '\0';
    fclose(f);
    return text;
}

/* Dump w and compare the whole text and the return value. */
static void check_dump(const nrf_writer *w, int want_rc, const char *want)
{
    int rc = 99;
    char *text = dump_text(w, &rc);
    CHECK(text != NULL);
    if (text == NULL)
    {
        return;
    }
    CHECK_HEX(rc, want_rc);
    if (strcmp(text, want) != 0)
    {
        printf("    got:\n%s    want:\n%s", text, want);
        ntest_failed_checks++;
    }
    free(text);
}

/* LDI loads its NL bytes, LDN its raw bytes, each at BP, and BP moves on by the count
 * (LM 8369, 8419). AJS moves BP (LM 8332). DMO chooses the data area (LM 8350). */
static void plain_bytes(void)
{
    static const uint8_t abc[] = {'A', 'B', 'C'};
    nrf_writer w;
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_ldi(&w, 2, 0x0C46);
    nw_ldn(&w, abc, 3);
    nw_group(&w, NRF_AJS, 1, 3, NULL);
    nw_ldi(&w, 1, 0x99);
    nw_group(&w, NRF_DMO, 0, 0, NULL);
    nw_ldi(&w, 1, 0x07);
    nw_end(&w);
    check_dump(&w, 0,
               "P 00000000 BYTES 0c 46\n"
               "P 00000002 BYTES 41 42 43\n"
               "P 00000008 BYTES 99\n"
               "D 00000000 BYTES 07\n");
}

/* ADA: "The PP (DP) value + the numeric value is stored into the next four bytes.
 * BP = BP + 4." (LM 8377-8378, 8382). DMO 4 sets DP to 4, so ADA 8 is data place 0CH. */
static void data_place(void)
{
    nrf_writer w;
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_DMO, 1, 4, NULL);
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_ldi(&w, 2, 0x0102);
    nw_group(&w, NRF_ADA, 1, 8, NULL);
    nw_ldi(&w, 1, 0x05);
    nw_end(&w);
    check_dump(&w, 0,
               "P 00000000 BYTES 01 02\n"
               "P 00000002 ADDR D 0000000c\n"
               "P 00000006 BYTES 05\n");
}

/* APA: PP + the number (LM 8377-8378). PMO 10H sets PP and BP to 10H (LM 8344), so
 * APA 30H stores program place 40H at 10H. */
static void program_place(void)
{
    nrf_writer w;
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_PMO, 1, 0x10, NULL);
    nw_group(&w, NRF_APA, 1, 0x30, NULL);
    nw_ldi(&w, 1, 0x05);
    nw_end(&w);
    check_dump(&w, 0,
               "P 00000010 ADDR P 00000040\n"
               "P 00000014 BYTES 05\n");
}

/* DEF with NL 0 is the name at PP (LM 8271), DDF with NL 0 at DP (LM 8302); with a
 * numeric field the number is printed as it is. */
static void label(void)
{
    nrf_writer w;
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_PMO, 1, 0x20, NULL);
    nw_group(&w, NRF_DEF, 0, 0, "PX");
    nw_group(&w, NRF_DMO, 1, 4, NULL);
    nw_group(&w, NRF_DDF, 0, 0, "DX");
    nw_group(&w, NRF_DEF, 2, 0x1234, "NX");
    nw_end(&w);
    check_dump(&w, 0,
               "DEF PX P 00000020\n"
               "DDF DX D 00000004\n"
               "DEF NX = 00001234\n");
}

/* REF with NL 0: the name in the next four bytes, the number 0 (LM 8280-8283). */
static void outside_program_name(void)
{
    nrf_writer w;
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_group(&w, NRF_REF, 0, 0, "XP");
    nw_ldi(&w, 1, 0x05);
    nw_end(&w);
    check_dump(&w, 0,
               "P 00000000 REF XP +0 4\n"
               "P 00000004 BYTES 05\n");
}

/* DRF with NL <> 0: the name plus the number in NL bytes (LM 8280-8285, 8313-8315).
 * The number is signed (LM 8115): FF FF FF FC is -4. NL 2 takes two bytes. */
static void outside_data_name_with_offset(void)
{
    nrf_writer w;
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_PMO, 0, 0, NULL);
    nw_group(&w, NRF_DRF, 4, 0xFFFFFFFCu, "XD");
    nw_group(&w, NRF_DRF, 2, 6, "XE");
    nw_ldi(&w, 1, 0x05);
    nw_end(&w);
    check_dump(&w, 0,
               "P 00000000 DRF XD -4 4\n"
               "P 00000004 DRF XE +6 2\n"
               "P 00000006 BYTES 05\n");
}

/* A group cut short by the end of the file: the dump stops with -1 and one line that
 * says where, and prints nothing for the cut group. */
static void short_group_fails(void)
{
    nrf_writer w;
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_ldi(&w, 1, 0x05);
    nw_group(&w, NRF_LDI, 4, 0x01020304, NULL);
    w.n -= 2; /* cut the LDI after two of its four bytes */
    check_dump(&w, -1,
               "P 00000000 BYTES 05\n"
               "NOT FOLLOWED: the file ends inside a group at 00000005\n");

    /* A REP whose next group is cut short. */
    nw_reset(&w);
    nw_beg(&w, NRF_LANG_PLANC);
    nw_group(&w, NRF_REP, 1, 2, NULL);
    nw_group(&w, NRF_REF, 0, 0, "XYZ");
    w.n -= 1;
    check_dump(&w, -1, "NOT FOLLOWED REP at 00000003\n");
}

const ntest_case nrfdump_cases[] = {{"plain bytes", plain_bytes},
                                    {"data place", data_place},
                                    {"place inside the program", program_place},
                                    {"label", label},
                                    {"outside program name", outside_program_name},
                                    {"outside data name with an offset",
                                     outside_data_name_with_offset},
                                    {"short group fails", short_group_fails},
                                    {NULL, NULL}};
