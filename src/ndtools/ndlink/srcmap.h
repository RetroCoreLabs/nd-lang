/*
 * srcmap.h - the source map of a linked domain (ndlink -m): which address of the domain is the
 * code of which source line, and where the routines and variables the stabs of planc -g name lie,
 * for the debugger of the nd500x emulator (its loader: nd500x src/ndlib/ndlib_symbols.c,
 * ndlib_map_load).
 *
 * The lines of the file, one entry each, the address in hexadecimal with 0x in front:
 *
 *     ; a comment
 *     FILE:LINE -> 0xADDRESS           an N_SLINE stab: the code of source line LINE starts here
 *     FUNC:NAME -> 0xADDRESS           an N_FUN stab: routine NAME starts here
 *     LOCAL:NAME:TYPE -> OFFSET        an N_LSYM stab of the FUNC line above it: a local at
 *                                      B + OFFSET (decimal), B the frame base of the routine
 *     GLOBAL:NAME:TYPE -> 0xADDRESS    an N_STSYM stab: a data-element of the module
 *
 * FILE is the name of the last N_SO stab in front of the line entry (planc -g writes one at the
 * top of the object, src/planc/be-nd500/emit.h nd500_emit_src). The forms FUNC, LOCAL and GLOBAL are
 * those of the ND-100 source map (src/ndtools/brf/aout2brf.c aout2brf_srcmap), with the ND-500 address.
 */
#ifndef NDLINK_SRCMAP_H
#define NDLINK_SRCMAP_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/**
 * @brief Write the source map lines of one nd500-as object, as it was loaded.
 *
 * @param out        where the lines go
 * @param buf        the object file
 * @param len        bytes in @p buf
 * @param text_base  the address its text was loaded at (the program address before the load)
 * @param data_base  the address its data was loaded at (the data address before the load,
 *                   moved up to a multiple of NDL_DATA_ALIGNMENT as ndl_load_aout moves it)
 * @param why        receives the reason on failure
 * @return the number of lines written, or -1 when the object cannot be read
 */
int ndl_srcmap_object(FILE *out, const uint8_t *buf, size_t len, uint32_t text_base,
                      uint32_t data_base, const char **why);

#endif /* NDLINK_SRCMAP_H */
