/*
 * ND Relocatable Format (NRF) - byte-level control-number table
 *
 * Source: <drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\NRF-FILE-FORMAT.md
 *         <drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\nrf-format.json
 *
 * NRF is the relocatable object-code format produced by ND-500(0) compilers
 * and assemblers (PLANC, FORTRAN, COBOL, PASCAL, ADA, C, MAC/ASSEMBLY) and
 * consumed by the old ND-500 Linkage-Loader (NLL) and the newer ND Linker.
 *
 * IMPORTANT: ND-500 is BIG-ENDIAN. Use byte-swap helpers when reading.
 *
 * Unlike a.out/DOM, NRF is not a fixed-offset struct format - it is a
 * *stream* of variable-length groups:
 *
 *     <control byte><numeric field (NL bytes)><symbolic field (optional)>
 *
 * where the control byte packs two bit-fields (VERIFIED against a real
 * compiler-produced file, nd-500-apf-lib-e.nrf, 2026-08-10 - see the .md's
 * "Validation" table for the three independent byte matches that confirmed
 * this):
 *
 *     control byte = (controlNumber << 3) | numericLength
 *
 *     bit:  7 6 5 4 3 | 2 1 0
 *           \_______/   \___/
 *          controlNumber  NL (numeric length, 0-7 bytes)
 *
 * This header holds only the byte-layout constants (control numbers,
 * language codes, symbol-type bits) - the equivalent of nd500/dom.h's
 * struct layout, just expressed as a stream grammar instead of fixed
 * offsets. The stream-walking logic lives in nrf_utils.h/.c.
 */

#ifndef ND500_NRF_H
#define ND500_NRF_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Read big-endian values from a byte pointer (same convention as nd500/dom.h) */
static inline uint16_t nrf_read16(const uint8_t *p) {
    return ((uint16_t)p[0] << 8) | p[1];
}

static inline uint32_t nrf_read32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

/*============================================================================
 * Control byte bit layout
 *============================================================================*/
#define NRF_CTL_NUMBER_SHIFT   3
#define NRF_CTL_NL_MASK        0x07u   /* low 3 bits: numeric length, 0-7 */
#define NRF_CTL_NUMBER_MASK    0x1Fu   /* control number after shifting down, 0-37 octal */

static inline uint8_t nrf_ctl_number(uint8_t control_byte) {
    return (uint8_t)((control_byte >> NRF_CTL_NUMBER_SHIFT) & NRF_CTL_NUMBER_MASK);
}

static inline uint8_t nrf_ctl_nl(uint8_t control_byte) {
    return (uint8_t)(control_byte & NRF_CTL_NL_MASK);
}

static inline uint8_t nrf_pack_ctl(uint8_t control_number, uint8_t nl) {
    return (uint8_t)((control_number << NRF_CTL_NUMBER_SHIFT) | (nl & NRF_CTL_NL_MASK));
}

/*============================================================================
 * Control numbers (decimal; octal value noted in comment - the manual's own
 * numbering is octal and skips 8/9, going 7 -> 10 -> 11 ...)
 * From nrf-format.json "controlNumbers".
 *============================================================================*/
typedef enum {
    NRF_NUL = 0,   /* 0 oct  - Ignored. NL must be 0. */
    NRF_BEG = 1,   /* 1 oct  - Start of module. */
    NRF_END = 2,   /* 2 oct  - End of module. */
    NRF_MSA = 3,   /* 3 oct  - Main start address. */
    NRF_LIB = 4,   /* 4 oct  - Library conditional-load symbol. (S) */
    NRF_DEF = 5,   /* 5 oct  - Program symbol definition. (S) */
    NRF_REF = 6,   /* 6 oct  - Program symbol reference. (S) */
    NRF_LRF = 7,   /* 7 oct  - Like REF, else stores zero. (S) */
    NRF_DDF = 8,   /* 10 oct - Data symbol definition. (S) */
    NRF_DRF = 9,   /* 11 oct - Data symbol reference. (S) */
    NRF_RMV = 10,  /* 12 oct - Remove symbol from loader table. (S) */
    NRF_SLA = 11,  /* 13 oct - Set load address. (S) */
    NRF_AJS = 12,  /* 14 oct - Adjust BP. */
    NRF_PMO = 13,  /* 15 oct - Set program mode. */
    NRF_DMO = 14,  /* 16 oct - Set data mode. */
    NRF_FMO = 15,  /* 17 oct - Set free mode. (S) */
    NRF_REP = 16,  /* 20 oct - Repeat next group N times. */
    NRF_LDI = 17,  /* 21 oct - Load NL immediate bytes at BP. */
    NRF_ADI = 18,  /* 22 oct - Add numeric value into NL bytes at BP. */
    NRF_APA = 19,  /* 23 oct - PP+numeric stored into next ADL bytes. */
    NRF_ADA = 20,  /* 24 oct - DP+numeric stored into next ADL bytes. */
    NRF_IHB = 21,  /* 25 oct - Execution inhibit (compile errors). */
    NRF_EOF = 22,  /* 26 oct - End of NRF file. */
    NRF_DBG = 23,  /* 27 oct - Debug start/stop marker. */
    NRF_LBB = 24,  /* 30 oct - Library module byte-pointer (aka LMB). (S) */
    NRF_MSG = 25,  /* 31 oct - Print symbolic field as message. (S) */
    NRF_MIS = 26,  /* 32 oct - Miscellaneous; NL field = subcontrol number. */
    NRF_LDN = 27,  /* 33 oct - Load N bytes immediately, no symbolic field. */
    NRF_IL1 = 28,  /* 34 oct - Illegal (reserved). */
    NRF_IL2 = 29,  /* 35 oct - Illegal (reserved). */
    NRF_IL3 = 30,  /* 36 oct - Illegal (reserved). */
    NRF_IL4 = 31,  /* 37 oct - Illegal (reserved). */
    NRF_CONTROL_COUNT = 32
} nrf_control_number_t;

/* MIS (26 dec / 32 oct) subcontrol numbers - numeric field carries this value */
typedef enum {
    NRF_MIS_CGR0 = 0,  /* Start of compound group (nestable, used with REP). */
    NRF_MIS_CGR1 = 1,  /* End of compound group (closes innermost level). */
    NRF_MIS_ADD  = 2,  /* Add next referenced symbol's value at BP. */
    NRF_MIS_SUB  = 3,  /* Subtract next referenced symbol's value at BP. */
    NRF_MIS_MUL  = 4,  /* Multiply value at BP by next referenced symbol. */
    NRF_MIS_DIV  = 5   /* Divide value at BP by next referenced symbol. */
} nrf_mis_subcontrol_t;

/* One row of the control-number table (name + whether a symbolic field follows) */
typedef struct {
    uint8_t     number;     /* decimal control number, 0-31 */
    const char *name;       /* short mnemonic, e.g. "BEG" */
    int         symbolic;   /* 1 if this control number carries a symbolic field */
} nrf_control_info_t;

/*
 * Full control-number table, decimal-indexed 0-31, transcribed from
 * nrf-format.json "controlNumbers" (JSON is the canonical source per the
 * task that created this file - keep this table in sync with it, not with
 * a second hand-count of the .md).
 */
static const nrf_control_info_t nrf_control_table[NRF_CONTROL_COUNT] = {
    { NRF_NUL, "NUL", 0 },
    { NRF_BEG, "BEG", 0 },
    { NRF_END, "END", 0 },
    { NRF_MSA, "MSA", 0 },
    { NRF_LIB, "LIB", 1 },
    { NRF_DEF, "DEF", 1 },
    { NRF_REF, "REF", 1 },
    { NRF_LRF, "LRF", 1 },
    { NRF_DDF, "DDF", 1 },
    { NRF_DRF, "DRF", 1 },
    { NRF_RMV, "RMV", 1 },
    { NRF_SLA, "SLA", 1 },
    { NRF_AJS, "AJS", 0 },
    { NRF_PMO, "PMO", 0 },
    { NRF_DMO, "DMO", 0 },
    { NRF_FMO, "FMO", 1 },
    { NRF_REP, "REP", 0 },
    { NRF_LDI, "LDI", 0 },
    { NRF_ADI, "ADI", 0 },
    { NRF_APA, "APA", 0 },
    { NRF_ADA, "ADA", 0 },
    { NRF_IHB, "IHB", 0 },
    { NRF_EOF, "EOF", 0 },
    { NRF_DBG, "DBG", 0 },
    { NRF_LBB, "LBB", 1 },
    { NRF_MSG, "MSG", 1 },
    { NRF_MIS, "MIS", 0 },
    { NRF_LDN, "LDN", 0 },
    { NRF_IL1, "IL1", 0 },
    { NRF_IL2, "IL2", 0 },
    { NRF_IL3, "IL3", 0 },
    { NRF_IL4, "IL4", 0 },
};

/* BEG numeric-field byte 2 (index 1, 0-based) - language code, from nrf-format.json "languageCodes" */
typedef struct {
    uint8_t     code;
    const char *name;
} nrf_language_info_t;

#define NRF_LANGUAGE_COUNT 10
static const nrf_language_info_t nrf_language_table[NRF_LANGUAGE_COUNT] = {
    { 0, "ASSEMBLY" },
    { 1, "FORTRAN" },
    { 2, "PLANC" },
    { 3, "COBOL" },
    { 4, "PASCAL" },
    { 5, "SIMULA" }, /* newer Linker-manual revision only */
    { 6, "ADA" },    /* newer Linker-manual revision only */
    { 7, "CORAL" },  /* newer Linker-manual revision only */
    { 8, "C" },      /* newer Linker-manual revision only */
    { 9, "BASIC" },  /* newer Linker-manual revision only */
};

/* Symbol type bits (CW), as tracked by the loader's in-memory symbol table
 * and mirrored in DESCRIPTION-FILE:DESC's Symbol Entry CW byte. */
#define NRF_CW_UDEF   (1u << 0)  /* false = undefined element */
#define NRF_CW_DREF   (1u << 1)  /* false = program ref, true = data ref */
#define NRF_CW_DSYM   (1u << 2)  /* false = program label, true = data label */
#define NRF_CW_CLAB   (1u << 3)  /* true = common label */
#define NRF_CW_DMPF   (1u << 4)  /* true = symbol is written (list handling) */
#define NRF_CW_GLOB   (1u << 5)  /* true = symbol survives a loader-table save */
#define NRF_CW_SELECT (1u << 6)  /* true = module must be loaded */
#define NRF_CW_OMIT   (1u << 7)  /* true = module must not be loaded */

/* Look up a control number's table row; returns NULL if out of range (control
 * numbers are always 0-31 since the field is 5 bits, so this only guards
 * against caller misuse). */
static inline const nrf_control_info_t *nrf_control_lookup(uint8_t control_number) {
    if (control_number >= NRF_CONTROL_COUNT) return NULL;
    return &nrf_control_table[control_number];
}

/* Look up a BEG language code's name; returns "UNKNOWN" if out of table range
 * (the field is a full byte, so out-of-range values are possible in the wild). */
static inline const char *nrf_language_name(uint8_t code) {
    if (code >= NRF_LANGUAGE_COUNT) return "UNKNOWN";
    return nrf_language_table[code].name;
}

#ifdef __cplusplus
}
#endif

#endif /* ND500_NRF_H */
