/*
 * linkinfo.c - the symbol table of ND Linker B01 and the link information area.
 * See linkinfo.h for why the table is kept byte for byte, and for how sources are cited.
 */
#include "linkinfo.h"

#include <stdlib.h>
#include <string.h>

/* An address is 32 bits: five bits of segment number, 27 bits of byte offset (link.h:
 * NDL_OFFSET_BITS and NDL_OFFSET_MASK; kept as a copy here so that this file does not
 * need link.h). */
#define OFFSET_BITS 27
#define OFFSET_MASK 0x07FFFFFFu

/* Free blocks are kept in one list per name length, 0 to 255 (B01 1F18D:
 * "W TEST 27360H(R1)", R1 the name length). */
#define FREE_LISTS 256u

struct lit_table
{
    uint32_t base; /* address of byte 0 of the table segment                            */
    uint8_t *mem;  /* the segment from byte 0. Always LIT_MOVE_BYTES more bytes than
                          `top` are there and zero, so that the move of 274 bytes at close
                          can read past the last entry, as B01 reads fresh, zero memory.   */
    size_t cap;
    uint32_t top;                   /* offset of the first byte never given out (B01: the cell at
                          27D60H, minus the segment)                                       */
    uint32_t chain[LIT_CHAINS];     /* address of the first entry of each chain, 0 if none */
    uint32_t free_list[FREE_LISTS]; /* address of the first free block of each length      */
};

/* ------------------------------------------------------------------------------------ */
/* The memory                                                                            */
/* ------------------------------------------------------------------------------------ */

static uint32_t get32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

/* The bytes of the entry at address `e`. */
static uint8_t *at(const lit_table *t, uint32_t e)
{
    return t->mem + (e & OFFSET_MASK);
}

/* Make sure `top` + `more` + LIT_MOVE_BYTES bytes are there. */
static int reserve(lit_table *t, uint32_t more)
{
    size_t need = (size_t)t->top + more + LIT_MOVE_BYTES;
    if (need > t->cap)
    {
        size_t want = t->cap ? t->cap : 4096;
        uint8_t *nm;
        while (want < need)
        {
            want *= 2;
        }
        nm = (uint8_t *)realloc(t->mem, want);
        if (nm == NULL)
        {
            return -1;
        }
        memset(nm + t->cap, 0, want - t->cap);
        t->mem = nm;
        t->cap = want;
    }
    return 0;
}

lit_table *lit_create(unsigned table_segment)
{
    lit_table *t = (lit_table *)calloc(1, sizeof *t);
    if (t == NULL)
    {
        return NULL;
    }
    t->base = (uint32_t)table_segment << OFFSET_BITS;
    /* B01 2047F: the pointer to free memory starts at segment + 4. */
    t->top = LIT_FIRST_ENTRY_OFFSET;
    if (reserve(t, 0) != 0)
    {
        free(t);
        return NULL;
    }
    return t;
}

void lit_destroy(lit_table *t)
{
    if (t == NULL)
    {
        return;
    }
    free(t->mem);
    free(t);
}

int lit_set_segment(lit_table *t, unsigned table_segment)
{
    if (t->top != LIT_FIRST_ENTRY_OFFSET)
    {
        return -1;
    }
    t->base = (uint32_t)table_segment << OFFSET_BITS;
    return 0;
}

uint32_t lit_next_address(const lit_table *t)
{
    return t->base | t->top;
}

/* ------------------------------------------------------------------------------------ */
/* Chains                                                                                */
/* ------------------------------------------------------------------------------------ */

/*
 * A "cell" is the place that holds the address of an entry: the head of a chain, or the
 * ELINK of the entry in front. B01 keeps the address of the cell in 26890H and the entry
 * in 2688CH. Here a cell says which of the two it is and then the chain number or the
 * address of the entry (whose ELINK is its first four bytes).
 *
 * Until 2026-10-12 a cell was one number, "below LIT_CHAINS a chain, else an entry". That
 * holds only while the table segment is not 0: on a real SINTRAN the monitor gives the
 * linker segment 0 for its table (docs/ndlink/link-information-format.md, section 7), an
 * entry then has an address like 00000004H, and the number could not tell it from chain
 * 4. With --table-segment 0 the list came out wrong.
 */
typedef struct
{
    int is_chain;
    uint32_t where; /* the chain number, or the address of the entry in front */
} lit_cell;

static lit_cell chain_cell(uint32_t chain)
{
    lit_cell c;
    c.is_chain = 1;
    c.where = chain;
    return c;
}

static lit_cell entry_cell(uint32_t entry)
{
    lit_cell c;
    c.is_chain = 0;
    c.where = entry;
    return c;
}

static uint32_t cell_get(const lit_table *t, lit_cell cell)
{
    return cell.is_chain ? t->chain[cell.where] : get32(at(t, cell.where) + LIT_OFF_ELINK);
}

static void cell_set(lit_table *t, lit_cell cell, uint32_t entry)
{
    if (cell.is_chain)
    {
        t->chain[cell.where] = entry;
    }
    else
    {
        put32(at(t, cell.where) + LIT_OFF_ELINK, entry);
    }
}

/*
 * WHICH CHAIN A NAME IS IN
 *
 * Rule: the exclusive-or of all bytes of the name, modulo 128.
 * Where: B01 1EFAF-1F011 - a loop of "H2 XOR" over the name, then "H1 / 128, H1 * 128,
 *   H2 - H1", then the address of cell 27760H + 4 * that number.
 * Evidence: LI 4 - in every real domain looked at the list is in ascending order of this
 *   number ("#OUTBYT" 22H ... "MON2" 7EH in TRAP2.DOM from 202000H).
 */
static uint32_t chain_of(const uint8_t *name, unsigned len)
{
    unsigned h = 0;
    unsigned i;
    for (i = 0; i < len; i++)
    {
        h ^= name[i];
    }
    return h % LIT_CHAINS;
}

/*
 * THE SEARCH
 *
 * Rule: go down the chain from `*cell`; the entry looked for is the first one with the
 *   same name length, the same kind (the DSYM bit: a program symbol and a data symbol of
 *   one name are two symbols) and the same name. On return *cell is the cell that holds
 *   its address, so that it can be taken out of the chain.
 * Where: B01 1F018-1F0AD. The kind is compared at 1F040-1F05E ("BY3 := R1.7, AND 4"), the
 *   name at 1F08D.
 * Evidence: LI 6, measurement S4 - "RMV RN" given while the program area was in use did
 *   not take out the data symbol RN.
 * Limit: the search does not look at UDEF; the caller does.
 */
static uint32_t search(const lit_table *t, const uint8_t *name, unsigned len, int data_symbol,
                       lit_cell *cell)
{
    lit_cell c = *cell;
    for (;;)
    {
        uint32_t e = cell_get(t, c);
        const uint8_t *p;
        if (e == 0)
        {
            return 0;
        }
        p = at(t, e);
        if (p[LIT_OFF_SL] == len &&
            ((p[LIT_OFF_FLAGS] & LIT_FLAG_DSYM) != 0) == (data_symbol != 0) &&
            (len == 0 || memcmp(p + LIT_OFF_NAME, name, len) == 0))
        {
            *cell = c;
            return e;
        }
        c = entry_cell(e);
    }
}

int lit_lookup(const lit_table *t, const uint8_t *name, unsigned len, int data_symbol)
{
    lit_cell cell = chain_cell(chain_of(name, len));
    uint32_t e = search(t, name, len, data_symbol, &cell);
    if (e == 0)
    {
        return 0;
    }
    return (at(t, e)[LIT_OFF_FLAGS] & LIT_FLAG_UDEF) ? 2 : 1;
}

/*
 * A BLOCK FOR A NEW ENTRY
 *
 * Rule: if a block of this name length was freed before, the one freed last is taken;
 *   else 22B + name length bytes are taken from the end of the table. In the block the
 *   bytes 06B and 07B (language, flags) are set to zero, 04B to the name length, and the
 *   SAVE bit of 05B is set. NOTHING ELSE IS CLEARED: the rest of 05B, VAL, SIZ, the two
 *   bytes at 20B and the name keep what the block held before.
 * Where: B01 1F183-1F216. Free list: 1F18D, 1F1D7-1F1F0. From the end: 1F195-1F1CF. The
 *   three stores: 1F1FA "H4 =: R.6" (zero), 1F200 "BY1 =: R.4", 1F20A "W SETBI R.4,17".
 * Why it matters: the operation field of an entry made by a reference is 4 ("normal",
 *   10H in the byte). A definition writes only the two low bits of that field. So a
 *   definition that gets a block a reference had before has 12H in its byte 05B, and one
 *   in fresh memory has 02H. In TRAP2.DOM "#INBYT", which no module refers to, has 12H
 *   (20204CH): its block had held a reference to another name of six letters.
 * Evidence: LI 5 and LI 6 - the blocks of S2 and S3, read out of the bytes after the list.
 * Limit: SAVE is cleared in place of set after a SAVE-ENTRIES command (B01 1F202 tests
 *   the cell 25670H); ndlink has no such command. B01 stops with error 452H when the
 *   table segment is full; how large it is was not read, so ndlink has no such stop.
 */
static uint32_t new_block(lit_table *t, unsigned len)
{
    uint32_t e = t->free_list[len];
    uint8_t *p;

    if (e != 0)
    {
        t->free_list[len] = get32(at(t, e) + LIT_OFF_ELINK);
    }
    else
    {
        uint32_t size = LIT_ENTRY_HEAD + len;
        if (t->top > OFFSET_MASK - size || reserve(t, size) != 0)
        {
            return 0;
        }
        e = t->base | t->top;
        t->top += size;
    }
    p = at(t, e);
    p[LIT_OFF_IDENT] = 0;
    p[LIT_OFF_FLAGS] = 0;
    p[LIT_OFF_SL] = (uint8_t)len;
    p[LIT_OFF_B5] |= LIT_B5_SAVE;
    return e;
}

/*
 * TAKING AN ENTRY OUT
 *
 * Rule: the cell that pointed at the entry gets the entry's ELINK; the entry's ELINK gets
 *   the head of the free list of its name length, and the entry becomes the head. Nothing
 *   else in the block changes.
 * Where: B01 23762-2378F (a definition found a waiting reference), 23C03-23C30 (RMV),
 *   22D30-22D4F (END).
 * Evidence: LI 5 - in S2 the two references to BB lay at 10000018H and 10000040H; the
 *   definition of BB then lies at 10000040H (freed last, taken first) and the next new
 *   entry of two letters at 10000018H.
 */
static void take_out(lit_table *t, lit_cell cell, uint32_t e)
{
    uint8_t *p = at(t, e);
    unsigned len = p[LIT_OFF_SL];
    cell_set(t, cell, get32(p + LIT_OFF_ELINK));
    put32(p + LIT_OFF_ELINK, t->free_list[len]);
    t->free_list[len] = e;
}

/*
 * PUTTING A NEW ENTRY INTO ITS CHAIN
 *
 * Rule: the chain is kept in ascending order of VAL, compared without sign. The new entry
 *   goes in front of the first entry whose VAL is not smaller than `value`, so of two
 *   entries with one value the one made later comes first.
 * Where: B01 1F217-1F2A2. The block is taken first (1F252), then the chain is gone down:
 *   1F26D "W COMP2 R1.8,B.20", 1F271 "IF << GO" (unsigned less: go on).
 * Evidence: LI 4 - "#SPASI" 0800060AH before "#ERROR" 08000671H, both chain 7BH, in
 *   TRAP2.DOM; S3: TT (a reference at 0800000DH, made later) before RR (defined as
 *   0800000DH).
 * Limit: B01 takes another set of chains for a value outside the segment being loaded
 *   (1F225-1F239 compare the segment number of the value with the cell 1713EH). ndlink
 *   loads one segment, so every value is in it.
 */
static uint32_t enter(lit_table *t, const uint8_t *name, unsigned len, uint32_t value)
{
    lit_cell cell = chain_cell(chain_of(name, len));
    uint32_t e = new_block(t, len);
    if (e == 0)
    {
        return 0;
    }
    for (;;)
    {
        uint32_t next = cell_get(t, cell);
        if (next == 0 || get32(at(t, next) + LIT_OFF_VAL) >= value)
        {
            break;
        }
        cell = entry_cell(next);
    }
    put32(at(t, e) + LIT_OFF_ELINK, cell_get(t, cell));
    cell_set(t, cell, e);
    return e;
}

/* ------------------------------------------------------------------------------------ */
/* What each group does                                                                  */
/* ------------------------------------------------------------------------------------ */

/*
 * REF AND DRF TO A NAME THAT IS NOT DEFINED
 *
 * Rule: EVERY such group makes an entry of its own - there is no "symbol" with a list of
 *   places, the undefined entries ARE the list. The entry is entered with the address of
 *   the place that refers as its value, then:
 *     07B   UDEF; and DREF if the place lies in the data area; and DSYM for DRF
 *     06B   the language of the module
 *     10B   the address of the place
 *     05B   the operation field, all three bits: 4 ("normal")
 *     22B   the name
 *   SIZ, the two bytes at 20B and the numeric length bits of 05B are not written.
 * Where: B01 23AFB-23BA3. 23B19 "W SETBI R.4,0"; 23B23 language; 23B34 DREF when the cell
 *   267D0H (the area in use) is the data area; 23B45 DSYM when the group is DRF; 23B51
 *   VAL; 23B5E "W4 PUTBF R.4,18,3" with W4 from the cell 268A8H, which holds 4 unless a
 *   MIS ADD/SUB/MUL/DIV group came before (lit_reference_op below; BUGS.md N1).
 * Evidence: LI 6, measurement S4 - REF in data mode 03H, DRF in program mode 05H, DRF in
 *   data mode 07H, REF in free mode over the data area 03H; each with 12H at 05B.
 * Limit: a reference to a defined symbol makes no entry and changes none (S3: AA keeps
 *   02H after "REF AA"); the caller does not call this then.
 */
int lit_reference(lit_table *t, const uint8_t *name, unsigned len, int data_symbol, uint32_t place,
                  int place_in_data, unsigned language)
{
    return lit_reference_op(t, name, len, data_symbol, place, place_in_data, language,
                            LIT_OPER_NORMAL);
}

/*
 * The same, for a reference that a MIS ADD, SUB, MUL or DIV group came before: the
 * operation field holds the operation, 0 to 3 in the order add, subtract, multiply,
 * divide (LM 9297), and not 4. Evidence: N1U, N1T, N1W, N1X (tests/ndlink/order), four
 * undefined references behind the four groups: 05B is 02H, 06H, 0AH, 0EH (SAVE, OPER 0 to
 * 3), and 12H without a MIS group.
 */
int lit_reference_op(lit_table *t, const uint8_t *name, unsigned len, int data_symbol,
                     uint32_t place, int place_in_data, unsigned language, unsigned oper)
{
    uint32_t e = enter(t, name, len, place);
    uint8_t *p;
    if (e == 0)
    {
        return -1;
    }
    p = at(t, e);
    p[LIT_OFF_FLAGS] |= LIT_FLAG_UDEF;
    p[LIT_OFF_IDENT] = (uint8_t)language;
    if (place_in_data)
    {
        p[LIT_OFF_FLAGS] |= LIT_FLAG_DREF;
    }
    if (data_symbol)
    {
        p[LIT_OFF_FLAGS] |= LIT_FLAG_DSYM;
    }
    put32(p + LIT_OFF_VAL, place);
    p[LIT_OFF_B5] =
        (uint8_t)((p[LIT_OFF_B5] & ~LIT_B5_OPER) | (oper << LIT_B5_OPER_SHIFT));
    if (len)
    {
        memcpy(p + LIT_OFF_NAME, name, len);
    }
    return 0;
}

/* Take out every undefined entry of this name and kind, in the order of the chain. */
static void release_references(lit_table *t, const uint8_t *name, unsigned len, int data_symbol)
{
    for (;;)
    {
        lit_cell cell = chain_cell(chain_of(name, len));
        uint32_t e = search(t, name, len, data_symbol, &cell);
        if (e == 0 || (at(t, e)[LIT_OFF_FLAGS] & LIT_FLAG_UDEF) == 0)
        {
            return;
        }
        take_out(t, cell, e);
    }
}

/*
 * DEF AND DDF
 *
 * Rule: as long as the search finds an undefined entry of this name and kind, the place it
 *   names is filled in and the entry is taken out - lowest place first, since that is the
 *   order of the chain. Then the definition is entered with the value of the symbol, and:
 *     06B   the language of the module
 *     07B   for DDF: DSYM and DREF (06H); for DEF nothing (00H)
 *     05B   the two LOW bits of the operation field: 1 for DDF, 0 for DEF. The third bit
 *           is left as the block had it (see new_block).
 *     10B   the value        14B   SIZ, 0 (the size, for a common block)
 *     22B   the name
 * Where: B01 233EF-23862. The loop: 233F6 search, 2340D UDEF?, 23683-23760 fill the place,
 *   23762-2378F take out, 237A9 back to the search. The definition: 237B5 enter, 237C8
 *   language, 237D9-237E3 "SETBI R.4,2; SETBI R.4,1; BY1 := 1; W1 PUTBF R.4,18,2" for DDF,
 *   237EA-237EB "BI1 CLR; W1 PUTBF R.4,18,2" for DEF, 23819 VAL, 23820 SIZ, 2383A name.
 * Evidence: LI 5, measurement S2 - BB defined after two references: 12H; DD (DDF after a
 *   DRF): 16H, flags 06H; A> defined in fresh memory: 02H. LI 6, S4: RN (DDF in a block a
 *   definition had before): 06H.
 * Limit: a symbol defined twice, common blocks (CLAB) and names with the FORTRAN
 *   apostrophe are not done here; the loader stops before (BUGS.md N7, N3).
 */
int lit_define(lit_table *t, const uint8_t *name, unsigned len, int data_symbol, uint32_t value,
               unsigned language, int any_kind)
{
    uint32_t e;
    uint8_t *p;

    release_references(t, name, len, data_symbol);
    if (any_kind)
    {
        release_references(t, name, len, !data_symbol);
    }
    e = enter(t, name, len, value);
    if (e == 0)
    {
        return -1;
    }
    p = at(t, e);
    p[LIT_OFF_IDENT] = (uint8_t)language;
    p[LIT_OFF_B5] = (uint8_t)(p[LIT_OFF_B5] & ~LIT_B5_OPER_LOW);
    if (data_symbol)
    {
        p[LIT_OFF_FLAGS] |= LIT_FLAG_DSYM | LIT_FLAG_DREF;
        p[LIT_OFF_B5] |= (uint8_t)(1u << LIT_B5_OPER_SHIFT);
    }
    put32(p + LIT_OFF_VAL, value);
    put32(p + LIT_OFF_SIZ, 0);
    if (len)
    {
        memcpy(p + LIT_OFF_NAME, name, len);
    }
    return 0;
}

/*
 * RMV
 *
 * Rule: every entry of this name and kind is taken out, defined or not, first of the
 *   chain first. The kind is not said by the group: it is the area in use.
 * Where: B01 23BE7-23C3D: search with the cell 267D0H as the kind, take out, search again.
 * Evidence: LI 6, measurement S4 - "DEF RM, RMV RM" in program mode: RM is gone and its
 *   block is used again; "DDF RN" then "RMV RN" in program mode: RN stays.
 */
unsigned lit_remove(lit_table *t, const uint8_t *name, unsigned len, int data_symbol)
{
    unsigned n = 0;
    for (;;)
    {
        lit_cell cell = chain_cell(chain_of(name, len));
        uint32_t e = search(t, name, len, data_symbol, &cell);
        if (e == 0)
        {
            return n;
        }
        take_out(t, cell, e);
        n++;
    }
}

/*
 * END
 *
 * Rule: at the END of every module all chains are gone through, and every entry that is
 *   defined and whose name starts with the byte 1EH is taken out. (Names a compiler makes
 *   for one module only.) The byte at 22B is looked at whatever the name length is.
 * Where: B01 22CFB-22D5F: 22D22 "BY COMP2 R2.0,1EH", 22D28 UDEF?, 22D30-22D4F take out.
 * Evidence: LI 6, measurement S4 - a name 1EH "L" defined in the first module is not in
 *   the list, and a reference to it from the second module is undefined, in the block the
 *   definition had.
 */
void lit_end_module(lit_table *t, lit_gone *gone, void *ctx)
{
    uint32_t c;
    for (c = 0; c < LIT_CHAINS; c++)
    {
        lit_cell cell = chain_cell(c);
        for (;;)
        {
            uint32_t e = cell_get(t, cell);
            uint8_t *p;
            if (e == 0)
            {
                break;
            }
            p = at(t, e);
            if (p[LIT_OFF_NAME] == LIT_LOCAL_NAME_MARK && (p[LIT_OFF_FLAGS] & LIT_FLAG_UDEF) == 0)
            {
                if (gone != NULL)
                {
                    gone(ctx, p + LIT_OFF_NAME, p[LIT_OFF_SL],
                         (p[LIT_OFF_FLAGS] & LIT_FLAG_DSYM) != 0);
                }
                take_out(t, cell, e);
            }
            else
            {
                cell = entry_cell(e);
            }
        }
    }
}

/*
 * THE LIST OF ENTRIES, AND THE MARK IT LEAVES
 *
 * Rule: one pass prints the entries of ONE kind (the five low bits of 07B are equal to
 *   `kind`), sorted by name:
 *     1. the bit DMPF (10H of 07B) is cleared in EVERY entry of every chain;
 *     2. again and again all chains are gone through, 0 upwards, each from its first
 *        entry, and among the entries of the kind that have no DMPF the one with the
 *        smallest name is picked: the bytes of the two names are compared over the
 *        length of the shorter one; if those are equal the shorter name is the smaller;
 *        if the names are the same the entry met first stays (so one name's places come
 *        in the order of the chain: rising address);
 *     3. the picked entry gets DMPF and is printed; when none is found the pass is over.
 *   So after a pass exactly the entries it printed carry DMPF.
 * Why it matters: the bit stays in the table and is written into the link information.
 *   B01 prints the undefined entries when a domain with undefined entries is closed, in
 *   four passes - kinds 01H, 03H, 05H, 07H (ndl_close in link.c). The fourth pass clears
 *   what the first three set, so in the file the entries of kind 07H - a reference to a
 *   DATA symbol from a place in the DATA area - have 17H at 07B and all others are as
 *   they were made.
 * Where: B01 1EB5F-1EFAE. 1EB7D-1EBA3 the clearing ("W CLEBI R.4,4" for every entry of
 *   the chains 0 to 17FH); 1EBCE "BY1 := R.7, AND 10H" (has the mark: not this one);
 *   1EBD7-1EBE0 "H2 := R.6, AND 1FH, COMP B.14" (the kind); 1EC0D-1ECC5 the two compares
 *   of the names ("BY SCOPA") and of the lengths; 1ECD8 "W SETBI R.4,4". (The stretch
 *   1ECCE-1ECE1 is misread by the disassembler, which takes one byte too few for the
 *   loop instruction at 1ECC8; read from 1ECCF it is "W TEST B.2C, IF >< GO, GO ...,
 *   R := B.2C, W SETBI R.4,4".)
 * Evidence: tests/ndlink/order/CHATCTST.packed - 34 undefined entries of the kinds 01H,
 *   05H and 07H; the three of kind 07H ("INBUF", DRF groups in data mode at 127AH, 12C8H
 *   and 1316H of the object) have 17H at 20231CH, 202333H and 20234AH, every other entry
 *   has no DMPF. CHATVT.packed: three such entries; CHATARR.packed: 40. LK02.packed has
 *   kinds 01H and 05H only and no DMPF anywhere. The measurement S4
 *   (docs/ndlink/link-information-format.md) was closed with "CLOSE YES,NO", which
 *   prints the defined entries after the undefined ones (kinds 00H, 06H, 0EH - B01
 *   1C2E2): its entry of kind 07H has no DMPF, as the rule says.
 *   BY VALUE: the routine has a second parameter (B.18). When it is set, step 2 picks
 *   the entry with the smallest VAL, compared without sign, in place of the smallest
 *   name; of two with one value the one met first (1EBA9-1EBFC: the best value starts as
 *   FFFFFFFFH, "W COMP2 R.8,B.28", "IF >>= GO"). The caller sets it when the answer to
 *   the list command's second question starts with "N" (1C3B4: "BY1 := 4EH"): the S4
 *   measurement was closed with "CLOSE YES,NO" and its list has RD (at 4B) in front of
 *   FF (at 14B). A plain CLOSE lists by name: CHATCTST has ADDSAID, CMENC, SHOWARRIVE,
 *   SLOTAT, WANTFORROW with addresses that do not rise. The marks are the same in both.
 * Limit: the compare of two names is taken as a compare of bytes without sign, which
 *   is what "BY SCOPA" was seen to do for the letters, digits and "#" of the names
 *   measured. B01 goes through 384 chains; the upper 256 are for the symbols of segments
 *   linked to, which ndlink does not have.
 */
void lit_list(lit_table *t, unsigned kind, int by_value, lit_listed *each, void *ctx)
{
    uint32_t c;
    uint32_t e;

    for (c = 0; c < LIT_CHAINS; c++)
    {
        for (e = t->chain[c]; e != 0; e = get32(at(t, e) + LIT_OFF_ELINK))
        {
            at(t, e)[LIT_OFF_FLAGS] &= (uint8_t)~LIT_FLAG_DMPF;
        }
    }
    for (;;)
    {
        uint32_t best = 0;
        uint8_t *bp;

        for (c = 0; c < LIT_CHAINS; c++)
        {
            for (e = t->chain[c]; e != 0; e = get32(at(t, e) + LIT_OFF_ELINK))
            {
                const uint8_t *p = at(t, e);
                const uint8_t *b;
                unsigned n;
                int order;

                if ((p[LIT_OFF_FLAGS] & LIT_FLAG_DMPF) != 0 ||
                    (p[LIT_OFF_FLAGS] & LIT_FLAG_KIND) != kind)
                {
                    continue;
                }
                if (best == 0)
                {
                    best = e;
                    continue;
                }
                b = at(t, best);
                if (by_value)
                {
                    if (get32(p + LIT_OFF_VAL) < get32(b + LIT_OFF_VAL))
                    {
                        best = e;
                    }
                    continue;
                }
                n = p[LIT_OFF_SL] < b[LIT_OFF_SL] ? p[LIT_OFF_SL] : b[LIT_OFF_SL];
                order = n ? memcmp(p + LIT_OFF_NAME, b + LIT_OFF_NAME, n) : 0;
                if (order < 0 || (order == 0 && p[LIT_OFF_SL] < b[LIT_OFF_SL]))
                {
                    best = e;
                }
            }
        }
        if (best == 0)
        {
            return;
        }
        bp = at(t, best);
        bp[LIT_OFF_FLAGS] |= LIT_FLAG_DMPF;
        if (each != NULL)
        {
            each(ctx, bp + LIT_OFF_NAME, bp[LIT_OFF_SL], kind, get32(bp + LIT_OFF_VAL));
        }
    }
}

/* ------------------------------------------------------------------------------------ */
/* The area in the file                                                                  */
/* ------------------------------------------------------------------------------------ */

/*
 * WRITING THE AREA AT CLOSE
 *
 * Rule: chains 0 to 127 in order, each from its first entry; every entry with SAVE set is
 *   written at the place the one before ended:
 *     1. 274 bytes are moved from the entry in the table to the area;
 *     2. the first four bytes there (ELINK) are set to the address, in the linker's
 *        address space, of the byte after this entry in the area: place + 22B + SL.
 *   After the last entry four zero bytes are written (an ELINK of 0 that ends the list),
 *   and the size is the bytes up to and with those four. With no entry at all nothing is
 *   written and the size is 0.
 * Where: B01 08A8A-08C3A. 08B15-08B24 the chains; 08B29 "BY1 := R.5, AND 2" SAVE; 08BAB
 *   the move of 274 bytes; 08BB6-08BBF the new ELINK; 08C29 "W STZ IND(B.48)"; 08C2C-08C38
 *   the size. Called at close with chain -1 (all) and the address of the area (B01 07F01).
 * Why 274: the entry is declared with a name of 256 bytes (LM 9323, "ss(0:255)") and the
 *   whole record is moved. What is moved too much is overwritten by the next entry, except
 *   behind the last one: there the file keeps what lay behind that entry in the table.
 * Evidence: LI 2 to LI 5 - every byte of the area of TRAP2.DOM and BE01.DOM; the test
 *   cases hold four areas of the real linker byte for byte.
 * Limit: undefined entries have SAVE too and are written (measured, S2: flags 01H). B01
 *   leaves out an entry of a routine vector that has no index (08B32-08BA7); ndlink makes
 *   no routine vectors. B01 stops with error 457H when the list passes the size of the
 *   area (08ACA, 08BC9); so does this routine, with -2.
 */
int lit_build(const lit_table *t, uint32_t area_address, uint32_t area_space, uint8_t **bytes,
              uint32_t *nbytes, uint32_t *size)
{
    uint8_t *out = NULL;
    size_t cap = 0;
    uint32_t cur = 0; /* where the next entry goes, counted from the start of the area */
    uint32_t end = 0; /* one past the last byte written                                */
    uint32_t here;
    uint32_t c;

    *bytes = NULL;
    *nbytes = 0;
    *size = 0;
    for (c = 0; c < LIT_CHAINS; c++)
    {
        uint32_t e;
        for (e = t->chain[c]; e != 0; e = get32(at(t, e) + LIT_OFF_ELINK))
        {
            const uint8_t *p = at(t, e);
            if ((p[LIT_OFF_B5] & LIT_B5_SAVE) == 0)
            {
                continue;
            }
            if ((size_t)cur + LIT_MOVE_BYTES + LIT_END_BYTES > cap)
            {
                size_t want = cap ? cap * 2 : 4096;
                uint8_t *no;
                while (want < (size_t)cur + LIT_MOVE_BYTES + LIT_END_BYTES)
                {
                    want *= 2;
                }
                no = (uint8_t *)realloc(out, want);
                if (no == NULL)
                {
                    free(out);
                    return -1;
                }
                memset(no + cap, 0, want - cap);
                out = no;
                cap = want;
            }
            memcpy(out + cur, p, LIT_MOVE_BYTES);
            end = cur + LIT_MOVE_BYTES;
            here = cur;
            cur += LIT_ENTRY_HEAD + out[here + LIT_OFF_SL];
            put32(out + here + LIT_OFF_ELINK, area_address + cur);
            if (cur > area_space)
            {
                free(out);
                return -2;
            }
        }
    }
    if (cur == 0)
    {
        free(out);
        return 0;
    }
    put32(out + cur, 0);
    if (cur + LIT_END_BYTES > end)
    {
        end = cur + LIT_END_BYTES;
    }
    *bytes = out;
    *nbytes = end;
    *size = cur + LIT_END_BYTES;
    return 0;
}
