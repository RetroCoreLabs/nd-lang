/*
 * layout.inc - how big a data-element is and where it lies: one table row per target
 * machine. Part of parse.c.
 *
 * THE ND-500 ROW. Every number was read from what the real PLANC-500 G compiler put into
 * its object files: docs/be-nd500/code-patterns.md section 1 (probes GEN01, GEN02, GEN03,
 * GEN26). Nothing is taken from the manuals' formulas where the two differ (the User
 * Guide's set size formula does not match what was measured).
 *
 *   type                                   bytes   starts on a multiple of
 *   INTEGER  INTEGER4  BOOLEAN  REAL         4       4
 *   enumeration, pointer                     4       4
 *   REAL8                                    8       4      (not 8: GEN01 puts one at 2334B)
 *   INTEGER2                                 2       2
 *   INTEGER1  BYTE                           1       1
 *   INTEGER RANGE (lo:hi)                    1, 2 or 4 - the smallest that holds the range;
 *                                            (0:255) and (-128:127) are 1 byte
 *   array, BYTES                             elements one after the other, aligned as one
 *                                            element is; nothing in front
 *   pointer to an array or to BYTES         12       4      (an array descriptor)
 *   RECORD                                   components aligned from the START of the
 *                                            record; the record itself is not aligned
 *   RECORD PACKED                            no gaps between components of whole bytes
 *                                            (GEN02: INTEGER1, INTEGER, INTEGER1, INTEGER2
 *                                            is 8 bytes; probe PKD01: INTEGER1, INTEGER,
 *                                            INTEGER1 is 6).
 *                                            A BOOLEAN, an enumeration or an INTEGER RANGE
 *                                            in it is packed by BITS in the real compiler
 *                                            and such a record is REFUSED here (its size
 *                                            is "not known"): layout_record below has the
 *                                            measured sizes. BUGS.md A2.
 *   BOOLEAN ARRAY PACKED, BITS               one bit per element in the real compiler;
 *                                            REFUSED here: type_size_of below. Other
 *                                            element types: PACKED changes nothing
 *                                            (probe PKD02).
 *   set                                      one bit per member, 4, 8, 16 or 32 bytes (a power of two)
 *
 * THE ND-100 ROW. Read from what the real PLANC-100 F compiler put into its object for
 * probe GEN01 (docs/be-nd100/code-patterns.md section 1; the load addresses of
 * oracle-out/nd100/GEN01/GEN01.CODE) and for HELLO (BYTES). The ND-100 addresses words of
 * 16 bits, so every data-element starts on a word (2 bytes here).
 *
 *   as a data-element of its own             bytes
 *   INTEGER  INTEGER1  INTEGER2  BYTE          2     one word each - INTEGER1 and BYTE too
 *   BOOLEAN  enumeration  pointer              2
 *   INTEGER RANGE that fits 16 bits            2     (0:10), (0:255), (-128:127), (0:65535)
 *   INTEGER4, any wider range                  4     two words, the high word first
 *   REAL                                       6     three words (the machine of the
 *                                                    oracle has the 48-bit format)
 *   REAL8                                      8
 *   as an element of an array
 *   INTEGER                                    2     stack(0:300) is 301 words
 *   BYTE                                       1     BYTES: two characters to a word, the
 *                                                    first in the high byte
 *   every other integer type, BOOLEAN,          as the data-element: one word, INTEGER4
 *   enumeration, pointer                       two (probe DM1; the note at the row)
 *   a record                                   its components one after the other, each
 *                                              as a data-element of its own (probes DR1,
 *                                              DR4; the note at the row)
 *   a pointer to an array or to BYTES          6     three words (probe LY2)
 *   a set                                      2, 4, 8, 16 ... : the members, as bits, rounded up
 *                                              to a power of two of at least 16 (probes LY1,
 *                                              LY5; type_size_of). Only the size: every
 *                                              operation on a set is refused.
 *   REAL, REAL8 as an element                  6, 8 (probe LY3)
 *   NOT MEASURED, so 0 in the table and refused: an array of array pointers.
 *
 * THE COLUMNS EMPTY AND VOID. EMPTY is an INTEGER RANGE whose lowest bound is above its
 * highest ("INTEGER RANGE (5:1)"), VOID a data-element of type VOID ("VOID : v", also
 * with READ). On the ND-500 both are one whole word of 4 bytes.
 * Why: that is the room PLANC-500 G gives them; the manual says nothing of either.
 * Evidence: PLANC-500 G, 0 diagnostics each. tests/oracle/dcl QD23 (VOID : v1, (REP,1 4B)
 *   at 2264B), QG04 (VOID READ), QV01 (VOID of the module (REP,1 4B); VOID in a routine
 *   takes the frame word B.24B, the INTEGER behind it is B.30B); QD25 and QF02 ((5:1) is
 *   (REP,1 4B) and "3 =: y" is W MOVE 3B), QV02 (SIZE of (5:1), (300:1), (-1 : -5) and
 *   (200:100) prints 4; a record of (5:1) and INTEGER1 is 5; "7 =: c" of (-1 : -5) reads
 *   back 7).
 * Limit: 0 (refused) on the ND-100, not measured there; 0 as an element of an array,
 *   not measured on either machine. A VOID declared in a routine takes one frame word
 *   of 4 bytes on the ND-500 (storage_of in lower.c, QV01); refused on the ND-100.
 *
 * THE FRAME COLUMNS (head, errcode, descriptor, address) say how the stack element of a
 * routine is made on each machine. They are used by lower.c, which has the rule, the
 * evidence and the limits in its comment "THE FRAME PER MACHINE".
 */

static const target_layout layouts[] = {
    {500,
     /*          INTEGER I1 I2 I4  R8 R16 R32  BYTE BOOL ENUM  REAL REAL8  PTR APTR EMPTY VOID */
     /* simple  */ {4, 1, 2, 4, 1, 2, 4, 1, 4, 4, 4, 8, 4, 12, 4, 4},
     /* element */ {4, 1, 2, 4, 1, 2, 4, 1, 4, 4, 4, 8, 4, 12, 0, 0},
     /* max_align */ 4, /* unit */ 1, /* set_word */ 4, /* records */ 1,
     /* frame: head */ 20, /* errcode */ 12, /* descriptor */ 12, /* address */ 4,
     /* for_start_first: 1. PLANC-500 G stores the start value FIRST too and works the
       * limit out after it: "FOR i IN n:n+1" is W MOVE n,i; W1 := n; W1 + 1B;
       * W1 =: B.24B:S; W COMP2 i,W1 (tests/oracle/be FR01 line 21, at 331B to 356B of
       * the real object; the same in gen/GEN18 line 13 at 120B). This stood as 0 from a
       * reading of the listing's text order, where the lines of code are not in the
       * order of the object (docs/be-nd500/code-patterns.md 6.5). */
     /* for_start_first */ 1},
    {100,
     /* simple  */ {2, 2, 2, 4, 2, 2, 4, 2, 2, 2, 6, 8, 2, 6, 0, 0},
     /* element: every element but a BYTE is as big as the data-element of its type -
       * INTEGER1, INTEGER2, BOOLEAN and a pointer one word, INTEGER4 two. Measured on
       * PLANC-100 F, tests/oracle100 DM1 (load addresses of its listing): INTEGER1 ARRAY
       * ba(-2:2) is the five words 511-515, INTEGER2 ARRAY ha(0:4) 516-522, BOOLEAN ARRAY
       * fa(1:3) three words from 523, INTEGER POINTER ARRAY pa(0:2) three from 526,
       * INTEGER4 ARRAY la(1:3) six from 531. docs/be-nd100/record-patterns.md 2.1.
       * REAL ARRAY ra(0:2) is nine words and REAL8 ARRAY rb(0:2) twelve: an element is as big
       * as the data-element (tests/oracle100 LY3; the arrays are refused with every REAL
       * on every target, BUGS.md B3). An array pointer is three words as a data-element
       * of its own and as a component of a record (LY2, LY4: INTEGER ARRAY POINTER, BYTES
       * POINTER, INTEGER4 ARRAY POINTER and INTEGER2 ARRAY POINTER alike); an ARRAY of array
       * pointers is not measured: 0. */
     /* element */ {2, 2, 2, 4, 2, 2, 4, 1, 2, 2, 6, 8, 2, 0, 0, 0},
     /* records 1: a component is laid out like a data-element of its own - a whole
       * word for INTEGER1, BOOLEAN and BYTE too, nothing between the components.
       * Measured, tests/oracle100 DR1: r2 := (5, -3, TRUE, 65, 300) with the components
       * INTEGER, INTEGER1, BOOLEAN, BYTE, INTEGER is the five words 465-471 (5, 177775B,
       * 1, 101B, 454B); DR4: a record with INTEGER, BYTES (0:4), INTEGER ARRAY (1:3),
       * INTEGER is 8 words (1 + 3 + 3 + 1). record-patterns.md 1.1. RECORD PACKED was not
       * measured for the ND-100 (BUGS.md A2). */
     /* max_align */ 2, /* unit */ 2, /* set_word */ 0, /* records */ 1,
     /* descriptor 6: an array or BYTES parameter is three WORDS in the stack element -
       * the address index 0 would have, the lowest index, the highest index. Measured on
       * PLANC-100 F, tests/oracle100 DA3: "MININDEX(v,1) RETURN" is LDA ,B -171 and
       * MAXINDEX LDA ,B -170 with v the first parameter (listing 474, 503), and a
       * parameter behind v lies at B -167 (512); the caller writes the three words with
       * STF ,X 6 (647-654). docs/be-nd100/data-patterns.md section 2.4. */
     /* address 2: a record parameter is ONE word, the address of the record - DR3:
       * "suma(r1)" is LDA * (a word with the address of r1) ; LDX ,B -176 ; STA ,X 6
       * (listing 616-620), and in "lrec(v, r)" v is B -172 and r B -171 (526, 530).
       * record-patterns.md 1.5. */
     /* frame: head */ 12, /* errcode */ 10, /* descriptor */ 6, /* address */ 2,
     /* for_start_first */ 1},
    /* THE ND-500 UNDER $OPTION BOOLEAN2-ENUMERATION2 (directives.inc, option_command): the
     * ND-500 row with a BOOLEAN of 2 bytes. Measured, PLANC-500 G, tests/oracle/exp QF27:
     * "BOOLEAN : b" of the module is (REP,1 2B) at 2264B, the module's next data at 2266B,
     * and SIZE b is 2 (the program prints 2). RM ND-60.117.5 p.263: the option "forces the
     * compilers for ND-500 and MC68000 to allocate two bytes for BOOLEAN and ENUMERATION
     * variables". The enumeration's 2 is that text only: no enumeration was measured, and
     * the parser refuses every enumeration under the option (declare_how in parse.c). */
    {500,
     /*          INTEGER I1 I2 I4  R8 R16 R32  BYTE BOOL ENUM  REAL REAL8  PTR APTR EMPTY VOID */
     /* simple  */ {4, 1, 2, 4, 1, 2, 4, 1, 2, 2, 4, 8, 4, 12, 4, 4},
     /* element */ {4, 1, 2, 4, 1, 2, 4, 1, 2, 2, 4, 8, 4, 12, 0, 0},
     /* max_align */ 4, /* unit */ 1, /* set_word */ 4, /* records */ 1,
     /* frame: head */ 20, /* errcode */ 12, /* descriptor */ 12, /* address */ 4,
     /* for_start_first */ 1}};

const target_layout *fe_layout_bool2(void)
{
    return &layouts[2];
}

const target_layout *fe_layout(int data_layout)
{
    return data_layout == 100 ? &layouts[1] : &layouts[0];
}

int fe_layout_kind(const fe_type *t, layout_kind *k)
{
    switch (t->kind)
    {
    case TY_INTEGER:
        if (t->has_range)
        {
            if (!t->range_known)
            {
                return 0;
            }
            /* A RANGE FROM 0 UP WHOSE HIGHEST VALUE IS ABOVE 2**31 - 1 IS FOUR BYTES. The
             * front end keeps a bound in 32 bits with sign, so such a highest value reads
             * as negative here; without this test "INTEGER RANGE (0:37777777777B)" (the
             * type SLu_long of ND's SLIB definitions) fell into the one-byte row below.
             * Measured: PLANC-500 G, tests/oracle/dcl/PKR03 - a component of that type is
             * W MOVE 5B,R.1B, a whole word; PLANC-100 F, tests/oracle100/PKL1 - two words.
             * Limit: nothing is known of a range whose lowest bound is also above
             * 2**31 - 1; it stays in the rows below. */
            if (t->lo >= 0 && t->hi < 0)
            {
                *k = LK_RANGE32;
                return 1;
            }
            /* lowest bound above the highest: the column EMPTY (the head of this file) */
            if (t->lo > t->hi)
            {
                *k = LK_RANGE_EMPTY;
                return 1;
            }
            if ((t->lo >= 0 && t->hi <= 255) || (t->lo >= -128 && t->hi <= 127))
            {
                *k = LK_RANGE8;
            }
            else if ((t->lo >= 0 && t->hi <= 65535) || (t->lo >= -32768 && t->hi <= 32767))
            {
                *k = LK_RANGE16;
            }
            else
            {
                *k = LK_RANGE32;
            }
        }
        else
        {
            *k = t->bits == 0    ? LK_INTEGER
                 : t->bits == 8  ? LK_INTEGER1
                 : t->bits == 16 ? LK_INTEGER2
                                 : LK_INTEGER4;
        }
        return 1;
    case TY_BYTE:
        *k = LK_BYTE;
        return 1;
    case TY_BOOLEAN:
        *k = LK_BOOLEAN;
        return 1;
    case TY_ENUM:
        *k = LK_ENUM;
        return 1;
    case TY_REAL:
        *k = t->bits == 64 ? LK_REAL8 : LK_REAL;
        return 1;
    case TY_POINTER:
        *k = (t->base && t->base->kind == TY_ARRAY) ? LK_ARRAY_POINTER : LK_POINTER;
        return 1;
    case TY_VOID:
        *k = LK_VOID; /* the column VOID (the head of this file) */
        return 1;
    default:
        return 0;
    }
}

/* Size and alignment of a set type (see type_size_of). Returns 0 if the size is not known. */
static int set_size_of(const target_layout *L, const fe_type *t, uint32_t *size, uint32_t *align)
{
    /* Must stay in step with set_shape() in src/planc/fe/lower.c: the same rule, whole
     * words of 32 members (CP 1.2: 4 bytes for 4 or 7 members, 8 for 41; probe BE22:
     * 16 for 100). A range that starts at 1 has the size of one that starts at 0: a
     * set of (1:20) is 4 bytes, (1:31) 4, (1:32) 8 (probes tests/oracle/dcl/SET02 and
     * SL01-SL12; BUGS.md A3). */
    uint32_t members;
    const fe_type *b = t->base;
    if (!b || (!L->set_word && L->machine != 100))
    {
        return 0;
    }
    if (b->kind == TY_ENUM)
    {
        const fe_sym *f;
        members = 0;
        for (f = b->fields; f; f = f->next)
        {
            members++;
        }
    }
    else if (b->kind == TY_INTEGER && b->has_range && b->range_known && b->hi >= 0)
    {
        members = (uint32_t)b->hi + 1u;
    }
    else
    {
        return 0;
    }
    if (members > 256u)
    {
        members = 256u; /* at most 256 members, RM 5551; the real compiler
                                       gives a longer set 32 bytes (probe SC03; lower.c,
                                       set_shape) */
    }
    if (L->machine == 100)
    {
        /* THE ND-100: the bits of the members are rounded up to a power of two, at
         * least one word (probes LY1 and LY5 of tests/oracle100, PLANC-100 F): 1 to 16
         * members are 1 word, 17 to 32 two words, 33 to 64 four, 65 to 128 eight, 129
         * to 256 sixteen. (The ND-500 rounds up to a power of two too: 65 to 96
         * members are 16 bytes there too: probe SQ27.) Only the size is built: a set is still refused
         * by every operation, set_word stays 0 for this machine. */
        uint32_t bits = 16u;
        while (bits < members)
        {
            bits *= 2u;
        }
        *size = bits / 8u;
        *align = 2;
        return 1;
    }
    /* ND-500: 4, 8, 16 or 32 bytes - the members rounded up to a power of two of at least
     * one word (probe SQ27, 19 ranges from 0:31 to 0:255; the same as set_shape). */
    {
        uint32_t sz = L->set_word;
        while (sz * 8u < members && sz < 32u)
        {
            sz *= 2u;
        }
        *size = sz;
    }
    *align = L->set_word;
    return *size != 0;
}

/* See fe_internal.h and type_size_of: an INTEGER1 ARRAY PACKED on the ND-100 is laid out
 * and reached as BYTES (probe tests/oracle100/PKN3; BUGS.md A20), and so is an enumeration
 * ARRAY PACKED: PLANC-100 F gives it one byte per element, numbered like the elements in
 * whole words, and an element is SAX i ; LDT * ; SBYT / LBYT as for BYTES (tests/oracle100
 * PKQR - (0:9) of three literals, SIZE 10; PKQS - (3:9) of five literals with a start value,
 * SIZE 8, the element of index 3 the second byte). Limit: an enumeration of up to 256
 * literals, the values a byte holds (more was not measured). */
int fe_int1_packed_bytes(const target_layout *L, const fe_type *t)
{
    layout_kind k;
    if (L->machine != 100 || !t || t->kind != TY_ARRAY || !t->packed || !t->base)
    {
        return 0;
    }
    if (t->base->kind == TY_ENUM)
    {
        const fe_sym *f;
        uint32_t literals = 0;
        for (f = t->base->fields; f; f = f->next)
        {
            literals++;
        }
        return literals <= 256u;
    }
    return t->base->kind == TY_INTEGER && fe_layout_kind(t->base, &k) && k == LK_INTEGER1;
}

/* Size and alignment of one data-element of a type; `element`: of one element of an array
 * of that type. Returns 0 if the size is not known at compile time or not measured on the
 * machine of `L`. */
static int type_size_of(const target_layout *L, const fe_type *t, int element, uint32_t *size,
                        uint32_t *align)
{
    layout_kind k;

    if (fe_layout_kind(t, &k))
    {
        *size = element ? L->element[k] : L->simple[k];
        *align = *size < L->max_align ? *size : L->max_align;
        if (*align < L->unit)
        {
            *align = L->unit;
        }
        return *size != 0;
    }
    switch (t->kind)
    {
    case TY_ARRAY:
        /* AN ARRAY OF BOOLEAN THAT IS PACKED (also written BITS) HAS NO SIZE PER
         * ELEMENT: it is one BIT per element and its size comes from its bounds -
         * bit_array_bytes() below, which place() and layout_record() ask first. So 0
         * here, for every caller that only has a type.
         * PACKED on any other element type changes nothing on the ND-500: INTEGER RANGE
         * (0:3) ARRAY PACKED (0:7) is 8 bytes, INTEGER1 (1:4) is 4, INTEGER (1:4) is 16
         * (probe tests/oracle/dcl/PKD02).
         * ON THE ND-100 PACKED DOES change other element types: INTEGER1 ARRAY PACKED
         * (1:4) and an enumeration ARRAY PACKED (1:4) are 6 bytes each - one byte per
         * element, the bytes numbered like the elements, in whole words (probe
         * tests/oracle100/PKL1) - where the table above gives a word per element. BYTES has
         * its own row (element BYTE).
         * INTEGER1 ARRAY PACKED IS BUILT AS BYTES ON THE ND-100 (fe_int1_packed_bytes below):
         * PLANC-100 F lays it out and reaches it exactly as BYTES - (1:4) 6 bytes, (0:3) 4,
         * (2:5) 4, (3:3) 2, the words from the one that holds the byte of the lowest index
         * to the one with the highest; an element is SAX i ; LDT * ; SBYT and LBYT (probe
         * tests/oracle100/PKN3). LBYT gives 0 to 255, so -2 stored into an element reads
         * back as 254 and "pe(4) < 0" does not hold: the real compiler's read, copied on the
         * ND targets (owner 2026-12-04; BUGS.md A20). The manual gives INTEGER1 the values
         * -128 to 127; the ND-500 and the host do that (PLANC-500 G reads -2 back: probe
         * tests/oracle/be PKI02). An enumeration ARRAY PACKED has the same size (PKL1) and the
         * same code (PKQR, PKQS): fe_int1_packed_bytes takes it too. */
        if (fe_int1_packed_bytes(L, t))
        {
            *size = L->element[LK_BYTE];
            *align = *size < L->unit ? L->unit : *size;
            return *size != 0;
        }
        if (t->packed && t->base && t->base->kind == TY_BOOLEAN)
        {
            return 0;
        }
        /* A row of bits of two dimensions, "BOOLEAN ARRAY ARRAY PACKED : pm(0:2,0:9)" (the
         * PACKED is on the outer array, the inner one is an array of BOOLEAN): NO SIZE,
         * refused. PLANC-500 G and PLANC-100 F give it 4 bytes, the 30 bits one after the
         * other row by row (SIZE(pm) prints 4; tests/oracle/be PKU11,
         * docs/measurements/bit-rows-2026-12-10.md); before this it fell through to the
         * size of an array of BOOLEAN without PACKED (120 bytes, W SET1 on whole words),
         * which compiled a wrong program. The bit code of PKU11 is measured, not built. */
        if (t->packed && t->base && t->base->kind == TY_ARRAY && t->base->base &&
            t->base->base->kind == TY_BOOLEAN)
        {
            return 0;
        }
        /* a record ARRAY PACKED is as big as without PACKED: pr2 ARRAY PACKED (1:3) with
         * three words to a record is nine words (probe LY4 of tests/oracle100) */
        if (t->packed && t->base && L->machine == 100 && t->base->kind != TY_BYTE &&
            t->base->kind != TY_RECORD)
        {
            return 0;
        }
        return t->base ? type_size_of(L, t->base, 1, size, align) : 0;
    case TY_RECORD:
        if (!L->records)
        {
            return 0;
        }
        *size = t->rec_size;
        /* A record starts on a whole unit: on the ND-100 a record component behind BYTES
         * that end on the high byte of a word starts at the next word. PLANC-100 F, data
         * words of the start values (measured 2026-12-24): "BYTES : t(0:2) ; inr : s" puts
         * s at byte 4 (tests/oracle100 RLY9; RLY10 with t(0:4) at byte 6), "BYTES : t(1:2)"
         * with its unused byte in front at byte 4 (RLY11), and "BYTES : title(1:12) ; date :
         * bought" at byte 14 (SVC). On the ND-500 the unit is 1 and nothing changes. */
        *align = L->unit;
        return t->rec_size != 0;
    case TY_SET:
        return set_size_of(L, t, size, align);
    default:
        return 0;
    }
}

/* Size and alignment of ONE element of a type (for an array type: of its element).
 * Returns 0 if the size is not known. */
static int type_size(const target_layout *L, const fe_type *t, uint32_t *size, uint32_t *align)
{
    return type_size_of(L, t, 0, size, align);
}

/*
 * PACKING BY BITS - the layout the real compilers give RECORD PACKED and BOOLEAN ARRAY
 * PACKED. Every rule below was measured on 2026-10-12/13; the table with the probe and
 * listing line of each row is docs/measurements/packed-2026-10-13.md.
 *
 * THE PACK WORD. A packed record is filled word by word: 32 bits on the ND-500, 16 on the
 * ND-100. Components go into the word from its TOP bit down, in the order written. The
 * first byte of the word in memory holds its top eight bits (both machines store the
 * high byte first).
 */
static uint32_t pack_word_bytes(const target_layout *L)
{
    return L->machine == 100 ? 2u : 4u;
}

static int bits_to_hold(uint32_t v)
{
    int n = 0;
    while (v)
    {
        n++;
        v >>= 1;
    }
    return n;
}

/* The bits a component of an INTEGER type takes in a packed record (see pack_width). */
static int pack_width_integer(const target_layout *L, const fe_type *t)
{
    int word = 8 * (int)pack_word_bytes(L);
    int w;

    if (!t->has_range)
    {
        return t->bits ? t->bits : word;
    }
    if (!t->range_known)
    {
        return -1;
    }
    if (t->lo >= 0 && t->hi < 0)
    {
        return 32; /* highest value above 2**31 - 1: see
                                              fe_layout_kind */
    }
    if (t->hi < t->lo)
    {
        return -1;
    }
    {
        uint32_t a = t->lo < 0 ? 0u - (uint32_t)t->lo : (uint32_t)t->lo;
        uint32_t b = t->hi < 0 ? 0u - (uint32_t)t->hi : (uint32_t)t->hi;
        w = bits_to_hold(a > b ? a : b);
    }
    if (w == 0)
    {
        return -1;
    }
    /*
     * A RANGE WITH A NEGATIVE LOWEST VALUE WHOSE HIGHEST VALUE HAS MORE BINARY
     * DIGITS THAN THE SIZE OF THE LOWEST ONE GETS A SIGN BIT (ND-500 AND ND-100)
     *
     * Rule: with L = -lowest and H = highest, when H has more binary digits than
     *   L the width is (digits of H) + 1. (Otherwise it is the digits of L and no
     *   bit is added - the lines below, which refuse the range when those bits
     *   cannot hold it.)
     * Why: that is the rule PLANC-500 G lays such a range out by, and with the
     *   added bit the component holds every value of the range: what is read back
     *   is what was stored, as the manual wants (RM 11998, "the number of bits
     *   necessary to hold the required values").
     * Evidence: tests/oracle/dcl PKW02 and PKW03, one record BOOLEAN, range,
     *   BOOLEAN per range, the width read from the bit number of the second BOOLEAN:
     *   (-1:2), (-1:3) 3 bits; (-1:4), (-1:7), (-2:4), (-2:5), (-3:4), (-3:7) 4;
     *   (-1:8), (-3:8), (-5:8) 5; (-1:127) 8; (-1:128), (-100:128), (-1:255) 9;
     *   (-1:256) 10; (-1:32767) 16; (-1:32768) 17 - and the lowest and the highest
     *   value read back as stored (PKW03.out). ND-100, PLANC-100 F: tests/oracle100
     *   PKN4 and PKN8 - (-1:2) 3 bits, (-100:128) 9 bits, read from the bytes of
     *   the BOOLEAN behind (40; 32 32), the lowest and highest value read back as
     *   stored: the same rule.
     * Limit: see the next comment for the ranges the real compiler gives too FEW bits.
     */
    if (t->lo < 0 && t->hi > 0 &&
        bits_to_hold((uint32_t)t->hi) > bits_to_hold(0u - (uint32_t)t->lo))
    {
        w = bits_to_hold((uint32_t)t->hi) + 1;
    }
    /*
     * A RANGE WITH A NEGATIVE BOUND THAT THE REAL COMPILER GIVES TOO FEW BITS (ND-500)
     *
     * Rule: otherwise the width is the binary digits of L = -lowest (the larger of |lo| and
     *   |hi|, computed above), with no bit added for the sign, also when those bits cannot
     *   hold every value: (-1:1) 1 bit, (-3:3) 2, (-7:7) 3, (-129:127) 8, (-1000:1000) 10.
     *   The component is read with the sign of its top bit, so a value outside
     *   -2**(w-1) .. 2**(w-1) - 1 reads back as another one (1 into (-1:1) reads -1).
     * Why: the owner's decision of 2026-12-19 (BUGS.md A19): copy PLANC-500 G bit for bit,
     *   so the record lies as real code and files have it; the parser gives a warning of
     *   ours for each such range (fe_packed_range_short, PLANC_D_PACKED_RANGE_SHORT).
     * Evidence: tests/oracle/dcl PKW01, PKW02, PKR02 - the bit number of the BOOLEAN behind
     *   each range in G's PUTBI, and the values read back (section 9 of
     *   docs/measurements/packed-2026-10-13.md; G's operands decoded from the object bytes
     *   in docs/measurements/a19-packed-range-width-2026-12-19.md).
     * Limit: the ND-100 keeps refusing them (PLANC-100 F not measured for such ranges; the
     *   PKN4 (-1:1) case stays refused); the host back end refuses a use of such a
     *   component by name (IRX_BITFIELD short_range, ir.h).
     */
    if (t->lo < 0 && L->machine == 100)
    {
        /* the bits must hold the range as a number with sign */
        int64_t low = -((int64_t)1 << (w - 1));
        int64_t high = ((int64_t)1 << (w - 1)) - 1;
        if (t->lo < low || t->hi > high)
        {
            return -1;
        }
    }
    if (w > (L->machine == 100 ? 16 : 20) && w < 32)
    {
        return -1;
    }
    return w;
}

int fe_packed_range_short(const fe_sym *f)
{
    const fe_type *t = f ? f->type : NULL;
    int64_t low;
    int64_t high;
    int w;

    if (!t || t->kind != TY_INTEGER || !t->has_range || !t->range_known || t->lo >= 0 ||
        f->bit_width == 0)
    {
        return 0;
    }
    w = (int)f->bit_width;
    low = -((int64_t)1 << (w - 1));
    high = ((int64_t)1 << (w - 1)) - 1;
    return t->lo < low || t->hi > high ? w : 0;
}

/*
 * HOW MANY BITS A COMPONENT OF A PACKED RECORD TAKES
 *
 * Rule: BOOLEAN 1. An enumeration: the bits that hold its highest position (3 values 2
 *   bits, 5 values 3). BYTE and INTEGER1 8, INTEGER2 16, INTEGER4 32, INTEGER the machine
 *   word (32 on the ND-500, 16 on the ND-100). INTEGER RANGE (lo:hi): the bits that hold
 *   the larger of |lo| and |hi| - (0:1) 1, (0:2) 2, (0:4) 3, (0:8) 4, (0:16) 5, (0:127) 7,
 *   (0:255) 8, (0:256) 9, (0:65535) 16, (0:65536) 17, (0:1000000) 20, (5:6) 3, (100:103)
 *   7, (-8:7) 4, (-128:127) 8, (-32768:32767) 16. A pointer is a whole word (ND-500).
 *   An array, BYTES or a record is not packed into bits: 0.
 * Why: that is where PLANC-500 G puts the next component, read from the bit numbers of
 *   its GETBF / PUTBF instructions. The Reference Manual says "the next higher power of 2
 *   bits" (RM 11998); the real compiler does not round up to a power of 2.
 * Evidence: tests/oracle/dcl PKR01 (ranges from 0), PKR02 (ranges with a negative bound,
 *   enumerations), PKR03 (INTEGER1, BYTE, INTEGER2, INTEGER, INTEGER4); tests/oracle100
 *   PKL1 for the ND-100 (ranges (0:7), (-8:7), (0:4095), BYTE, an enumeration of three,
 *   INTEGER1, INTEGER, INTEGER4), PKN4 and PKN8 (negative lowest values).
 * Limit - returns -1, the record then has no size and the compile is REFUSED (BUGS.md A2):
 *   - ON THE ND-100 a range with a negative bound that the real compiler's bits cannot
 *     hold. On the ND-500 such a range gets PLANC-500 G's width since 2026-12-19 ((-1:1)
 *     ONE bit, (-129:127) 8, (-3:-2) 2, so 1 reads back as -1 and -129 as 127, PKR02) and
 *     a warning (BUGS.md A19, the comment in pack_width_integer). A range whose highest
 *     value has more binary digits than the size of its lowest one is NOT of this kind:
 *     the real compiler adds a sign bit and holds it right;
 *   - a range of 21 to 31 bits on the ND-500 and of 17 to 31 bits on the ND-100, a range
 *     that holds only 0, an enumeration of one value or of more than 128, a pointer on
 *     the ND-100, an array pointer, a set, REAL: not measured.
 */
static int pack_width(const target_layout *L, const fe_type *t)
{
    int w;

    switch (t->kind)
    {
    case TY_BOOLEAN:
        return 1;
    case TY_BYTE:
        return 8;
    case TY_ENUM:
    {
        const fe_sym *f;
        uint32_t n = 0;
        for (f = t->fields; f; f = f->next)
        {
            n++;
        }
        if (n < 2)
        {
            return -1;
        }
        w = bits_to_hold(n - 1u);
        return w < 8 ? w : -1;
    }
    case TY_INTEGER:
        return pack_width_integer(L, t);
    case TY_POINTER:
        if (L->machine == 100 || (t->base && t->base->kind == TY_ARRAY))
        {
            return -1;
        }
        return 32;
    case TY_REAL:
        /*
         * A REAL IN A PACKED RECORD IS A WHOLE WORD, A REAL8 IS PLACED AS AN ARRAY (ND-500)
         *
         * Rule: a REAL takes 32 bits, so it starts a new pack word at the next byte when the
         *   word in use has bits taken, and is reached as plain bytes (rule 5 of
         *   layout_record). A REAL8 starts at the next byte and the next component starts a
         *   new pack word behind it (rule 3).
         * Evidence: PLANC-500 G, tests/oracle/real RD91 (INTEGER, REAL, REAL8: R.4B and
         *   R.10B) and RD92 (BOOLEAN, REAL, RANGE (0:7), REAL8, BOOLEAN, REAL: F MOVE ..,R.1B;
         *   PUTBF R.5B,35B,3B; D MOVE ..,R.6B; F MOVE ..,R.17B).
         * Limit: the ND-100 is not measured: refused.
         */
        if (L->machine == 100)
        {
            return -1;
        }
        return t->bits == 64 ? 0 : 32;
    case TY_ARRAY:
    case TY_RECORD:
        return 0;
    default:
        return -1;
    }
}

/*
 * THE SIZE OF A BOOLEAN ARRAY PACKED (BITS)
 *
 * Rule: one bit per element. Element i is bit i of a row of bits that starts at the byte
 *   element 0 would lie in; bit 0 of a byte is its TOP bit. The array takes the bytes
 *   from the one that holds its lowest index to the one that holds its highest - on the
 *   ND-100 the WORDS (16 elements each).
 * Why: PLANC-500 G reaches an element with the data type BI, "BI SET1 array(Wn)", where
 *   the operand is the address for index 0 and the register the index (ND-500 bit
 *   addressing); the size follows from that.
 * Evidence: ND-500, tests/oracle/dcl PKD02 (sizes: (0:7) 1, (0:15) 2, (1:8) 2, (8:15) 1,
 *   (1:16) 3, (0:16) 3, (-8:7) 2) and tests/oracle/be PKA01 (bytes printed after stores:
 *   pa(3) and pa(15) of (0:15) give 16 and 1; pb(1), pb(7), pb(16) of (1:16) give 65, 0,
 *   128; pd(-8), pd(-1), pd(7) of (-8:7) give 129 and 1). ND-100, tests/oracle100 PKL1:
 *   (0:15) 2 bytes, (1:16) 4, (0:127) 16, (8:15) 2; pa(3), pa(15) give 16 and 1; pb(1),
 *   pb(16) give 64, 0, 128, 0.
 * Limit: one dimension with bounds known at compile time; anything else returns 0 (no
 *   size, the compile is refused).
 */
static int32_t floor_div(int32_t a, int32_t b)
{
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}

static int bit_array_bytes(const target_layout *L, const fe_sym *y, uint32_t *size)
{
    int32_t per = 8 * (int32_t)L->unit;
    const fe_type *t = y->type;
    if (!t || t->kind != TY_ARRAY || !t->packed || !t->base ||
        (t->base->kind != TY_BOOLEAN &&
         !(t->base->kind == TY_ARRAY && t->base->base && t->base->base->kind == TY_BOOLEAN)))
    {
        return 0;
    }
    if (y->nbounds == 2 && t->base->kind == TY_ARRAY && y->bound_lo[0] == 0 &&
        y->bound_lo[1] == 0 && y->bound_hi[0] >= 0 && y->bound_hi[1] >= 0)
    {
        /* A row of bits of two dimensions, "BOOLEAN ARRAY ARRAY PACKED : pm(0:2,0:9)": the
         * bits one after the other row by row, bit (i,j) is bit i * (length of a row) + j,
         * laid out as a row of one dimension of that many bits. Measured on PLANC-500 G
         * and PLANC-100 F (tests/oracle/be PKU11, PKU25; docs/measurements/
         * bit-rows-2026-12-10.md): SIZE(pm) is 4, after TRUE into (0,3), (1,0), (2,9) the
         * bytes are 16 32 0 4. Limit: both lowest indexes 0 - nothing else was measured. */
        int32_t bits = (y->bound_hi[0] + 1) * (y->bound_hi[1] + 1);
        *size = (uint32_t)(floor_div(bits - 1, per) + 1) * L->unit;
        return 1;
    }
    if (y->nbounds != 1 || y->count == 0 || y->bound_hi[0] < y->bound_lo[0])
    {
        return 0;
    }
    *size =
        (uint32_t)(floor_div(y->bound_hi[0], per) - floor_div(y->bound_lo[0], per) + 1) * L->unit;
    return 1;
}

/*
 * WHERE ONE ELEMENT OF A BOOLEAN ARRAY PACKED (BITS) LIES
 *
 * Rule: element i lies in the byte (i / 8 rounded down) counted from the byte element 0
 *   would lie in, and is bit (i - 8 * that) of the byte, counted from its TOP bit. The
 *   array starts at the byte (ND-100: the first byte of the word) that holds its lowest
 *   index, so the byte counted from the START OF THE ARRAY is
 *       (i / 8 rounded down) - unit * (lowest index / (8 * unit) rounded down)
 *   with unit 1 on the ND-500 and 2 on the ND-100.
 * Why: this is bit_array_bytes() said per element; the ND-500 instructions take the
 *   address for index 0 and the index (BI SET1 array(Wn)).
 * Evidence: the bytes printed after stores. ND-500, tests/oracle/be PKA01: pa(0:15) with
 *   3 and 15 set is 16, 1; pb(1:16) with 1, 7 and 16 set is 65, 0, 128; pd(-8:7) with
 *   -8, -1 and 7 set is 129, 1. ND-100, tests/oracle100 PKL1: pa(0:15) with 3 and 15 set
 *   is 16, 1; pb(1:16) with 1 and 16 set is 64, 0, 128, 0.
 * Limit: as bit_array_bytes (one dimension, known bounds); returns 0 for anything else
 *   and for an index outside the bounds. On the ND-100 the rule was confirmed on
 *   2026-10-13 with arrays whose lowest index is not in the first byte of a word, printed
 *   byte by byte (tests/oracle100 PKM9): pd(8:15), 2 bytes, with 8 and 15 set is 0, 129;
 *   pe(5:20), 4 bytes, with 5, 16 and 20 set is 4, 0, 136, 0; pg(17:40), 4 bytes, with 17,
 *   32 and 40 set is 64, 0, 128, 128. A negative bound is "*** WARNING - NEGATIVE BOUND
 *   ILLEGAL" in PLANC-100 F (the first run of PKM9), so nothing below 0 was printed there.
 */
int fe_bit_element(const target_layout *L, const fe_sym *y, int32_t index, uint32_t *byte,
                   uint32_t *bit)
{
    int32_t per = 8 * (int32_t)L->unit;
    int32_t in_byte;
    uint32_t size;

    if (!bit_array_bytes(L, y, &size) || index < y->bound_lo[0] || index > y->bound_hi[0])
    {
        return 0;
    }
    in_byte = floor_div(index, 8);
    *byte = (uint32_t)(in_byte - ((int32_t)L->unit * floor_div(y->bound_lo[0], per)));
    *bit = (uint32_t)(index - (8 * in_byte));
    return 1;
}

/* Is the type a BOOLEAN ARRAY PACKED (BITS)? */
static int is_bit_array(const fe_type *t)
{
    /* also of two dimensions, BOOLEAN ARRAY ARRAY PACKED (bit_array_bytes, probe PKU11) */
    return t && t->kind == TY_ARRAY && t->packed && t->base &&
           (t->base->kind == TY_BOOLEAN ||
            (t->base->kind == TY_ARRAY && t->base->base && t->base->base->kind == TY_BOOLEAN));
}

/* Size of a component or a data-element of the module: bit_array_bytes for a row of bits,
 * else elements times the size of one. */
/*
 * THE UNUSED BYTE IN FRONT OF BYTES WHOSE LOWEST INDEX IS ODD (ND-100)
 *
 * Rule: on the ND-100 the byte of index k of a BYTES data-element is byte k counted from
 *   a WORD address (the address for index 0), so the data-element starts at the word
 *   that holds the byte of its lowest index: when that index is odd, one unused byte
 *   stands in front of the first element. With two dimensions the index is the one both
 *   make together, "first * length of the second + second". Returns that byte count, 0
 *   or 1; place() adds it to the size of a data-element of the module.
 * Why: PLANC-100 F reaches a BYTES element with LBYT / SBYT - X the index, T the word
 *   address for index 0 - and gives the data-element the words from the one with its
 *   lowest index to the one with its highest.
 * Evidence: tests/oracle100 DA6 - "b1(1:4)" is 3 words (listing 457-461), "b3(3:3)" 1
 *   word reached through the word in front (LR 465 for the word 466), "b6(1:3) := 'xyz'"
 *   the words 000170B 074572B: the x in the LOW byte. MX2 (two dimensions) - "b2(1:16,
 *   1:16)" is 129 words (listing 41, AFL 201) with its entry 8 words in front, "b3(1:3,
 *   0:2)" 5 words, "b5(0:1, 1:3)" 4 words, "b4(2:3, 0:3)" 4 words (lowest index 8: no
 *   byte in front). The chat server CHATSV has "BYTES ARRAY : memberName(1:16, 1:16)":
 *   129 words in its real object (listing 66).
 * Limit: the ND-100 row only (the ND-500 addresses bytes); elements of one byte (BYTES);
 *   one or two dimensions with bounds known at compile time; a lowest index above 0. A
 *   negative bound of BYTES is a warning of PLANC-100 F (NEGATIVE BOUND ILLEGAL) and gets
 *   no byte here: the ND-100 back end refuses such a data-element when it is odd.
 *   Data-elements of the MODULE (place() and the start value in lower.c) and, since the
 *   probe DRD10, components of a record (layout_record). BYTES declared in a routine was
 *   not measured and is refused for the ND-100 (BUGS.md nd100 D13).
 */
uint32_t fe_bytes_pad(const target_layout *L, const fe_sym *y)
{
    uint32_t es = 0;
    uint32_t ea = 0;
    int32_t lowest;
    if (L->machine != 100 || !y->type || y->type->kind != TY_ARRAY || is_bit_array(y->type))
    {
        return 0;
    }
    if (y->nbounds < 1 || y->nbounds > 2 || !type_size(L, y->type, &es, &ea) || es != 1)
    {
        return 0;
    }
    lowest = y->bound_lo[0];
    if (y->nbounds == 2)
    {
        lowest = (lowest * (y->bound_hi[1] - y->bound_lo[1] + 1)) + y->bound_lo[1];
    }
    return lowest > 0 && lowest % 2 != 0 ? 1u : 0u;
}

static int sym_size(const target_layout *L, const fe_sym *y, uint32_t *size, uint32_t *align)
{
    if (is_bit_array(y->type))
    {
        *align = L->unit;
        return bit_array_bytes(L, y, size);
    }
    if (!type_size(L, y->type, size, align))
    {
        return 0;
    }
    *size *= y->count;
    return 1;
}

/* The ND-500 place of an equivalence over a component that ends on a byte, in a PACKED record:
 * a component of 8, 16 or 32 bits with a type of just that size. `g` is the other component,
 * `on_byte` says it ends on a byte. See layout_equivalence. */
static void layout_equivalence_nd500(const target_layout *L, fe_sym *f, const fe_sym *g,
                                     int on_byte, int w, uint32_t size)
{
    /*
     * 8, 16 OR 32 BITS "= a component that starts on a byte" (ND-500): THE BYTES
     * FROM THAT BYTE ON
     *
     * Rule: the component is plain bytes (bit_width 0) that start at the byte
     *   the other component starts at.
     * Why: the manual - an equivalence shares the storage of the other one from
     *   its start (RM 4541). PLANC-500 G does NOT do that for a wider one over a
     *   narrower one: "16 bits = the first 8-bit component" is read one byte in
     *   FRONT of it (H2 := R.37777777777B) and "16 bits = the third" at byte 1
     *   (H2 := R.1B), so its program prints 1 and 515 where the bytes 1 2 3 4
     *   hold 258 and 772. PLANC-100 F prints 258 and 772. Ours follows the
     *   manual: a WRITTEN DIFFERENCE from PLANC-500 G (BUGS.md A18;
     *   tests/bytes/OPEN, dcl/PKR05).
     * Evidence: tests/oracle/dcl PKR05, listing 324B and 373B, and PKR05.out;
     *   tests/oracle100 PKL1.out (258, 772).
     * Limit: a component of 8, 16 or 32 bits with a type of just that size,
     *   over a component that starts on a byte. Anything else (some bits "= "
     *   another, or over a component that does not start on a byte) gets no
     *   place and is refused by name: which bits the manual means there is not
     *   said, and the real compiler was not measured. The ND-100 keeps the
     *   branch of layout_equivalence for a whole pack word (measured right, PKL1).
     */
    /*
     * CARD R8 (2026-10-13): THE ND-500 PLACE IS THE REAL COMPILER'S, NOT THE
     * MANUAL'S (owner's rule "copy the real compiler"; the block above is the
     * record of what was built before and of the manual's reading).
     *
     * Rule (ND-500, RECORD PACKED, a component of 8, 16 or 32 bits with a type of
     *   just that size, declared "= g" with g ending on a byte):
     *   8 or 16 bits  END where g ends: the last byte of the component is the
     *                 last byte of g. Over a narrower g it so starts IN FRONT of g
     *                 (16 bits over the first byte of a record start one byte in
     *                 front of the record: the offset is -1, kept as the 32-bit
     *                 number 37777777777B as the real object has it); over a wider
     *                 g it is the LOW end of g.
     *   32 bits       over an 8-bit g: the four-byte pack word that holds g.
     * Evidence, every line run on PLANC-500 G (tests/oracle/dcl, listings in
     *   tests/bytes/golden):
     *   PKR08  16 bits over each of four bytes, in a record with four known bytes
     *          on each side: reads 1029 1286 1543 1800 from the bytes 4 5 6 7 8
     *          (the manual's place gives 1286 1543 1800 2057); a store of 25700
     *          changes the byte in front of the named one and the named one.
     *   PKR09  32 bits over the first and over the third byte: both 84281096, the
     *          bytes 5 6 7 8, and a store fills those four; 8 bits over each of
     *          two halfwords: the LOW byte (2 and 4 from 258 and 772).
     *   PKR10  a record of eight bytes: 32 bits over the fifth, sixth and eighth
     *          byte are all W2 := R.4B (151653132); 16 bits over the fifth byte are
     *          H2 := R.3B (2057) - across the two pack words.
     *   PKR11  16 and 8 bits over an INTEGER4 and over an INTEGER2, with and
     *          without a sign: H2 := R.2B, R.6B; BY2 := R.3B, R.7B; BY3 := R.13B;
     *          BY2 := R.11B - always the low end (772 1800 4 8 1800 12 10).
     *   PKR05  the probe this began with: 1 and 515.
     * docs/be-nd500/byte-differences.md 33; BUGS.md A18.
     * Limit: 32 bits over a g that is not one byte of a pack word and does not
     *   start a pack word (the whole-pack-word branch of layout_equivalence) was not
     *   measured: no place, refused by name. An array, BYTES or a record declared "= g" starts where
     *   g starts (the branch for w == 0; PKR05, c12).
     */
    if (L->machine != 100 && on_byte && (w == 8 || w == 16) &&
             (uint32_t)w == 8u * size)
    {
        uint32_t gbytes = g->bit_width ? g->bit_width / 8u : g->size;
        f->offset = f->offset + gbytes - size; /* may wrap below 0: see above */
        f->placed = 1;
    }
    else if (L->machine != 100 && on_byte && w == 32 && size == 4 && g->bit_width == 0 &&
             g->size == 1 && !g->same_as)
    {
        /* g is one byte of a pack word, reached as plain bytes (rule 5) */
        f->offset = g->word_at; /* the pack word that holds g */
        f->placed = 1;
    }
}

/* Rule 6 of layout_record: "name = other" (an equivalence) takes no room and starts where
 * the other one starts. `w` is the pack width of the component, `wbits` the bits of a pack
 * word. The component keeps no place when the measured place is not sound (see below). */
static void layout_equivalence(const target_layout *L, const fe_type *rec, fe_sym *f, uint32_t size,
                               int w, uint32_t wbits)
{
    const fe_sym *g = f->same_as;
    int on_byte = g->bit_width == 0 || (wbits - g->bit_first - g->bit_width) % 8u == 0;
    f->placed = 0;
    f->size = size;
    if (!g->placed || g->kind != SY_FIELD)
    {
        return;
    }
    f->offset = g->offset;
    if (g->bit_width)
    {
        f->offset += (wbits - g->bit_first - g->bit_width) / 8u;
    }
    if (!rec->packed)
    {
        f->placed = 1;
    }
    else if (w == 0)
    {
        f->placed = on_byte && (L->machine != 100 || f->offset % 2u == 0);
    }
    else if (w > 0 && g->at_word_top &&
             ((uint32_t)w == wbits || (L->machine == 100 && w == 32)) &&
             (uint32_t)w == 8u * size)
    {
        f->placed = 1;
    }
    else
    {
        layout_equivalence_nd500(L, f, g, on_byte, w, size);
    }
}

/* Where layout_record is in the record: the next free byte (not packed) or the start of the
 * pack word in use (packed), the bits of that word taken, and the size of a pack word. */
typedef struct
{
    uint32_t pos;
    uint32_t used;
    uint32_t wbytes;
    uint32_t wbits;
} pack_cursor;

/* One simple or composite component of a PACKED record (rules 1 to 5 of layout_record). `w` is
 * its pack width. Returns 0 when the record gets no size (rec_size is 0), else 1. */
static int layout_packed_field(const target_layout *L, fe_type *rec, fe_sym *f, uint32_t size,
                               int w, pack_cursor *cur)
{
    const uint32_t wbits = cur->wbits;
    /* ND-100: a row of bits of one dimension with lowest index 0 to 31 is placed by rule
     * 3, the next word, as many words as bit_array_bytes gives, element i bit (i MOD 16)
     * of word (i / 16) counted from the word index 0 would lie in: PLANC-100 F,
     * tests/oracle100 PKQ1 - BOOLEAN, BOOLEAN ARRAY PACKED (0:9), BOOLEAN is three words,
     * and "v.i2(3)" is LDX * (the address of v) ; AAX 1; PKQ6 - (1:10) the same three
     * words, i2(1), (3), (7), (8), (10) set print the word as 81 160; INTEGER, (5:24),
     * INTEGER is four words, c2(5), (17), (24) set print 4 0 64 128, AAX 1 for both;
     * PKQ7 - (0:9) first: word 0, no AAX; PKQD - BOOLEAN, (12:27), BOOLEAN is four words,
     * d2(12), (20), (27) set print 0 8 8 16; BOOLEAN, (16:40), BOOLEAN is four words,
     * e2(16), (37), (40) set print 128 0 4 128, the row from word 1, and "w.e2(n)" is LDX *
     * with no AAX: index 0 lies in word 0. (17 for a row of the module: PKM9.) PKQH -
     * BOOLEAN, (40:60), BOOLEAN is eight bytes, the row words 2 and 3 of index 0 placed
     * from word 1; BOOLEAN, (33:47), BOOLEAN six bytes; "u.d2(40)" is LDX * ; AAX -1 for
     * both, the word index 0 would lie in in front of the record (PKQH.CODE 705-706). A
     * lowest index below 0 is the warning NEGATIVE BOUND ILLEGAL and a size of its own: the
     * row takes (highest index / 16 rounded down) - (lowest index / 16 rounded towards 0) + 1
     * words, while the word of index 0 is still counted with the lowest index rounded down
     * (the AAX in packed_field_bit_elem, lower.c). So index 0 can lie past the row, on the
     * component behind it. Measured, a BOOLEAN in front and one behind unless named
     * (tests/oracle100, SIZE and AAX): PKQI and PKQJ (-3:12) 6, AAX 2; PKQK (-1:14) 6, 2;
     * PKQL (-16:15) 8, 2; PKQM (-3:30) 8, 2; PKQN (-20:-5) 6, 3; PKQO (-3:12) first 4, 1;
     * PKQP (-17:-2) 6, 3; PKQQ (-5:40) 10, 2; PKQT (-20:10) 8, 3; PKQU (-17:20) 10, 3;
     * PKQV (-33:-20) 6, 4. In PKQJ index 0 is the top bit of the word of the BOOLEAN
     * behind: d2(2), d2(12) and that BOOLEAN set read 160 8 through BYTES over the record. */
    int nd100_bit_row = L->machine == 100 && f->type->kind == TY_ARRAY && f->type->packed &&
                        f->type->base && f->type->base->kind == TY_BOOLEAN && f->nbounds == 1;
    if (nd100_bit_row && f->bound_lo[0] < 0 && f->bound_hi[0] >= f->bound_lo[0])
    {
        size = (uint32_t)(floor_div(f->bound_hi[0], 16) - f->bound_lo[0] / 16 + 1) * 2u;
    }
    if (w < 0 || (w == 0 && L->machine == 100 && f->type->kind == TY_ARRAY && f->type->base &&
                  f->type->base->kind != TY_BYTE && !nd100_bit_row))
    {
        rec->rec_size = 0; /* not measured: see the limit in the comment of layout_record */
        return 0;
    }
    if (w == 0 || (uint32_t)w > wbits)
    {
        /* rule 3, and on the ND-100 the 32 bits that are two whole words */
        cur->pos += (cur->used + 7u) / 8u;
        cur->pos = (cur->pos + L->unit - 1u) / L->unit * L->unit;
        f->offset = cur->pos;
        f->size = size;
        f->placed = 1;
        f->at_word_top = 1;
        cur->pos += size;
        cur->pos = (cur->pos + L->unit - 1u) / L->unit * L->unit;
        cur->used = 0;
        return 1;
    }
    if (cur->used + (uint32_t)w > wbits)
    { /* rule 2 */
        cur->pos += (cur->used + 7u) / 8u;
        cur->pos = (cur->pos + L->unit - 1u) / L->unit * L->unit;
        cur->used = 0;
    }
    f->at_word_top = cur->used == 0;
    f->word_at = cur->pos;
    if (cur->used % 8u == 0 && (uint32_t)w == 8u * size &&
        (w == 8 || w == 16 || (uint32_t)w == wbits))
    {
        f->offset = cur->pos + (cur->used / 8u); /* rule 5: plain bytes */
        f->size = size;
    }
    else
    {
        f->offset = cur->pos;
        f->size = cur->wbytes;
        f->bit_width = (uint8_t)w;
        f->bit_first = (uint8_t)(wbits - cur->used - (uint32_t)w);
    }
    f->placed = 1;
    cur->used += (uint32_t)w;
    return 1;
}

/*
 * "name MOD 4" IN A RECORD PACKED (ND-500)
 *
 * Rule: for a component of whole bytes reached as plain bytes (INTEGER1, INTEGER2 or
 *   INTEGER: 8, 16 or 32 bits, a type of just that size):
 *   - it fits into what is left of the pack word in use, the word starts on a multiple of
 *     4 and it takes at least the bits used so far: it starts AT THE START OF THAT WORD,
 *     over the components already there, and the word is filled again from its top bit;
 *   - it does not fit: it starts at the next multiple of 4 behind the last byte that holds
 *     a bit, as a new pack word.
 *   The record ends with the last byte that holds a bit counted from the component on (rule
 *   4 of layout_record), so a component it lies over does not make the record longer.
 * Why: these are the places and sizes PLANC-500 G gives. The manual (RM 5257) says "a
 *   multiple of the resulting value" and says nothing of packed records; G's placing one
 *   component over another is written in docs/real-compiler-faults.md.
 * Evidence, PLANC-500 G (SIZE printed; the place read from the store in the listing):
 *   tests/oracle/dcl MD06: INTEGER1 c; INTEGER2 a MOD 4 is SIZE 2. Probes run 2026-12-19
 *   (MDP1, MDP2, not in the corpus; the table in docs/measurements/cross-compiler-gaps-2026-12-17.md row 22):
 *   the same record, a at R.0B; INTEGER1 c; INTEGER2 a MOD 4; INTEGER1 e: SIZE 3, a at
 *   R.0B, e at R.2B; INTEGER2 c; INTEGER2 a MOD 4: SIZE 2, a at 0; BOOLEAN b; INTEGER1 c
 *   MOD 4: SIZE 1, c at R.0B and b bit 37B of the word at 0; INTEGER2 a MOD 4 alone: 2;
 *   INTEGER1 c1 to c5; INTEGER2 a MOD 4: SIZE 6, a at R.4B (over c5); INTEGER1 c; INTEGER1
 *   d MOD 4: 1; does not fit - INTEGER1 c; INTEGER a MOD 4: SIZE 8, a at R.4B; INTEGER c;
 *   INTEGER2 a MOD 4: 6, a at 4; INTEGER1 c1 to c3; INTEGER2 a MOD 4: 6, a at 4.
 * Limit: any other MOD value in a packed record does not follow this rule (MOD 8 and 16
 *   after one INTEGER1 start at 8 and 16, MOD 1, 2, 3 at the next multiple of the byte
 *   counter: MDP1, MDP2) and stays refused, as do MOD 4 on a component of bits, an array,
 *   BYTES or a record, a pack word that does not start on a multiple of 4, a component
 *   narrower than the bits already used (where the record ends is not measured), and the
 *   ND-100 (PLANC-100 F: SIZE 6 for MD06's record, tests/oracle100 RMD2). Returns 1 with the
 *   cursor set for the component, 0 when it is not this case.
 */
static int layout_packed_mod4(const target_layout *L, const fe_sym *f, uint32_t size, int w,
                              pack_cursor *cur)
{
    uint32_t at;
    if (L->machine == 100 || f->mod_value != 4u || cur->wbytes != 4u ||
        !(w == 8 || w == 16 || w == 32) || (uint32_t)w != 8u * size)
    {
        return 0;
    }
    if (cur->used + (uint32_t)w <= cur->wbits)
    {
        if (cur->pos % 4u != 0u || cur->used > (uint32_t)w)
        {
            return 0;
        }
        at = cur->pos;
    }
    else
    {
        at = cur->pos + (cur->used + 7u) / 8u;
        at = (at + 3u) / 4u * 4u;
    }
    cur->pos = at;
    cur->used = 0;
    return 1;
}

/*
 * Gives every component of a record its place and the record its size.
 *
 * A RECORD THAT IS NOT PACKED: each component aligned from the start of the record, as
 * the table at the head says.
 *
 * A PACKED RECORD - the rule, measured on both real compilers:
 *   1. The record is filled one PACK WORD at a time (32 bits on the ND-500, 16 on the
 *      ND-100), each word from its top bit down, in the order of the components.
 *   2. A simple component takes the bits pack_width() gives. If they do not fit into
 *      what is left of the word, a NEW WORD starts - on the ND-500 at the next BYTE
 *      after the bits used so far, on the ND-100 at the next 16-bit word. No simple
 *      component lies across two pack words (RM 12000).
 *   3. An array, BYTES or a record starts at the next byte (ND-100: word) and the next
 *      component starts a new pack word behind it.
 *   4. The record ends with the last byte (ND-100: word) that holds a bit.
 *   5. A component that takes 8 bits or 16 bits and starts on a byte of the word, with a
 *      type of just that size (INTEGER1, BYTE, a range of 8 bits; INTEGER2, a range of 16
 *      bits), and one that takes the whole word, is reached as plain bytes: bit_width
 *      stays 0. Every other simple component is `bit_width` bits, lowest bit `bit_first`.
 *   6. "name = other" (an equivalence): the component takes no room and starts where
 *      the other one starts.
 * Why: these are the places PLANC-500 G and PLANC-100 F store to, and rule 5 is where
 *   PLANC-500 G writes BY and H instructions in place of GETBF / PUTBF.
 * Evidence (ND-500, tests/oracle/dcl): PKR04 - 20 bits then 16: the 16 lie in bytes 3 and
 *   4 (H2 =: R.3B), the BOOLEANs behind them are bits 15 and 14 of the word at byte 3;
 *   20 bits then 12: the same word, PUTBF R.0B,0B,14B, and the BOOLEAN behind is a new
 *   word at byte 4; BOOLEAN, BYTES (0:2), BOOLEAN: bytes 0, 1-3, 4; a packed record or
 *   an INTEGER ARRAY inside the same way; four ranges of 8 bits are BY3 =: R.1B and so
 *   on, two of 16 bits H2 =: R.4B:S; INTEGER1, INTEGER2, INTEGER1, INTEGER2, BOOLEAN is
 *   bytes 0, 1-2, 3, 4-5 and bit 15 of the word at byte 4 (W2 PUTBI R.4B:S,17B, listing
 *   1612B - the top bit of byte 6). PKR03 - BOOLEAN, INTEGER,
 *   BOOLEAN: W MOVE ..,R.1B and PUTBI R.5B,37B. Tutorial T0903 (7 bytes). PKD01 (sizes).
 *   PKR05 - rule 6: sizes 4 and 46 for the records of ND's SLIB definitions, 9 for a
 *   record that is not packed with INTEGER1, INTEGER, INTEGER2 = the INTEGER, INTEGER1.
 *   ND-100, tests/oracle100 PKL1 (bytes printed after stores, sizes 2, 8, 4, 4, 6, 12, 46;
 *   the record of RM 12004 lies as the manual draws it).
 * Limit - what makes the record have NO size (rec_size 0; every data-element of it is
 *   refused by name, BUGS.md A2): a component pack_width() refuses; on the ND-100 an
 *   array in a packed record other than BYTES and a row of bits with lowest index 0
 *   (layout_packed_field, tests/oracle100 PKQ1).
 *   An equivalence in a PACKED record is only placed where the measured place is sound:
 *   the component is an array, BYTES or a record and the other one starts on a byte, or
 *   it takes a whole word (ND-100: also two) and the other one starts a pack word, or
 *   (ND-500) it is 8, 16 or 32 bits over a component that starts on a byte - there
 *   PLANC-500 G itself is off: "16 bits = an 8-bit component" is read one byte in FRONT
 *   of that component (PKR05: H2 := R.-1B, the program prints 1 where the two bytes hold
 *   258), and ours follows the manual and reads the two bytes (the comment at that
 *   branch below; BUGS.md A18). Any other equivalence in a packed record gets no place
 *   and using it is refused; the record keeps its size.
 */
static void layout_record(const target_layout *L, fe_type *rec)
{
    fe_sym *f;
    pack_cursor cur;

    cur.pos = 0;  /* not packed: next free byte. Packed: where the pack word in use starts */
    cur.used = 0; /* packed: bits of that word taken, from the top */
    cur.wbytes = pack_word_bytes(L);
    cur.wbits = 8u * cur.wbytes;
    f = rec->fields;

    /*
     * A VARIANT ("TYPE v = base RECORD [PACKED] ... ENDRECORD", RM 5272)
     *
     * Rule: the components of the base record keep the places the base record gave them,
     *   and the variant's own components are laid out behind the whole base record, from
     *   the byte (ND-100: the word) where the base record ends, by the variant's own PACKED
     *   or not. PACKED on the variant does not pack the base part.
     * Why: those are the sizes PLANC-500 G and PLANC-100 F give.
     * Evidence: tests/oracle/dcl QM11 (PLANC-500 G): base of four BOOLEANs, not packed, is
     *   (REP,1 20B) = 16 bytes; "base RECORD PACKED BOOLEAN : b1" is (REP,1 21B) = 17 bytes
     *   and SIZE prints 17; the same five BOOLEANs in one RECORD PACKED are 1 byte.
     *   tests/oracle100-fe QM11 (PLANC-100 F): the same source prints 8 10 2.
     * Limit: a variant of a PACKED base record is not measured (whether its own bits go on
     *   in the base's last pack word): such a record gets no size and is refused (BUGS.md
     *   A2). A variant of a base without components, and one of a not packed base that
     *   is not packed itself, give the places they gave before this rule.
     */
    if (rec->base && rec->base->kind == TY_RECORD)
    {
        const fe_sym *b;
        /* a base record without components ("TYPE SLiocArg = RECORD ENDRECORD" of ND's SLIB
         * definitions) has size 0 and adds nothing */
        if (rec->base->fields && (rec->base->rec_size == 0u || rec->base->packed))
        {
            rec->rec_size = 0;
            return;
        }
        for (b = rec->base->fields; b && f; b = b->next)
        {
            f = f->next; /* the copy of b: its place is the base record's */
        }
        cur.pos = rec->base->rec_size;
    }

    for (; f; f = f->next)
    {
        uint32_t size;
        uint32_t align;
        int w;

        f->bit_width = f->bit_first = f->at_word_top = 0;
        f->word_at = 0;
        if (!L->records || f->kind != SY_FIELD || !f->type || f->count == 0 ||
            !sym_size(L, f, &size, &align))
        {
            rec->rec_size = 0; /* a component of unknown size */
            return;
        }
        w = rec->packed && f->count == 1 ? pack_width(L, f->type) : 0;
        if (f->field_mod == 1 && rec->packed && !f->same_as &&
            layout_packed_mod4(L, f, size, w, &cur))
        {
            /* MOD 4 in a RECORD PACKED on the ND-500: the place is set, the component is
             * laid out below as the next one of a new pack word */
        }
        else if (f->field_mod == 2 || (f->field_mod && (rec->packed || f->same_as)))
        {
            /* MOD with a value that is not a constant at or above 0, MOD in a RECORD PACKED
             * and MOD on an equivalence: not measured, so the record gets no size and is
             * refused (BUGS.md B12, QF04). MOD 4 in a packed record on the ND-500 is built
             * above (layout_packed_mod4). One point each was read for PACKED and it does not
             * follow the rule below: "RECORD PACKED INTEGER1 : c; INTEGER2 : a MOD 4" is SIZE 2
             * on PLANC-500 G (probe tests/oracle/dcl MD02) and 6 on PLANC-100 F (probe
             * tests/oracle100 RMD2). */
            rec->rec_size = 0;
            return;
        }
        if (f->same_as)
        { /* rule 6 */
            layout_equivalence(L, rec, f, size, w, cur.wbits);
            continue;
        }
        if (!rec->packed)
        {
            if (f->field_mod == 1 && f->mod_value > 0)
            {
                /*
                 * "name MOD n" IN A RECORD THAT IS NOT PACKED
                 *
                 * Rule: the component starts on the next multiple of n BYTES from the start
                 *   of the record, IN PLACE OF its own alignment - also when n is smaller
                 *   than that alignment. On the ND-100 the place is then rounded up to the
                 *   next word, and BYTES with an odd lowest index get their unused byte
                 *   behind that (as without MOD). MOD 0 is no MOD: the component's own
                 *   alignment. The record's size is not rounded up to n: it ends with its
                 *   last component, as without MOD, and an array of such records has nothing
                 *   between its elements.
                 * Why: those are the sizes and places PLANC-500 G and PLANC-100 F give. The
                 *   manual (RM 5257) says only "a multiple of the resulting value".
                 * Evidence: PLANC-500 G, tests/oracle/dcl - QF04: INTEGER1 c then INTEGER2
                 *   a MOD 4, b MOD 4 is SIZE 10. MD01 (SIZE): INTEGER1 c then
                 *   INTEGER1 d MOD 4: 5; INTEGER2 a MOD 1: 3; INTEGER1 d MOD 3: 4; MOD 4 on
                 *   the first component: 2 (with one more INTEGER1); INTEGER2 a MOD 8: 10;
                 *   INTEGER4 d MOD 2: 6; INTEGER2 a MOD 4 then INTEGER1: 7; INTEGER1 d MOD
                 *   5: 6. MD02: a record of 3 bytes MOD 4: 8; INTEGER1 ARRAY (1:3) MOD 4:
                 *   7; BYTES (0:2) MOD 4: 7; an array of two records of 7 bytes: 14. MD03:
                 *   the values stored into a, b (MOD 4) and e (MOD 3, at 12) read back,
                 *   SIZE 13. MD04: INTEGER2 a MOD 0 after INTEGER1: 4. PLANC-100 F,
                 *   tests/oracle100 - RMD1: 6 4 6 4 10 6 8 8 for the records of MD01
                 *   (MOD 3 and MOD 5 after one word: 4 and 6, the next word after the
                 *   multiple); RMD2: 8 10 8 16; RMD3: SIZE 14, values read back; RMD4:
                 *   MOD 0 gives 4, INTEGER then BYTES ob(1:4) MOD 4 then INTEGER: 12.
                 * Limit: MOD in a RECORD PACKED, on an equivalence and with a value that
                 *   is not a constant at or above 0 are refused (above).
                 */
                cur.pos = (cur.pos + f->mod_value - 1u) / f->mod_value * f->mod_value;
                cur.pos = (cur.pos + L->unit - 1u) / L->unit * L->unit;
            }
            else
            {
                cur.pos = (cur.pos + align - 1u) / align * align;
            }
            /* ND-100: BYTES with an odd lowest index have one unused byte in front, as a
             * data-element of the module has (fe_bytes_pad): "BYTES : ob(1:4)" after one
             * word takes the words 1 to 3 and the next component lies at word 4 (probe
             * tests/oracle100 DRD10, the real PLANC-100 F object). The offset is where the
             * first used byte lies, so the address for index 0 is the even byte before. */
            cur.pos += fe_bytes_pad(L, f);
            f->offset = cur.pos;
            f->size = size;
            f->placed = 1;
            cur.pos += size;
            continue;
        }
        if (!layout_packed_field(L, rec, f, size, w, &cur))
        {
            return;
        }
    }
    if (rec->packed)
    {
        cur.pos += (cur.used + 7u) / 8u;
        cur.pos = (cur.pos + L->unit - 1u) / L->unit * L->unit;
    }
    else
    {
        /* A record that is not packed ends on a whole unit: on the ND-100 a record whose
         * last component is BYTES of an odd length is rounded up to the next word. PLANC-100
         * F: "INTEGER1 : c; BYTES : bb(0:2)" is SIZE 6, "BYTES : bb(0:2)" alone 4, an array
         * of two of the first 12 (probe tests/oracle100 RMD6); "INTEGER1 : c; BYTES :
         * bb(0:2) MOD 4" is 8 (RMD2). On the ND-500 the unit is 1 and nothing changes. */
        cur.pos = (cur.pos + L->unit - 1u) / L->unit * L->unit;
    }
    rec->rec_size = cur.pos;
}

/* Gives a newly declared data-element its place in the data area of its module. Only
 * module-level data is placed here; locals of a routine live in its stack frame, which
 * the back end lays out. `no_storage`: an equivalence, an import or a predeclaration -
 * the name gets no room of its own. */
static void place(parser *p, fe_sym *y, int no_storage)
{
    uint32_t size;
    uint32_t align;
    planc_result *res = p->res;
    fe_sym **grown;

    scope *msc = p->sc;
    /*
     * A READ DATA-ELEMENT OF A ROUTINE LIES IN THE DATA AREA OF THE MODULE (ND-500)
     *
     * Rule: a data-element declared READ inside a routine, and a LABEL READ there, get
     *   their room in the data area of the module, at the place the data counter has
     *   reached, as a data-element of the module declared at that point would; they take
     *   no word of the frame. A LABEL READ takes 4 bytes.
     * Why: PLANC-500 G lays them out so (the manual says nothing of where they lie).
     * Evidence: PLANC-500 G, tests/oracle/dcl QD34 ("LABEL READ : l1" in r1: (REP,1 4B)
     *   at 2264B, behind the stack), QV01 ("LABEL READ : l2" at 2274B behind v1 and n;
     *   the INTEGER k of the frame is B.30B, behind the VOID v2 at B.24B), QV05
     *   ("INTEGER READ : ir" at 2270B and "LABEL READ : l2" at 2274B, both in the
     *   routine; k is B.24B; m of the module behind the routine at 2300B).
     * Limit: the ND-100 is not measured and keeps them where it did. A LABEL READ was
     *   only measured where the data counter stood on a multiple of 4: elsewhere it is
     *   not placed, and lower_local refuses it by name. A routine inside a routine, an
     *   INLINE routine and a start value were not measured: lower.c refuses those.
     */
    if (p->lay->machine == 500 && p->sc->kind == SC_OUTER && p->res->routine && !no_storage && y->type &&
        y->type->access == ACC_READ && (y->kind == SY_VAR || y->kind == SY_LABEL))
    {
        while (msc && msc->kind != SC_MODULE)
        {
            msc = msc->up;
        }
        if (!msc)
        {
            return;
        }
        if (y->kind == SY_LABEL)
        {
            if (msc->data_size % 4u != 0)
            {
                return;
            }
            y->count = 1;
        }
    }
    else if (y->kind != SY_VAR || p->sc->kind != SC_MODULE || no_storage || !y->type)
    {
        return;
    }
    if (y->kind == SY_LABEL)
    {
        size = 4;
        align = 4;
    }
    else if ((y->count == 0 && !y->empty) || !sym_size(p->lay, y, &size, &align))
    {
        return;
    }
    if (y->count)
    {
        size += fe_bytes_pad(p->lay, y); /* ND-100: BYTES with an odd lowest index */
    }
    /*
     * AN ARRAY OF RECORDS STARTS ON A MULTIPLE OF FOUR (ND-500)
     *
     * Rule: a data-element of the module that is an array whose elements are records is
     *   aligned to four bytes; its elements follow each other with nothing between. One
     *   record alone is not aligned (the table at the head).
     * Why: PLANC-500 G lays it out so; ours put the array where the data counter stood
     *   and every data-element behind it lay up to three bytes too low.
     * Evidence: tests/oracle/dcl AL01 - after a byte at 2314B "hrec ARRAY : ha(1:2)"
     *   (INTEGER2, INTEGER1: 3 bytes each, 6 in all) lies at 2320B, not at 2315B or
     *   2316B, while "hrec : h1" after a byte at 2310B lies at 2311B; arrays of INTEGER1
     *   and BYTES are not aligned (2343B, 2347B). tests/oracle/exp USE01 line 9: "prec
     *   ARRAY : ra(1:3)" (14 bytes each) at 2304B behind a record that ends at 2302B.
     * Limit: measured for a data-element of the module only. An array of records as a
     *   component of a record or as a local of a routine is not measured and is laid out
     *   as before. The ND-100 row is not touched: every data-element starts on a word
     *   there already.
     */
    if (p->lay->machine == 500)
    {
        const fe_type *et = y->type;
        while (et && et->kind == TY_ARRAY)
        {
            et = et->base;
        }
        if (y->type->kind == TY_ARRAY && et && et->kind == TY_RECORD && align < 4u)
        {
            align = 4u;
        }
    }
    msc->data_size = (msc->data_size + align - 1u) / align * align;
    y->offset = msc->data_size;
    y->size = size;
    y->placed = 1;
    y->data_align = (uint8_t)align;
    msc->data_size += y->size;
    grown = realloc(res->data, (res->ndata + 1) * sizeof *res->data);
    if (!grown)
    {
        fputs("libplancfe: out of memory\n", stderr);
        abort();
    }
    res->data = grown;
    res->data[res->ndata++] = y;
}
