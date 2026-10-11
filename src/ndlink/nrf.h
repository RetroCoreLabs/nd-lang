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
 * This file only cuts the stream into groups. What a group DOES is in link.c.
 */
#ifndef NDLINK_NRF_H
#define NDLINK_NRF_H

#include <stddef.h>
#include <stdint.h>

/*
 * The control numbers. The manual numbers them in octal (LM 8433-8488), so they are
 * written in octal here too and can be compared with the manual by eye.
 */
enum nrf_control {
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
enum nrf_mis {
    NRF_MIS_CGR0 = 0, /* start of a compound group */
    NRF_MIS_CGR1 = 1, /* end of a compound group   */
    NRF_MIS_ADD  = 2,
    NRF_MIS_SUB  = 3,
    NRF_MIS_MUL  = 4,
    NRF_MIS_DIV  = 5
};

/* Language codes in the second numeric byte of BEG, LM 8158-8171. */
enum nrf_language {
    NRF_LANG_ASSEMBLY = 0,
    NRF_LANG_FORTRAN  = 1,
    NRF_LANG_PLANC    = 2,
    NRF_LANG_COBOL    = 3,
    NRF_LANG_PASCAL   = 4,
    NRF_LANG_SIMULA   = 5,
    NRF_LANG_ADA      = 6,
    NRF_LANG_CORAL    = 7,
    NRF_LANG_C        = 8,
    NRF_LANG_BASIC    = 9
};

/* One group, as cut out of the file. The pointers point into the file buffer. */
typedef struct nrf_group {
    size_t         offset;   /* where the control byte is in the file                      */
    size_t         length;   /* bytes the whole group takes, raw LDN bytes included        */
    unsigned       control;  /* enum nrf_control                                           */
    unsigned       nl;       /* length of the numeric field, 0 to 7                        */
    const uint8_t *num;      /* the NL numeric bytes, most significant first               */
    int64_t        value;    /* the numeric field read as a signed number; 0 when NL is 0  */
    uint64_t       uvalue;   /* the numeric field read as an unsigned number               */
    int            has_sym;  /* 1 if this control number has a symbolic field              */
    unsigned       sl;       /* length of the symbol, 0 to 255                             */
    const uint8_t *sym;      /* the SL bytes of the symbol                                 */
    size_t         nraw;     /* LDN only: how many raw bytes follow                        */
    const uint8_t *raw;      /* LDN only: those bytes                                      */
} nrf_group;

/*
 * Cut the group that starts at `pos` out of `buf` (which is `len` bytes long).
 * Returns 0 and fills `g`, or -1 if the group runs past the end of the buffer, in which
 * case `g->offset` and `g->control` are still set so the caller can say where it was.
 */
int nrf_read_group(const uint8_t *buf, size_t len, size_t pos, nrf_group *g);

/* 1 if the control number has a symbolic field - the ones marked (S) in LM 8145-8419. */
int nrf_has_symbol(unsigned control);

/* The three-letter name the manual uses, e.g. "LDN". Never NULL. */
const char *nrf_control_name(unsigned control);

/* The name of a BEG language code, e.g. "PLANC"; "?" if the manual does not list it. */
const char *nrf_language_name(unsigned language);

#endif /* NDLINK_NRF_H */
