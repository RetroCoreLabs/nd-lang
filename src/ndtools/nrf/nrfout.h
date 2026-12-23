/*
 * nrfout.h - writing NRF groups (ND Relocatable Format, the object format of the ND-500
 * compilers and the ND Linker). The format, the control numbers and the reader are in
 * nrf.h; this file only WRITES.
 *
 * This is the one NRF writer of nd-lang. It knows the format and nothing else: no a.out,
 * no PLANC, no linker. A program that makes ND-500 objects (ndlink --emit-nrf today, an
 * assembler perhaps later) builds a module with these calls, in the order the groups go
 * into the file, and takes the bytes at the end.
 *
 *     nrf_out o;
 *     nrf_out_init(&o);
 *     nrf_out_beg(&o, NRF_LANG_PLANC);           BEG, priority 0, language
 *     nrf_out_mode(&o, NRF_MODE_DATA);           DMO (nothing if already in data mode)
 *     nrf_out_load(&o, bytes, n);                LDI (1 to 7 bytes) or LDN (8 to 255)
 *     nrf_out_group(&o, NRF_DDF, 0, 0, name, sl); any other group
 *     nrf_out_end(&o);                           END without a checksum
 *     buf = nrf_out_take(&o, &len);              the file; the caller frees it
 *
 * Every call returns NRF_OUT_OK (0) or a negative code (enum nrf_out_result). After a
 * failure the bytes written so far stay in the buffer; nrf_out_free gives them back.
 *
 * The rules each call follows are those measured on the real files (PLANC-500 G objects and
 * the ND libraries); the evidence is written at each function. The group layout is in nrf.h
 * ("BYTE LAYOUT OF ONE GROUP").
 */
#ifndef NDTOOLS_NRFOUT_H
#define NDTOOLS_NRFOUT_H

#include <stddef.h>
#include <stdint.h>

#include "nrf.h"

/* What a call returns. */
enum nrf_out_result
{
    NRF_OUT_OK = 0,
    NRF_OUT_NO_MEMORY = -1, /* the buffer could not grow                                  */
    NRF_OUT_BAD_GROUP = -2  /* NL over 7, a name over 255 bytes, a load of 0 or over 255
                               bytes, a numeric value that does not fit its NL, or a name
                               given to a group that has no symbolic field                */
};

/* The load mode the stream is in: the last PMO or DMO written (LM 8342-8352). BEG starts a
 * module with no mode yet. FMO does not change it: the real compiler's patch sequence
 * PMO, FMO, ADI is followed by the mode it was in (ndlink emitnrf.c, flush_pending). */
enum nrf_mode
{
    NRF_MODE_NONE = -1,
    NRF_MODE_PROGRAM = 0,
    NRF_MODE_DATA = 1
};

enum nrf_out_limits
{
    NRF_OUT_LOAD_MAX = 255,          /* LDN with a one-byte count, the only form measured  */
    NRF_OUT_LDI_MAX = NRF_NL_MAX,    /* LDI: the bytes ARE the numeric field, 7 at most    */
    NRF_OUT_REP_NL1_MAX = 127,       /* REP count up to this: NL 1; above it: NL 4         */
    NRF_GROUP_HEAD_MAX = 1 + NRF_NL_MAX + 1 + 255 /* longest group, LDN raw bytes not counted */
};

/* An NRF stream being written. The fields may be read; change them only through the calls. */
typedef struct nrf_out
{
    uint8_t *buf; /* the bytes so far (malloc), NULL while empty */
    size_t len;   /* bytes in buf                                */
    size_t cap;   /* room in buf                                 */
    int mode;     /* enum nrf_mode                               */
} nrf_out;

/**
 * @brief Encode one group into @p dst (no allocation; the one encoder of the format).
 *
 * The control byte, NL numeric bytes holding @p value most significant first (two's
 * complement), and, if @p symbolic is not zero, the length byte SL and the SL name bytes.
 *
 * @param dst       room for NRF_GROUP_HEAD_MAX bytes
 * @param control   the control number (enum nrf_control)
 * @param nl        the length of the numeric field, 0 to 7
 * @param value     the numeric value; only its low 8*NL bits are written
 * @param sym       the name bytes (any byte; not a C string); may be NULL when @p sl is 0
 * @param sl        the length of the name, 0 to 255
 * @param symbolic  1 to write the symbolic field, 0 not to. nrf_out_group passes
 *                  nrf_has_symbol(control); a test that builds a broken group may pass
 *                  something else.
 * @return the number of bytes written, or 0 if @p nl or @p sl is out of range
 */
size_t nrf_encode_group(uint8_t *dst, unsigned control, unsigned nl, int64_t value,
                        const uint8_t *sym, unsigned sl, int symbolic);

/**
 * @brief Start an empty stream with no mode.
 * @param o  the stream
 */
void nrf_out_init(nrf_out *o);

/**
 * @brief Give back the buffer of a stream and make it empty again.
 * @param o  the stream
 */
void nrf_out_free(nrf_out *o);

/**
 * @brief Take the bytes written; the stream is empty afterwards.
 * @param o    the stream
 * @param len  set to the number of bytes
 * @return the buffer (malloc; the caller frees it), NULL if nothing was written
 */
uint8_t *nrf_out_take(nrf_out *o, size_t *len);

/**
 * @brief Append raw bytes (the bytes behind an LDN group, or a group built elsewhere).
 * @param o  the stream
 * @param p  the bytes
 * @param n  how many
 * @return NRF_OUT_OK or NRF_OUT_NO_MEMORY
 */
int nrf_out_bytes(nrf_out *o, const uint8_t *p, size_t n);

/**
 * @brief Append one group. The symbolic field is written exactly when the control number
 *        has one (nrf_has_symbol); a group with one and no name gets SL = 0 (the FMO of the
 *        real compiler's patch sequence is FMO with NL 4 and SL 0). PMO and DMO set the mode,
 *        BEG clears it.
 * @param o        the stream
 * @param control  the control number (enum nrf_control)
 * @param nl       the numeric length, 0 to 7
 * @param value    the numeric value; must fit in NL bytes as a signed or an unsigned number
 * @param sym      the name (any byte); NULL when @p sl is 0
 * @param sl       its length, 0 to 255; must be 0 for a group without a symbolic field
 * @return NRF_OUT_OK, NRF_OUT_NO_MEMORY or NRF_OUT_BAD_GROUP
 */
int nrf_out_group(nrf_out *o, unsigned control, unsigned nl, int64_t value, const uint8_t *sym,
                  unsigned sl);

/**
 * @brief Switch to program or data mode: PMO or DMO, nothing if the stream is in it already.
 * @param o     the stream
 * @param mode  NRF_MODE_PROGRAM or NRF_MODE_DATA
 * @return NRF_OUT_OK, NRF_OUT_NO_MEMORY or NRF_OUT_BAD_GROUP (another mode)
 */
int nrf_out_mode(nrf_out *o, int mode);

/**
 * @brief Load 1 to 255 bytes at the position of the current mode.
 *
 * 1 to 7 bytes are one LDI whose numeric field is the bytes; 8 to 255 are one LDN with a
 * one-byte count and the bytes behind it. Measured: every LDN of the real files (31862 in
 * the libraries, 320 in the objects) has a one-byte count, and a two-byte count was seen to
 * load nothing under ND Linker B01 (docs/measurements/emit-nrf-2026-10-20.md). A longer run
 * is the caller's to cut.
 *
 * @param o  the stream
 * @param p  the bytes
 * @param n  1 to 255
 * @return NRF_OUT_OK, NRF_OUT_NO_MEMORY or NRF_OUT_BAD_GROUP
 */
int nrf_out_load(nrf_out *o, const uint8_t *p, size_t n);

/**
 * @brief Declared storage of @p n zero bytes: REP n, then LDI of one zero byte.
 *
 * The numeric field of REP is one byte up to 127 and four bytes from 128 (measured in 1115
 * REP groups of the real PLANC-500 G objects: 1 to 108 with NL 1, 128 to 1604 with NL 4).
 * The caller sets the mode first (the real compiler writes REP in data mode).
 *
 * @param o  the stream
 * @param n  the number of bytes, 1 or more
 * @return NRF_OUT_OK, NRF_OUT_NO_MEMORY or NRF_OUT_BAD_GROUP (n is 0)
 */
int nrf_out_storage(nrf_out *o, uint32_t n);

/**
 * @brief BEG of a module: two numeric bytes, priority 0 and the language (enum
 *        nrf_beg_numeric; the form every PLANC-500 G object has). The mode is cleared.
 * @param o         the stream
 * @param language  the language code (enum nrf_language), 0 to 9
 * @return NRF_OUT_OK, NRF_OUT_NO_MEMORY or NRF_OUT_BAD_GROUP
 */
int nrf_out_beg(nrf_out *o, unsigned language);

/**
 * @brief END of a module with NL 0, no checksum test (enum nrf_end; what the compilers
 *        write: all 250 PLANC-500 G objects measured).
 * @param o  the stream
 * @return NRF_OUT_OK or NRF_OUT_NO_MEMORY
 */
int nrf_out_end(nrf_out *o);

/**
 * @brief BEG of a LIBRARY module: BEG, DMO, then one LIB group (NL 0) per name, in the
 *        order given. The mode is data afterwards.
 *
 * Measured on PLANC-500 G, 2026-12-23 (docs/measurements/nd500-object-path-analysis-2026-12-22.md
 * section 6): under $LIBRARY-MODE ON a module that exports starts BEG, DMO, LIB per name of
 * its EXPORT list in the order of that list (EXPORT xb, xr, xa gives LIB XB, LIB XR, LIB XA,
 * routines and data alike), and only then its definitions. Under $MODULE-LIBRARY-MODE ON
 * each routine module starts BEG, DMO, LIB MAIN, PMO, DEF MAIN@QG15 (probe QG15): the LIB
 * name is the plain name, the definition carries @MODULE; the caller gives the names.
 *
 * @param o         the stream
 * @param language  the language code (enum nrf_language)
 * @param names     the names (any bytes), @p n of them
 * @param lens      their lengths, 1 to 255 each
 * @param n         how many; 0 writes BEG and DMO only
 * @return NRF_OUT_OK, NRF_OUT_NO_MEMORY or NRF_OUT_BAD_GROUP (a name of length 0 or over
 *         255; nothing is written then)
 */
int nrf_out_beg_library(nrf_out *o, unsigned language, const uint8_t *const *names,
                        const unsigned *lens, size_t n);

/**
 * @brief The text of a result code, for a message.
 * @param rc  enum nrf_out_result
 * @return never NULL
 */
const char *nrf_out_result_text(int rc);

#endif /* NDTOOLS_NRFOUT_H */
