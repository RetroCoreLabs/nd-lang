/*
 * linkinfo.h - the symbol table of ND Linker B01, kept the way B01 keeps it, and the link
 * information area of a domain file, which B01 writes straight out of that table.
 *
 * WHY THE TABLE IS KEPT BYTE FOR BYTE
 *
 * The link information of a real domain cannot be made from a list of names and values.
 * When B01 closes a domain it goes through its table and MOVES 274 BYTES for every entry
 * it saves - the 22B bytes of the entry head and room for the longest name there can be -
 * although the entry is only 22B + name length bytes long. The next entry then lies on top
 * of what was moved too much. Two things in the file follow from that and from nothing
 * else:
 *
 *   - after the end of the list (which the size in the header counts) come up to 252 bytes
 *     that lay behind the last entry in the linker's memory: other entries, whole, with
 *     their link to the next entry in the linker's own address space;
 *   - an entry that was made in a block of memory used before keeps bits the earlier use
 *     left there (the operation field of the byte after the name length).
 *
 * So the bytes of the area depend on where each entry lies in the linker's memory and on
 * what stood there before. This file therefore keeps the same memory: one byte array that
 * is the linker's table segment, the same 128 chains, the same lists of free blocks, and
 * every group that touches a symbol does to it what B01 does.
 *
 * WHERE EVERY RULE WAS READ
 *
 *   B01 nnnnn   the routine at address B00nnnnnH of LINKER-B01:DOM, read from its
 *               disassembly and followed in instruction traces of real links.
 *   LI n        docs/ndlink/link-information-format.md, section n: the real files the rule
 *               was checked on, byte for byte.
 *   LM nnnn     the ND Linker manual ND-860289-2 EN, line nnnn of the Markdown copy;
 *               appendix G (LM 9250-9325) is the layout of an entry.
 *
 * What is NOT done: BUGS.md, "ndlink", N14 (the rest of it) and N18.
 */
#ifndef NDLINK_LINKINFO_H
#define NDLINK_LINKINFO_H

#include <stddef.h>
#include <stdint.h>

/* ---- One entry (LM 9255-9325; LI 2). Numbers are stored most significant byte first. ---- */
#define LIT_OFF_ELINK  0u  /* 00B: address of the next entry, 0 at the end of a chain       */
#define LIT_OFF_SL     4u  /* 04B: length of the name                                       */
#define LIT_OFF_B5     5u  /* 05B: NLE (3 bits), OPER (3 bits), SAVE, one bit not used      */
#define LIT_OFF_IDENT  6u  /* 06B: language code of the module that made the entry          */
#define LIT_OFF_FLAGS  7u  /* 07B: OMIT SELECT GLOB DMPF CLAB DSYM DREF UDEF                */
#define LIT_OFF_VAL    8u  /* 10B: value; for an undefined entry the place that refers      */
#define LIT_OFF_SIZ    12u /* 14B: size of a common block; index in a start vector          */
#define LIT_OFF_RES    16u /* 20B: two bytes no routine read here ever writes               */
#define LIT_OFF_NAME   18u /* 22B: the name, SL bytes                                       */
#define LIT_ENTRY_HEAD 18u

/*
 * The byte at 05B. The manual's drawing (LM 9264-9267) puts NLE first. B01 numbers the bits
 * of the 32-bit word at 04B from the least significant end: SAVE is bit 17, the operation
 * field is bits 18 to 20, the numeric length bits 21 to 23 (B01 1F20A "W SETBI R.4,17";
 * B01 23B5E "W4 PUTBF R.4,18,3"; B01 18D07 "PUTBF R.4,21,3"). In the byte that is:
 */
#define LIT_B5_SAVE       0x02u /* "Save symbol in Link Info (close)" (LM 9308)            */
#define LIT_B5_OPER_LOW   0x0Cu /* the two low bits of OPER: all a definition writes       */
#define LIT_B5_OPER       0x1Cu /* OPER, three bits                                        */
#define LIT_B5_OPER_SHIFT 2u
#define LIT_OPER_NORMAL   4u    /* "normal", the fifth of ENUMERATION(add, substract,
                                   multiply, divide, normal) (LM 9297)                     */

/* The byte at 07B (LM 9284-9287, 9311-9318). Measured values: LI 3. */
#define LIT_FLAG_UDEF 0x01u /* "Undefined reference"                                       */
#define LIT_FLAG_DREF 0x02u /* "Data reference": the place that refers is in the data area */
#define LIT_FLAG_DSYM 0x04u /* "Data symbol (versus program s.)"                           */
#define LIT_FLAG_CLAB 0x08u /* a common block; ndlink makes none (BUGS.md N3)              */
#define LIT_FLAG_DMPF 0x10u /* the mark of the routine that prints a list of entries: "this
                               one is printed already" (B01 1ECD8; lit_list below)         */
/* The five low bits of 07B are what the list routine compares with the kind of entry it
 * was asked for (B01 1EBD7 "H2 := R.6, AND 1FH"; H at 06B is the bytes 06B and 07B). */
#define LIT_FLAG_KIND 0x1Fu

/* What B01 moves for every entry it writes: the head and a name of 256 bytes
 * (B01 08BAB "BY BMOVE IND(B.44),R2.0,274"). */
#define LIT_MOVE_BYTES 274u

/* B01 has 128 chains for the symbols of the domain: the exclusive-or of the bytes of the
 * name, modulo 128 (B01 1EF79). (Chains 128 to 383 are for the symbols of segments linked
 * to, which ndlink does not do.) */
#define LIT_CHAINS 128u

/*
 * The linker's table lies in a scratch segment of its own that it asks the monitor for
 * (B01 20488: monitor call 422B, "get scratch segment"), and the first entry is made at
 * byte 4 of it (B01 2047F). Under the nd500x emulator the monitor gives segment 2, so the
 * table starts at 10000004H - the address read in the instruction trace of every link
 * looked at and in the bytes after the list of every real domain (LI 5). A real SINTRAN
 * III gives segment 0: measured 2026-10-12, a link left behind the list of GEN19 is
 * 00000032H there and 10000032H under nd500x (LI 7; tests/ndlink/sintran). Which of the
 * two is the default is the owner's decision (BUGS.md, N14); lit_create and
 * lit_set_segment take either.
 */
#define LIT_DEFAULT_TABLE_SEGMENT 2u
#define LIT_FIRST_ENTRY_OFFSET    4u

typedef struct lit_table lit_table;

/* A new, empty table in segment `table_segment` of the linker. NULL if no memory. */
lit_table *lit_create(unsigned table_segment);
void       lit_destroy(lit_table *t);

/* Change the segment the table lies in. Only before the first entry is made: returns 0,
 * or -1 if the table is in use. */
int lit_set_segment(lit_table *t, unsigned table_segment);

/*
 * A REF or DRF group that named a symbol which is not defined (B01 23863).
 *
 *   data_symbol    0 for REF, 1 for DRF
 *   place          the full address of the bytes that refer
 *   place_in_data  1 if those bytes lie in the data area
 *   language       language code of the module
 *
 * Returns 0, or -1 if there is no memory.
 */
int lit_reference(lit_table *t, const uint8_t *name, unsigned len, int data_symbol,
                  uint32_t place, int place_in_data, unsigned language);

/*
 * A DEF (data_symbol 0) or DDF (1) group (B01 22F5F): the entries of the references that
 * waited for the symbol are taken out and their blocks freed, then the definition is
 * entered.
 *
 *   any_kind   1 only for an nd500-as object, whose outside references do not say which
 *              kind of symbol they want: waiting references of the other kind are taken
 *              out as well (BUGS.md, N18). 0 for NRF.
 *
 * Returns 0, or -1 if there is no memory.
 */
int lit_define(lit_table *t, const uint8_t *name, unsigned len, int data_symbol,
               uint32_t value, unsigned language, int any_kind);

/*
 * An RMV group (B01 23BE7): every entry with this name whose kind is the area in use -
 * program symbols while the program area is in use, data symbols otherwise - is taken out.
 * Returns the number of entries taken out.
 */
unsigned lit_remove(lit_table *t, const uint8_t *name, unsigned len, int data_symbol);

/*
 * The END of a module (B01 22CE7): every defined entry whose name starts with the byte
 * 1EH is taken out. `gone` is called for each with its name, before the block is freed;
 * it may be NULL.
 */
typedef void lit_gone(void *ctx, const uint8_t *name, unsigned len, int data_symbol);
void lit_end_module(lit_table *t, lit_gone *gone, void *ctx);

/*
 * One pass of the routine that prints a list of entries (B01 1EB5F), for the entries
 * whose byte 07B is `kind` (01H, 03H, 05H, 07H: the four sorts of undefined entry; 00H,
 * 06H, 0EH: the defined ones). `each` is called for every such entry, in the order B01
 * prints them: by name, or by value if `by_value` is set. The pass LEAVES A MARK in the
 * table - the bit DMPF of every entry it printed, and no DMPF anywhere else - and the mark
 * is written into the link information with the entry. `each` may be NULL.
 */
typedef void lit_listed(void *ctx, const uint8_t *name, unsigned len, unsigned kind,
                        uint32_t value);
void lit_list(lit_table *t, unsigned kind, int by_value, lit_listed *each, void *ctx);

/* Is there an entry with this name and kind, defined (1), only referred to (2), or none
 * (0)? The search B01 makes (B01 1F018): the first entry of the chain that fits. */
int lit_lookup(const lit_table *t, const uint8_t *name, unsigned len, int data_symbol);

/*
 * The link information area as B01 writes it when the domain is closed (B01 08A8A).
 *
 *   area_address  the address the first byte of the area has in the linker's address
 *                 space (the domain file is one of its segments)
 *   area_space    the bytes the area may take in the file
 *
 * On return *bytes (to be freed by the caller, NULL if there is nothing to write) holds
 * *nbytes bytes to be written from the start of the area, and *size is the size that goes
 * into the domain header - smaller than *nbytes, see the top of this file.
 * Returns 0; -1 if there is no memory; -2 if the list does not fit in the area.
 */
int lit_build(const lit_table *t, uint32_t area_address, uint32_t area_space,
              uint8_t **bytes, uint32_t *nbytes, uint32_t *size);

/* The address the next new block would get. For tests and for messages. */
uint32_t lit_next_address(const lit_table *t);

#endif /* NDLINK_LINKINFO_H */
