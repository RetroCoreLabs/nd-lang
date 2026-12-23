/*
 * nrf.h - reading one group of an NRF file (ND Relocatable Format).
 *
 * NRF is what the ND-500 compilers write and what the ND Linker loads. It is not a table
 * of bytes and symbols; it is a list of small orders to a loader ("load these bytes",
 * "here goes the address of #UTBY", "switch to the data area"). Each order is one GROUP.
 *
 * The specification is the ND Linker manual, ND-860289-2 EN, appendix D ("LM" below, with
 * the line number in the Markdown copy of the manual in the NDInsight repository). The
 * digest is NDInsight SINTRAN/File-Formats/NRF-FILE-FORMAT.md ("NRF.md" below).
 *
 * A group is (LM 8106-8117):
 *
 *     control byte | numeric field | symbolic field | (LDN only: raw bytes)
 *
 *   control byte    high 5 bits = control number, low 3 bits = NL, the length of the
 *                   numeric field in bytes (0 to 7). The bit order was checked against a
 *                   real file in NRF.md 22-37, and against the manual's own example at
 *                   LM 8121-8133: the first LBB of a vector is the byte 304B = control 30B
 *                   with NL 4.
 *   numeric field   NL bytes, most significant first, signed two's complement (LM 8115).
 *   symbolic field  only for the control numbers that have one: one length byte SL, then SL
 *                   bytes of name (LM 8117).
 *   LDN             the numeric field is a COUNT, and that many raw bytes follow the group
 *                   (LM 8417-8419; NRF.md 116 tells how a parser that missed this went wrong).
 *
 * BYTE LAYOUT OF ONE GROUP (every number most significant byte first)
 *
 *     offset   size  field            meaning
 *     0        1     control byte     bits 7..3 control number (enum nrf_control),
 *                                     bits 2..0 NL (see enum nrf_control_byte)
 *     1        NL    numeric field    0 to 7 bytes, signed; absent when NL is 0
 *     1+NL     1     SL               only if the control number has a symbolic field
 *     2+NL     SL    name             the symbol; any byte may be in it, it is not a C string
 *     after    N     raw bytes        LDN only: N is the numeric value (a count, unsigned)
 *
 * What the real files show (measured, docs/ndlink/measurements.md,
 * section 17 among them; 246 objects and 12 libraries read to the end):
 *
 *   - BEG has 2 numeric bytes (priority, language: 0 and 2 for PLANC) or 3 (the address
 *     length 4); none has more (enum nrf_beg_numeric).
 *   - END has NL = 0 in 1764 of the 1786 END groups of the 12 libraries and in all 250
 *     PLANC-500 G objects; the 22 others have NL = 2 and a checksum (enum nrf_end).
 *   - AJS has NO symbolic field (NRF.md and the manual's table disagree, see
 *     nrf_has_symbol).
 *   - LRF is carried out like REF by ND Linker B01 (link.c, NRF_LRF).
 *
 * WHERE THE OLD DOCUMENT IS WRONG. The digest NDInsight SINTRAN/File-Formats/
 * NRF-FILE-FORMAT.md reads 246 objects and 12 libraries to the last byte with its control
 * byte layout and its control number table, but three of its rows are wrong against the
 * real linker and the real files (docs/ndlink/measurements.md section 17.3):
 *   bug 3  END: the digest says the checksum is the two's complement of the byte sum. The
 *          stored bytes are the PLAIN sum, in 22 of 22 real END groups with NL = 2
 *          (ndlink link.c, check_checksum).
 *   bug 4  AJS: the digest says a symbol may follow. None does (nrf_has_symbol).
 *   bug 5  LRF: the digest says "stores zero if undefined". B01 treats LRF as REF, and an
 *          undefined name leaves an undefined entry, like a REF (link.c).
 *
 * This file holds the format and cuts a stream into groups (nrf_read_group). Writing groups
 * is in nrfout.h. What a group DOES when it is loaded is in the linker (src/ndtools/ndlink/link.c).
 */
#ifndef NDTOOLS_NRF_H
#define NDTOOLS_NRF_H

#include <stddef.h>
#include <stdint.h>

/*
 * The control byte, the first byte of every group (LM 8113; NRF.md 22-37). The bit order
 * was checked on a real file and on the manual's own example (LM 8121-8133: the byte 304B
 * is control 30B, which is LBB, with NL 4).
 *
 *     bit   7 6 5 4 3 | 2 1 0
 *           control   |  NL
 *           number    |
 */
enum nrf_control_byte
{
    NRF_CTRL_NL_MASK = 0x07,     /* bits 2..0: NL, the length of the numeric field   */
    NRF_CTRL_NUMBER_SHIFT = 3,   /* the control number sits above the three NL bits  */
    NRF_CTRL_NUMBER_MASK = 0x1F, /* 5 bits, after the shift: 32 control numbers      */
    NRF_NL_MAX = 7,              /* NL is 3 bits, so the numeric field has 7 bytes at most */
    NRF_NUM_SIGN_BIT = 0x80      /* bit 7 of the FIRST numeric byte is the sign bit  */
};

/* Build the control byte of a group from its control number and NL. */
#define NRF_CONTROL_BYTE(control, nl)                                                              \
    ((uint8_t)(((unsigned)(control) << NRF_CTRL_NUMBER_SHIFT) |                                    \
               ((unsigned)(nl) & NRF_CTRL_NL_MASK)))

/*
 * The numeric bytes of BEG, in order (LM 8155-8214). A byte that is not there counts as
 * zero. Measured: PLANC-500 G writes two bytes (0, 2); NC-LIB writes three
 * (the bytes 00 01 04); no real file has more than three.
 */
enum nrf_beg_numeric
{
    NRF_BEG_NUM_PRIORITY = 0,       /* 1st byte: real-time priority                       */
    NRF_BEG_NUM_LANGUAGE = 1,       /* 2nd byte: language code, enum nrf_language          */
    NRF_BEG_NUM_ADDRESS_LENGTH = 2, /* 3rd byte: address length, "must be 4, if used"
                                       (LM 8173)                                          */
    NRF_BEG_NUM_MACHINE = 3,        /* 4th byte: target machine; no real file has it      */
    NRF_BEG_NUM_OS = 4,             /* 5th byte: operating system; no real file has it    */
    NRF_BEG_ADDRESS_LENGTH = 4      /* the only address length there is: 4 bytes          */
};

/*
 * END (LM 8218-8229): the numeric length is the size of the checksum in bytes.
 * Measured in the 12 real libraries: 1764 of 1786 END groups have NL 0 (no test), 22 have
 * NL 2. The checksum is the plain 16-bit sum of the bytes from BEG to END (link.c).
 */
enum nrf_end
{
    NRF_END_NL_NO_TEST = 0, /* no checksum test is made (what the compilers write)   */
    NRF_END_NL_CHECKSUM = 2 /* a two-byte checksum, seen in 22 groups of the libraries */
};

/*
 * The control numbers. The manual numbers them in octal (LM 8433-8488), so they are
 * written in octal here too and can be compared with the manual by eye.
 */
enum nrf_control
{
    NRF_NUL = 000, /* group ignored; NL must be 0                      LM 8145-8149 */
    NRF_BEG = 001, /* begin module                                     LM 8151-8216 */
    NRF_END = 002, /* end module, with a checksum of NL bytes          LM 8218-8229 */
    NRF_MSA = 003, /* main start address                               LM 8231-8239 */
    NRF_LIB = 004, /* (S) library: load the module only if wanted      LM 8241-8259 */
    NRF_DEF = 005, /* (S) program symbol definition                    LM 8267-8274 */
    NRF_REF = 006, /* (S) program symbol reference                     LM 8276-8289 */
    NRF_LRF = 007, /* (S) library reference                            LM 8291-8295 */
    NRF_DDF = 010, /* (S) data symbol definition                       LM 8301-8311 */
    NRF_DRF = 011, /* (S) data symbol reference                        LM 8313-8315 */
    NRF_RMV = 012, /* (S) remove symbol from the symbol table          LM 8317-8321 */
    NRF_SLA = 013, /* (S) set load address                             LM 8323-8329 */
    NRF_AJS = 014, /* adjust the load address                          LM 8331-8334 */
    NRF_PMO = 015, /* set program mode                                 LM 8342-8346 */
    NRF_DMO = 016, /* set data mode                                    LM 8348-8352 */
    NRF_FMO = 017, /* (S) set free mode                                LM 8354-8361 */
    NRF_REP = 020, /* repeat the next group                            LM 8363-8365 */
    NRF_LDI = 021, /* load the NL numeric bytes                        LM 8367-8369 */
    NRF_ADI = 022, /* add the numeric value into NL bytes              LM 8371-8373 */
    NRF_APA = 023, /* store program address + numeric value            LM 8375-8378 */
    NRF_ADA = 024, /* store data address + numeric value               LM 8380-8390 */
    NRF_IHB = 025, /* execution inhibit: the compiler found errors     LM 8394      */
    NRF_EOF = 026, /* end of the NRF file                              LM 8395      */
    NRF_DBG = 027, /* start or end of debug information                LM 8396      */
    NRF_LBB = 030, /* (S) entry of the fast load vector of a library   LM 8397      */
    NRF_MSG = 031, /* (S) message to print while loading               LM 8398      */
    NRF_MIS = 032, /* miscellaneous; the numeric value is a subcontrol LM 8404-8415 */
    NRF_LDN = 033, /* load N raw bytes that follow the group           LM 8417-8419 */
    NRF_IL1 = 034, /* illegal                                          LM 8421-8431 */
    NRF_IL2 = 035,
    NRF_IL3 = 036,
    NRF_IL4 = 037
};

/* Subcontrol numbers of MIS, LM 8408-8415. */
enum nrf_mis
{
    NRF_MIS_CGR0 = 0, /* start of a compound group */
    NRF_MIS_CGR1 = 1, /* end of a compound group   */
    NRF_MIS_ADD = 2,
    NRF_MIS_SUB = 3,
    NRF_MIS_MUL = 4,
    NRF_MIS_DIV = 5
};

/* Language codes in the second numeric byte of BEG, LM 8158-8171. */
enum nrf_language
{
    NRF_LANG_ASSEMBLY = 0,
    NRF_LANG_FORTRAN = 1,
    NRF_LANG_PLANC = 2,
    NRF_LANG_COBOL = 3,
    NRF_LANG_PASCAL = 4,
    NRF_LANG_SIMULA = 5,
    NRF_LANG_ADA = 6,
    NRF_LANG_CORAL = 7,
    NRF_LANG_C = 8,
    NRF_LANG_BASIC = 9
};

/*
 * The "source languages" part of a domain header (LM 9040-9055) has one bit per language
 * code: bit 31 for code 0 (assembly) down to bit 22 for code 9 (BASIC). The linker sets
 * the bit of the language of every module it loads. Measured: 20000000H for a PLANC
 * program (code 2 -> bit 29), A0000000H for one that also took an assembly module
 * (code 0 -> bit 31). dom.h has the whole word (DOM_LANG_...).
 */
enum
{
    NRF_LANGUAGE_MASK_TOP_BIT = 31
};
#define NRF_LANGUAGE_MASK_BIT(language)                                                            \
    ((uint32_t)1 << (NRF_LANGUAGE_MASK_TOP_BIT - (unsigned)(language)))

/* One group, as cut out of the file. The pointers point into the file buffer. */
typedef struct nrf_group
{
    size_t offset;      /* where the control byte is in the file                      */
    size_t length;      /* bytes the whole group takes, raw LDN bytes included        */
    unsigned control;   /* enum nrf_control                                           */
    unsigned nl;        /* length of the numeric field, 0 to 7                        */
    const uint8_t *num; /* the NL numeric bytes, most significant first               */
    int64_t value;      /* the numeric field read as a signed number; 0 when NL is 0  */
    uint64_t uvalue;    /* the numeric field read as an unsigned number               */
    int has_sym;        /* 1 if this control number has a symbolic field              */
    unsigned sl;        /* length of the symbol, 0 to 255                             */
    const uint8_t *sym; /* the SL bytes of the symbol                                 */
    size_t nraw;        /* LDN only: how many raw bytes follow                        */
    const uint8_t *raw; /* LDN only: those bytes                                      */
} nrf_group;

/**
 * @brief Cut the group that starts at @p pos out of @p buf.
 *
 * @param buf  the file contents; the pointers in @p g point into it
 * @param len  number of bytes in @p buf
 * @param pos  offset of the control byte of the group
 * @param g    filled on success
 * @return 0 and @p g filled, or -1 if the group runs past the end of the buffer; then
 *         g->offset and g->control are still set so the caller can say where it was
 */
int nrf_read_group(const uint8_t *buf, size_t len, size_t pos, nrf_group *g);

/**
 * @brief Tell whether a control number has a symbolic field.
 *
 * These are the ones marked (S) in LM 8145-8419.
 *
 * @param control  the control number (enum nrf_control)
 * @return 1 if it has a symbolic field, 0 if not
 */
int nrf_has_symbol(unsigned control);

/**
 * @brief Give the three-letter name the manual uses for a control number.
 *
 * @param control  the control number (enum nrf_control)
 * @return the name, e.g. "LDN"; never NULL
 */
const char *nrf_control_name(unsigned control);

/**
 * @brief Give the name of a BEG language code.
 *
 * @param language  the language code (enum nrf_language)
 * @return the name, e.g. "PLANC"; "?" if the manual does not list it; never NULL
 */
const char *nrf_language_name(unsigned language);

#endif /* NDTOOLS_NRF_H */
