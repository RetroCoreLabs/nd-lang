/*
 * nrfdump.h - print what an NRF file loads, one line per load, for comparing two objects.
 *
 *     ndlink --dump-nrf OBJECT.NRF
 *
 * Made for tools/oracle/asm500-compare.py: the real ND-500 Assembler's NRF and the NRF that
 * `ndlink --emit-nrf` makes of an nd500-as object are dumped the same way, so the words the
 * linker fills in (a data or program address, an outside name) can be compared case by case.
 *
 * The groups are cut by nrf.c. Where each group loads is followed with the rules of the ND
 * Linker manual (ND-860289-2, appendix D, quoted in link.c at each group): PMO and DMO move
 * PP or DP and choose the area, LDI and LDN load bytes, APA and ADA store PP or DP plus the
 * number into four bytes, REF, DRF and LRF take four bytes (or NL), AJS moves the pointer,
 * REP repeats the next single group. Positions are counted from 0 at the start of the
 * module in each area (PP and DP start at 0 here; the linker adds where the module goes).
 *
 * Output lines (positions and numbers in hex):
 *
 *     P 0000001c BYTES 0c 46          bytes loaded at that place (P program, D data)
 *     P 00000020 ADDR P 00000040      APA: the address of program place 40 is stored here
 *     P 00000024 ADDR D 00000008      ADA: the address of data place 8 is stored here
 *     P 00000028 REF NAME +0 4        REF (or DRF, LRF): NAME + the number, in 4 bytes
 *     MIS ADD                         a MIS group (the next reference adds, and so on)
 *     DEF NAME P 00000010             DEF / DDF: a name and its place
 *     MSA P 00000000                  the main start address
 *
 * A group this dump does not follow (SLA, FMO, ADI, RMV, a REP of a compound group, DBG,
 * a nested BEG) is printed as "NOT FOLLOWED <name>" and the dump stops with an error: the
 * places after it would not be known.
 */
#ifndef NDLINK_NRFDUMP_H
#define NDLINK_NRFDUMP_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Dump the first module of buf to out. Returns 0, or -1 after a line that says why. */
int ndl_dump_nrf(const uint8_t *buf, size_t len, FILE *out);

#endif /* NDLINK_NRFDUMP_H */
