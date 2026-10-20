/*
 * emitnrf.h - write an nd500-as object (a.out) as one NRF module, so that the REAL ND
 * Linker B01 can link what our compiler made (docs/measurements/emit-nrf-2026-10-20.md).
 *
 * The object is read in the order the compiler wrote it (aorder.h) and each thing becomes
 * the group the real compiler writes for it:
 *
 *     text bytes, data bytes               LDI (1 to 7 bytes) or LDN (more), after PMO or DMO
 *     a global text symbol                 DEF name;  planc_start is the MSA group
 *     a global data symbol                 DDF name
 *     a field with an address in the text  APA, numeric = target - program position now
 *     a field with an address in the data  ADA, numeric = target - data position now
 *     a field that names an outside symbol REF (ndref_ and plain names) or DRF (nddrf_)
 *
 * The positions are those of the module (text and data each count from 0), as ADA and APA
 * are "the PP value plus the numeric value" and "the DP value plus ..." (LM 8375-8390).
 */
#ifndef NDLINK_EMITNRF_H
#define NDLINK_EMITNRF_H

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Make the NRF module of one nd500-as object.
 *
 * @param buf       the object file
 * @param len       its length
 * @param fname     its name, for messages
 * @param language  the language code of BEG (enum nrf_language)
 * @param out       on success a buffer from malloc with the NRF file; the caller frees it
 * @param outlen    its length
 * @param err       the reason on failure
 * @param errsz     size of err
 * @return 0, or -1 with the reason in err
 */
int ndl_emit_nrf(const uint8_t *buf, size_t len, const char *fname, unsigned language,
                 uint8_t **out, size_t *outlen, char *err, size_t errsz);

#endif /* NDLINK_EMITNRF_H */
