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

/*
 * ONE ENTRY, BYTE BY BYTE (LM 9255-9325; LI 2). Numbers are stored most significant byte
 * first. The offsets are in hex; the manual's octal in brackets. The head is 18 bytes (22B),
 * the name follows it; an entry in the file is LIT_ENTRY_HEAD + SL bytes long.
 *
 *     offset  size  field   meaning
 *     00H (00B)  4  ELINK   address of the next entry of the chain, 0 at the end. In the
 *                           file the address of the next entry IN THE FILE, in the address
 *                           space of the linker (lit_build)
 *     04H (04B)  1  SL      length of the name, 0 to 255
 *     05H (05B)  1  B5      SAVE, OPER, NLE bits (see below)
 *     06H (06B)  1  IDENT   language code of the module that made the entry (enum
 *                           nrf_language)
 *     07H (07B)  1  FLAGS   OMIT SELECT GLOB DMPF CLAB DSYM DREF UDEF (LIT_FLAG_*)
 *     08H (10B)  4  VAL     value; for an undefined entry the address of the place that
 *                           refers
 *     0CH (14B)  4  SIZ     size of a common block; index in a start vector (0 here)
 *     10H (20B)  2  RES     two bytes no routine read ever writes (they keep what the
 *                           block held before)
 *     12H (22B)  SL NAME    the name, any bytes, not a C string
 *
 * WHERE THE OLD DOCUMENT IS RIGHT. The old linker's :LINK entry (NDInsight SINTRAN/
 * File-Formats/LINK-FILE-FORMAT.md) is this entry in a fixed 32-byte cell with the SAME
 * flag bits (UDEF 01H, DSYM 04H, DMPF 10H; 1EH = common block, 11H = undefined): its
 * section 4 is right for B01 too (docs/ndinsight-format-review.md section 3 fact 7, and
 * docs/ndlink/link-information-format.md section 12). Decoded 4a of that document was
 * re-run on 11 sample files: 10 of 10 conform. No document bug was found there.
 */
#define LIT_OFF_ELINK  0u  /* 00B: address of the next entry, 0 at the end of a chain       */
#define LIT_OFF_SL     4u  /* 04B: length of the name                                       */
#define LIT_OFF_B5     5u  /* 05B: NLE (3 bits), OPER (3 bits), SAVE, one bit not used      */
#define LIT_OFF_IDENT  6u  /* 06B: language code of the module that made the entry          */
#define LIT_OFF_FLAGS  7u  /* 07B: OMIT SELECT GLOB DMPF CLAB DSYM DREF UDEF                */
#define LIT_OFF_VAL    8u  /* 10B: value; for an undefined entry the place that refers      */
#define LIT_OFF_SIZ    12u /* 14B: size of a common block; index in a start vector          */
#define LIT_OFF_RES    16u /* 20B: two bytes no routine read here ever writes               */
#define LIT_OFF_NAME   18u /* 22B: the name, SL bytes                                       */
#define LIT_ENTRY_HEAD 18u /* 22B: bytes in front of the name                               */

/*
 * The byte at 05B. The manual's drawing (LM 9264-9267) puts NLE first. B01 numbers the bits
 * of the 32-bit word at 04B (SL in the top byte, B5 in the next) from the least significant
 * end: SAVE is bit 17, the operation field is bits 18 to 20, the numeric length bits 21 to
 * 23 (B01 1F20A "W SETBI R.4,17"; B01 23B5E "W4 PUTBF R.4,18,3"; B01 18D07 "PUTBF R.4,21,3").
 * The byte at 05B is bits 23..16 of that word, so a bit number of B01 minus 16 is the bit
 * number in the byte:
 *
 *     B5 bit   7 6 5 | 4 3 2 | 1    | 0
 *     B01 bit  23..21| 20..18| 17   | 16
 *     field    NLE   | OPER  | SAVE | not used
 */
enum lit_b5_bit
{
    LIT_B5_WORD_BIAS = 16, /* B01 bit number minus this = bit number in the byte at 05B */
    LIT_B5_SAVE_BIT = 17 - LIT_B5_WORD_BIAS, /* 1: SAVE                                */
    LIT_B5_OPER_BIT = 18 - LIT_B5_WORD_BIAS, /* 2: lowest bit of OPER                  */
    LIT_B5_OPER_BITS = 3,                    /* OPER is 3 bits wide                    */
    LIT_B5_NLE_BIT = 21 - LIT_B5_WORD_BIAS,  /* 5: lowest bit of NLE                   */
    LIT_B5_NLE_BITS = 3                      /* NLE is 3 bits wide                     */
};
#define LIT_B5_SAVE (1u << LIT_B5_SAVE_BIT) /* 02H "Save symbol in Link Info (close)" (LM 9308) */
#define LIT_B5_OPER_LOW                                                                            \
    (3u << LIT_B5_OPER_BIT) /* 0CH the two low bits of OPER: all a definition writes */
#define LIT_B5_OPER       (7u << LIT_B5_OPER_BIT) /* 1CH OPER, three bits                   */
#define LIT_B5_OPER_SHIFT LIT_B5_OPER_BIT
#define LIT_B5_NLE                                                                                 \
    (7u << LIT_B5_NLE_BIT) /* E0H the numeric length of the entry: ndlink never writes it */
#define LIT_OPER_NORMAL                                                                            \
    4u /* "normal", the fifth of ENUMERATION(add, substract,
                                   multiply, divide, normal) (LM 9297)                     */

/*
 * The byte at 07B (LM 9284-9287, 9311-9318), the drawing's order from bit 7 down:
 * OMIT SELECT GLOB DMPF CLAB DSYM DREF UDEF. Measured values: LI 3.
 * OMIT, SELECT and GLOB are named from the manual's drawing and are never set by ndlink;
 * none of the measured values (00H to 17H) has them.
 */
enum lit_flag_bit
{
    LIT_FLAGBIT_UDEF = 0,
    LIT_FLAGBIT_DREF = 1,
    LIT_FLAGBIT_DSYM = 2,
    LIT_FLAGBIT_CLAB = 3,
    LIT_FLAGBIT_DMPF = 4,
    LIT_FLAGBIT_GLOB = 5,
    LIT_FLAGBIT_SELECT = 6,
    LIT_FLAGBIT_OMIT = 7
};
#define LIT_FLAG_UDEF (1u << LIT_FLAGBIT_UDEF) /* 01H "Undefined reference"                    */
#define LIT_FLAG_DREF                                                                              \
    (1u << LIT_FLAGBIT_DREF) /* 02H "Data reference": the place that refers is in the data area */
#define LIT_FLAG_DSYM (1u << LIT_FLAGBIT_DSYM) /* 04H "Data symbol (versus program s.)"        */
#define LIT_FLAG_CLAB                                                                              \
    (1u << LIT_FLAGBIT_CLAB) /* 08H a common block; ndlink makes none (BUGS.md N3) */
#define LIT_FLAG_DMPF                                                                              \
    (1u << LIT_FLAGBIT_DMPF) /* 10H the mark of the routine that prints a list
                                                  of entries: "this one is printed already"
                                                  (B01 1ECD8; lit_list below)                */
/* The five low bits of 07B are what the list routine compares with the kind of entry it
 * was asked for (B01 1EBD7 "H2 := R.6, AND 1FH"; H at 06B is the bytes 06B and 07B). */
#define LIT_FLAG_KIND 0x1Fu /* UDEF | DREF | DSYM | CLAB | DMPF */

/* The first byte of a name that lives for one module only (B01 22D22 "BY COMP2 R2.0,1EH",
 * see lit_end_module). The old linker's :LINK file uses 1EH for a common block entry
 * (LINK-FILE-FORMAT.md); that is another table. */
#define LIT_LOCAL_NAME_MARK 0x1Eu

/* What B01 moves for every entry it writes: the head and a name of 256 bytes
 * (B01 08BAB "BY BMOVE IND(B.44),R2.0,274"). */
#define LIT_MOVE_BYTES 274u

/* The list in the file ends with an ELINK of 0: four zero bytes (lit_build). The size in the
 * domain header counts them. */
#define LIT_END_BYTES 4u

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
 * 00000032H there and 10000032H under nd500x (LI 7; tests/ndlink/sintran). The default
 * is SINTRAN III's (owner, 2026-10-14, PLAN.md Q5); a test that compares with a domain
 * made under nd500x sets LIT_ND500X_TABLE_SEGMENT. lit_create and lit_set_segment take
 * either.
 */
#define LIT_SINTRAN_TABLE_SEGMENT 0u
#define LIT_ND500X_TABLE_SEGMENT  2u
#define LIT_DEFAULT_TABLE_SEGMENT LIT_SINTRAN_TABLE_SEGMENT
#define LIT_FIRST_ENTRY_OFFSET    4u

typedef struct lit_table lit_table;

/**
 * @brief Make a new, empty table in segment @p table_segment of the linker.
 *
 * @param table_segment  the segment the table lies in (LIT_..._TABLE_SEGMENT)
 * @return the table, or NULL if there is no memory
 */
lit_table *lit_create(unsigned table_segment);

/**
 * @brief Free a table and all its blocks.
 *
 * @param t  the table from lit_create()
 */
void lit_destroy(lit_table *t);

/**
 * @brief Change the segment the table lies in. Only before the first entry is made.
 *
 * @param t              the table
 * @param table_segment  the new segment
 * @return 0, or -1 if the table is in use
 */
int lit_set_segment(lit_table *t, unsigned table_segment);

/**
 * @brief Enter a REF or DRF group that named a symbol which is not defined (B01 23863).
 *
 * @param t              the table
 * @param name           the symbol name, not a C string
 * @param len            length of @p name
 * @param data_symbol    0 for REF, 1 for DRF
 * @param place          the full address of the bytes that refer
 * @param place_in_data  1 if those bytes lie in the data area
 * @param language       language code of the module
 * @return 0, or -1 if there is no memory
 */
int lit_reference(lit_table *t, const uint8_t *name, unsigned len, int data_symbol, uint32_t place,
                  int place_in_data, unsigned language);

/**
 * @brief lit_reference() for a reference that a MIS ADD, SUB, MUL or DIV came before.
 *
 * @param oper  the operation field: 0 add, 1 subtract, 2 multiply, 3 divide, 4 normal
 *              (LIT_OPER_NORMAL, what lit_reference() writes)
 */
int lit_reference_op(lit_table *t, const uint8_t *name, unsigned len, int data_symbol,
                     uint32_t place, int place_in_data, unsigned language, unsigned oper);

/**
 * @brief Enter a DEF (data_symbol 0) or DDF (1) group (B01 22F5F).
 *
 * The entries of the references that waited for the symbol are taken out and their blocks
 * freed, then the definition is entered.
 *
 * @param t            the table
 * @param name         the symbol name, not a C string
 * @param len          length of @p name
 * @param data_symbol  0 for DEF, 1 for DDF
 * @param value        the value of the symbol
 * @param language     language code of the module
 * @param any_kind     1 only for an nd500-as object, whose outside references do not say
 *                     which kind of symbol they want: waiting references of the other kind
 *                     are taken out as well (BUGS.md, N18). 0 for NRF.
 * @return 0, or -1 if there is no memory
 */
int lit_define(lit_table *t, const uint8_t *name, unsigned len, int data_symbol, uint32_t value,
               unsigned language, int any_kind);

/**
 * @brief Take out the entries of an RMV group (B01 23BE7).
 *
 * Every entry with this name whose kind is the area in use - program symbols while the
 * program area is in use, data symbols otherwise - is taken out.
 *
 * @param t            the table
 * @param name         the symbol name, not a C string
 * @param len          length of @p name
 * @param data_symbol  the area in use: 0 program, 1 data
 * @return the number of entries taken out
 */
unsigned lit_remove(lit_table *t, const uint8_t *name, unsigned len, int data_symbol);

/** Called for each entry lit_end_module() takes out, before its block is freed. */
typedef void lit_gone(void *ctx, const uint8_t *name, unsigned len, int data_symbol);

/**
 * @brief Handle the END of a module (B01 22CE7).
 *
 * Every defined entry whose name starts with the byte 1EH is taken out.
 *
 * @param t     the table
 * @param gone  called for each entry taken out, with its name; may be NULL
 * @param ctx   passed to @p gone
 */
void lit_end_module(lit_table *t, lit_gone *gone, void *ctx);

/** Called by lit_list() for every entry of the kind asked for. */
typedef void lit_listed(void *ctx, const uint8_t *name, unsigned len, unsigned kind,
                        uint32_t value);

/**
 * @brief Make one pass of the routine that prints a list of entries (B01 1EB5F).
 *
 * It takes the entries whose byte 07B is @p kind (01H, 03H, 05H, 07H: the four sorts of
 * undefined entry; 00H, 06H, 0EH: the defined ones). @p each is called for every such
 * entry, in the order B01 prints them: by name, or by value if @p by_value is set. The
 * pass LEAVES A MARK in the table - the bit DMPF of every entry it printed, and no DMPF
 * anywhere else - and the mark is written into the link information with the entry.
 *
 * @param t         the table
 * @param kind      the value of byte 07B to list
 * @param by_value  non-zero to list by value instead of by name
 * @param each      called for every entry; may be NULL
 * @param ctx       passed to @p each
 */
void lit_list(lit_table *t, unsigned kind, int by_value, lit_listed *each, void *ctx);

/**
 * @brief Look for an entry with this name and kind (B01 1F018).
 *
 * The first entry of the chain that fits is the answer.
 *
 * @param t            the table
 * @param name         the symbol name, not a C string
 * @param len          length of @p name
 * @param data_symbol  0 for a program symbol, 1 for a data symbol
 * @return 1 if the entry is defined, 2 if it is only referred to, 0 if there is none
 */
int lit_lookup(const lit_table *t, const uint8_t *name, unsigned len, int data_symbol);

/**
 * @brief Build the link information area as B01 writes it when the domain is closed
 *        (B01 08A8A).
 *
 * On success *bytes (to be freed by the caller, NULL if there is nothing to write) holds
 * *nbytes bytes to be written from the start of the area, and *size is the size that goes
 * into the domain header - smaller than *nbytes, see the top of this file.
 *
 * @param t             the table
 * @param area_address  the address the first byte of the area has in the linker's address
 *                      space (the domain file is one of its segments)
 * @param area_space    the bytes the area may take in the file
 * @param bytes         receives the area
 * @param nbytes        receives the number of bytes in *bytes
 * @param size          receives the size for the domain header
 * @return 0; -1 if there is no memory; -2 if the list does not fit in the area
 */
int lit_build(const lit_table *t, uint32_t area_address, uint32_t area_space, uint8_t **bytes,
              uint32_t *nbytes, uint32_t *size);

/**
 * @brief Give the address the next new block would get. For tests and for messages.
 *
 * @param t  the table
 * @return the address
 */
uint32_t lit_next_address(const lit_table *t);

#endif /* NDLINK_LINKINFO_H */
