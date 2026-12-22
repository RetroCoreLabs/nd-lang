/*
 * packed.inc - part of lower.c: what the lowering does with data the real compilers pack
 * by BITS (RECORD PACKED, BOOLEAN ARRAY PACKED, BITS).
 *
 * WHERE THE BITS LIE is the front end's business and is built for both machines:
 * layout_record, pack_width and bit_array_bytes in layout.inc, with the measured rule and
 * its probes. This file is about the CODE.
 *
 * WHAT IS BUILT
 *   - A component of a packed record that the real compiler reaches as plain bytes (rule
 *     5 of layout_record: 8 or 16 bits on a byte of the pack word with a type of that
 *     size, or the whole word) is an ordinary record component: nothing here is needed.
 *   - A whole BOOLEAN ARRAY PACKED of the module as an argument: its descriptor
 *     (packed_bit_array_argument).
 *   - ND-500 layout (the ND-500 back end and the host back end), since 2026-10-13: a
 *     component of some bits READ AS A VALUE and as the TARGET OF A PLAIN STORE
 *     (packed_bit_field -> IRX_BITFIELD), an element of a BOOLEAN ARRAY PACKED read and
 *     stored - of the module, declared in a routine, or a parameter (packed_bit_elem ->
 *     IRX_BITELEM, packed_local_bits). The code PLANC-500 G writes for each is at the
 *     back end: src/planc/be-nd500/packed.inc.
 *
 * WHAT IS NOT BUILT - refused here by name, BUGS.md A2
 *   - Every other use of such a place: ADDR of it and MONITOR_CALL (and, on the ND-100,
 *     everything but a read and a plain store). ++ and --, :=:, a WRITE or READ WRITE
 *     parameter and the control variable of a FOR were measured on PLANC-500 G on
 *     2026-10-13 (tests/oracle/be PKU01 to PKU05; the code is section 11 of
 *     docs/measurements/packed-2026-10-13.md) and are BUILT for the ND-500 layout since
 *     round fifteen (lower.c sets bits_ok for them when data_layout is not 100; the back
 *     end stops the compile by name for the forms it did not measure). ADDR gives a wrong
 *     address in the real compiler and stays refused. packed_take_bits is how the built
 *     uses are told from the rest: lower_expr sets lowerer.bits_ok just before it lowers
 *     a place it reads, stores into, counts, exchanges or passes as a WRITE parameter, and
 *     the place takes the mark.
 *   - A BOOLEAN ARRAY PACKED inside a record (PLANC-500 G: the address into a word of the
 *     frame, BI SET1 IND(B.24B)(W2) - probes tests/oracle/dcl PKR04, tests/oracle/be
 *     PKU10; built 2026-12-10 for a record of the module, packed_field_bit_elem in
 *     lower.c), one of two dimensions (PKU25, PKU11; built 2026-12-10 with lowest indexes
 *     0), a start value of one declared in a routine, one declared in a routine as an
 *     argument (not measured).
 *   Also built on the ND-500 layout: the start value of a record with components of
 *   some bits (packed_field_init, probe PKU09).
 *   - On the ND-100 (measured 2026-10-13 on PLANC-100 F, tests/oracle100 PKM1 to PKM9
 *     and PKN1 to PKN6; the code is src/planc/be-nd100/emit100_packed.inc): built are the same
 *     two uses of a component of some bits and of an element of a row of bits of the
 *     module or of a parameter, the row as an argument, and the start values; since
 *     2026-12-10 an element of a row in a record of the module and of a row of two
 *     dimensions (tests/oracle100 PKQ1, PKQ2). Refused:
 *     a row of bits declared in a routine (BUGS.md nd100 D13) and INTEGER1 ARRAY PACKED
 *     elements (PLANC-100 F reads them without sign: BUGS.md A20).
 *
 * What a later change must not do: lower a component with bit_width set, or an element
 * of a bit array, as plain storage of the size of its type. That is what happened until
 * 2026-10-12 (four bytes for each BOOLEAN) and it compiled programs that were wrong.
 */

static ir_expr *fit(lowerer *lw, ir_expr *e, int size);
static ir_expr *lower_expr(lowerer *lw, const fe_node *n);
static uint32_t frame_alloc(lowerer *lw, uint32_t size, uint32_t align);

static int packed_is_bit_array(const fe_type *t)
{
    return t && t->kind == TY_ARRAY && t->packed && t->base && t->base->kind == TY_BOOLEAN;
}

/* Is the type a row of bits of two dimensions, BOOLEAN ARRAY ARRAY PACKED (probe PKU11)? */
static int packed_is_bit_row2(const fe_type *t)
{
    return t && t->kind == TY_ARRAY && t->packed && t->base && t->base->kind == TY_ARRAY &&
           t->base->base && t->base->base->kind == TY_BOOLEAN;
}

/* Is the place that is being lowered one of the two uses that are built - read as a
 * value, or the target of a plain store? The mark is taken: whatever is lowered inside
 * the place (an index, a pointer) starts without it. */
static int packed_take_bits(lowerer *lw)
{
    int ok = lw->bits_ok;
    lw->bits_ok = 0;
    return ok;
}

/* "record . name" where the component is some bits of a pack word and the use is not
 * built, or an equivalence the real compiler itself places wrongly: refused by name.
 * Returns 1 when it refused. `bits`: packed_take_bits said the use is one that is built. */
static int packed_component_refused(lowerer *lw, const fe_node *at, const fe_sym *fld, int bits)
{
    if (!fld)
    {
        return 0;
    }
    /* The ND-100 is no longer refused as a whole here (it was until 2026-10-13, when
     * nothing but the layout was measured): a read and a plain store of a component of
     * some bits are measured on PLANC-100 F (tests/oracle100 PKM1 to PKM5, PKN5, PKN6;
     * docs/be-nd100/data-patterns.md section 3) and built in
     * src/planc/be-nd100/emit100_packed.inc. Every other use falls to the refusal below on
     * the ND-100 too: none of them was measured on PLANC-100 F. */
    if (fld->bit_width && !bits)
    {
        /* ++ and -- (tests/oracle/be PKU01), :=: (PKU02), a WRITE and a READ WRITE
         * parameter (PKU04) and the variable of a FOR (PKU05) are built for the ND-500
         * layout since round fifteen: lower.c sets bits_ok for them (docs/measurements/
         * packed-2026-10-13.md section 11). ADDR of such a component (PKU03) is taken by
         * PLANC-500 G without a message and gives the address of a byte that is not the
         * component's: copied on the ND-500 layout (packed_addr_offset); field_place does
         * not come here for it. In MONITOR_CALL it is allowed since round D9
         * (lower_monitor_call). */
        refuse(lw, at,
               "this use of a component of some bits in a RECORD PACKED - only a "
               "read and a plain store are built (BUGS.md A2)");
        return 1;
    }
    if (fld->same_as && !fld->placed)
    {
        /* layout_record, rule 6: an equivalence the layout gave no place. Since
         * 2026-10-13 that is no longer "16 bits = an 8-bit component" on the ND-500 -
         * that one is placed at the bytes the manual means, where PLANC-500 G reads one
         * byte in front (probe tests/oracle/dcl/PKR05, BUGS.md A18) - but one of some
         * bits, or over a component that does not start on a byte: not measured. */
        refuse(lw, at,
               "a component of a RECORD PACKED that shares its place with "
               "another one, of some bits or not on a byte (BUGS.md A18)");
        return 1;
    }
    return 0;
}

/*
 * ADDR OF A COMPONENT OF SOME BITS (ND-500 layout): THE BYTE IT NAMES
 *
 * Rule: PLANC-500 G gives, without a message, the address of the first whole byte at or
 *   behind the component's top bit: the pack word's offset plus (s + 7) / 8, with s the
 *   number of bits above the component in its pack word (32 - bit_first - bit_width). The
 *   address is taken as that of a component of the component's own type (BY, H or W
 *   LADDR, by the size of the type), so IND of it reads that byte, halfword or word -
 *   which is not where the component lies (docs/real-compiler-faults.md).
 * Evidence: tests/oracle/be PKU03 (bits 1-3: BY2 LADDR R.1B), PKU26 (bits 1-3, 4-8, 9-18,
 *   19-21, 40-42 and a BOOLEAN at bit 0: R.1B, R.1B, H LADDR R.2B, R.3B, R.5B, W LADDR
 *   R.0B:S; a record of the frame B.27B for bits 19-21 at B.24B; through a pointer H LADDR
 *   W2.2B), PKU27 (bits 8-10, 11-15, 16-18, a 17-bit one at byte 3, bits 17-18 of that
 *   word: R.1B, R.2B, R.2B, W LADDR R.3B, R.6B).
 *   The same byte G passes for such a component as a MONITOR_CALL parameter (be/PKM10,
 *   PKM11; the ND-500 back end works it out there from the IRX_BITFIELD, regs.inc "A
 *   COMPONENT OF SOME BITS AS A MONITOR_CALL PARAMETER"; docs/real-compiler-faults.md
 *   1.15 and 2.23).
 * Limit: the ND-500 layout; the ND-100 still refuses it (PLANC-100 F not measured).
 */
static uint32_t packed_addr_offset(const fe_sym *fld)
{
    uint32_t above = 32u - (uint32_t)fld->bit_first - (uint32_t)fld->bit_width;
    return (above + 7u) / 8u;
}

/*
 * A COMPONENT OF SOME BITS: THE PLACE
 *
 * Rule: the place is IRX_BITFIELD over the PACK WORD of the component - the four bytes at
 *   fe_sym.offset in the record, reached exactly as a 4-byte component at that offset
 *   would be - with the number of the component's lowest bit counted from the bottom of
 *   that word (fe_sym.bit_first) and its width (fe_sym.bit_width). It is read with its
 *   sign when the type of the component can be negative: a range with a negative
 *   bound, INTEGER1, INTEGER2.
 * Why: PLANC-500 G names a component that way in its bit instructions: "W1 PUTBF
 *   R.0B:S,34B,3B" is the word at offset 0, lowest bit 28, 3 bits (ir.h, IRX_BITFIELD).
 * Evidence: tests/oracle/be PKR06 (every shape), tests/oracle/dcl PKR01 to PKR04 (the bit
 *   numbers of every width); a range with a negative bound: PKR06 listing 631B, W SHA
 *   W3,34B ; W SHA W3,-34B behind the read of (-8:7); tests/oracle/dcl PKR03 63B, an
 *   INTEGER1 behind a BOOLEAN: W4 GETBF R.0B:S,27B,10B ; W SHA W4,30B ; W SHA W4,-30B;
 *   PKR02 62B, RANGE (-1:0) in one bit: W4 GETBI R.0B:S,36B ; W SHA W4,37B ; W SHA
 *   W4,-37B.
 * Limit: `word` is the place field_place made for the component, with the component's
 *   offset; here it becomes the four bytes of the pack word. The ND-500 layout only
 *   (packed_component_refused keeps the ND-100 out). The pack word may reach past the end
 *   of the record (a record of 3 bytes has a pack word of 4): the real compiler's
 *   instructions name the same four bytes, and the bit instructions change only the
 *   bits of the component.
 */
static ir_expr *packed_bit_field(lowerer *lw, const fe_sym *fld, ir_expr *word, int type_size)
{
    ir_expr *e = new_expr(lw, IRX_BITFIELD, type_size);
    /* ND-100: the pack word is ONE word of 16 bits (two bytes), filled from its top bit
     * down, and bit_first counts from the bottom of that word (layout_record; measured:
     * tests/oracle100 PKL1 for the places, PKM1 for the instructions - "5 =: va.a2" with
     * a2 the bits 14 to 12 is SAD SHR 3 ; LDA ,X 0 ; SHA ROT 1 ; SAD 3 ; SHA ROT 14 ; STA
     * ,X 0). The sign rule below holds there too: (-8:7), (-4:3), (-128:127) and INTEGER1
     * are read with SHA SHR, a range from 0, BYTE and an enumeration with SHA ZIN SHR
     * (PKM2 555-557, 534-537; PKN5 707-710, 571-572). */
    word->size = fe_layout(lw->res->opt.data_layout)->machine == 100 ? 2 : 4;
    e->a = word;
    e->value = fld->bit_first;
    e->lo = fld->bit_width;
    /* with a sign: INTEGER1, INTEGER2 and a range whose lowest value is negative. A
     * range from 0 up is read with zeros above whatever its size - (0:65536), 17 bits
     * and a type of four bytes, is W4 GETBF R.0B:S,16B,21B and no shift
     * (tests/oracle/dcl PKR01 4133B) */
    e->hi = fld->type && fld->type->kind == TY_INTEGER &&
            (fld->type->has_range ? fld->type->lo < 0 : 1);
    /* a range with a negative bound in the fewer bits PLANC-500 G gives it (BUGS.md A19,
     * fe_packed_range_short): the ND-500 back end writes G's code for it, the host back end
     * refuses it by name (ir.h, short_range) */
    e->short_range = (uint8_t)(fe_packed_range_short(fld) != 0);
    if (e->short_range)
    {
        /* PLANC-500 G works such a component in a register of the bytes its BITS take, not
         * of the bytes of its type: a constant stored into (-128:128) (8 bits, a type of 2
         * bytes) is BY3 := 200B, -129 into (-129:127) BY3 := 177B, -32769 into (-32769:0)
         * (16 bits, 4 bytes) H3 := 77777B; (-1000:1000), 10 bits, H3 := 176030B (tests/oracle/dcl
         * PKW01 listing lines 312, 320, 376, 400; PKR02 line 115). The value it holds,
         * -2**(w-1) .. 2**(w-1) - 1, fits those bytes. */
        e->size = fld->bit_width <= 8 ? 1 : fld->bit_width <= 16 ? 2 : 4;
    }
    return e;
}

/* How many whole bytes lie in front of bit `i` of a row of bits, rounded toward minus
 * infinity: -1 for the bits -8 to -1 (as floor_div in layout.inc). */
static int32_t packed_byte_of(int32_t i)
{
    return i >= 0 ? i / 8 : -((-i + 7) / 8);
}

/*
 * AN ELEMENT OF A BOOLEAN ARRAY PACKED: THE PLACE
 *
 * Rule: the place is IRX_BITELEM: the byte the element with index 0 would lie in - the
 *   start of the array less (lowest index / 8, rounded down) - and the index as it
 *   stands. For an array that is a parameter the address comes from its descriptor.
 * Why: PLANC-500 G reaches element i as bit i from that byte with the data type BI:
 *   BI SET1 pa(W1).
 * Evidence: tests/oracle/be PKA01 - pa(0:15) at 750B: BI SET1 ..750B(W1); pb(1:16) at
 *   752B: ..752B(W2); pd(-8:7) at 755B: ..756B(W2), one byte AFTER its start; la(0:19)
 *   declared in a routine: BI STZ B.24B(W1); a parameter: BI TEST IND(B.24B)(W1).
 * Limit: one dimension; a data-element of the module, one declared in a routine, or a
 *   parameter. Inside a record: lower.c, packed_field_bit_elem (probe PKU10).
 */
static ir_expr *packed_field_bit_elem(lowerer *lw, const fe_node *n); /* lower.c */
static ir_expr *binary(lowerer *lw, const fe_node *at, ir_expr_kind kind, ir_expr *a,
                       ir_expr *b); /* lower.c */

static ir_expr *packed_bit_elem(lowerer *lw, const fe_node *n)
{
    const fe_node *arr = n->kids[0];
    const fe_sym *y = arr->kind == N_NAME ? arr->sym : NULL;
    int bits = packed_take_bits(lw);
    ir_expr *e;
    ir_expr *base;
    ir_expr *index;
    int32_t lo;
    fsym *f;

    int nd100 = fe_layout(lw->res->opt.data_layout)->machine == 100;

    if (!bits)
    {
        refuse(lw, n,
               "this use of an element of a BOOLEAN ARRAY PACKED (BITS) - only a "
               "read and a plain store are built (BUGS.md A2)");
        return NULL;
    }
    if (arr->kind == N_FIELD && n->nkids == 2 && n->kids[1] && n->kids[1]->kind != N_RANGE)
    {
        /* a row of bits that is a component of a record (probe PKU10) */
        return packed_field_bit_elem(lw, n);
    }
    if (y && y->kind == SY_VAR && packed_is_bit_row2(y->type) && n->nkids == 3 &&
        y->nbounds == 2 && y->bound_lo[0] == 0 && y->bound_lo[1] == 0 && n->kids[1] &&
        n->kids[2] && n->kids[1]->kind != N_RANGE && n->kids[2]->kind != N_RANGE &&
        !find_fsym(lw, y) && var_of(lw, y) && var_of(lw, y)->elem_size == 0)
    {
        /*
         * AN ELEMENT OF A ROW OF BITS OF TWO DIMENSIONS (ND-500 layout)
         *
         * Rule: the place of one dimension (as below) with the index
         *   first * (length of a row) + second; both constant: the number.
         * Why: PLANC-500 G writes that: tests/oracle/be PKU25 (PKU11 without its BYTES)
         *   "TRUE =: pm(0,3)": W2 := 3B; BI SET1 pm(W2); "pm(1,0)": W3 := 12B;
         *   "pm(n,k)": W4 := n; W4 * 12B; W4 + k; BI SET1 pm(W4).
         * ND-100: the same index, worked out in one word as any index there, and the
         *   place of a row of one dimension of the module (below): PLANC-100 F, tests/
         *   oracle100 PKQ2 (PKU25 for the ND-100), "pm(0,3)": SAA 3; "pm(1,0)": SAA 12;
         *   "pm(n,k)": LDA I n ; MPY * (a word with 12B) ; ADD I k; "pm(n,3)": LDA I n ;
         *   MPY * ; AAA 3 - then SAD ZIN SHR 4 ; LDX * ; RADD SA DX as for pa(i).
         * Limit: a data-element of the module, both lowest indexes 0.
         */
        int isz = nd100 ? 2 : 4;
        ir_expr *i1 = fit(lw, lower_expr(lw, n->kids[1]), isz);
        ir_expr *i2 = fit(lw, lower_expr(lw, n->kids[2]), isz);
        int32_t len = y->bound_hi[1] + 1;
        if (!i1 || !i2)
        {
            return NULL;
        }
        if (i1->kind == IRX_CONST && i2->kind == IRX_CONST)
        {
            index = new_const(lw, i1->value * len + i2->value);
        }
        else
        {
            index = binary(lw, n, IRX_ADD, binary(lw, n, IRX_MUL, i1, new_const(lw, len)), i2);
            if (!index)
            {
                return NULL;
            }
            index = fit(lw, index, 4); /* ND-100: the one-word index widened, as pa(i) */
        }
        base = new_expr(lw, IRX_VAR, 1);
        set_var(lw, base, y);
        e = new_expr(lw, IRX_BITELEM, nd100 ? bool_size(lw) : 4);
        e->a = base;
        e->b = index;
        e->is_bool = 1;
        return e;
    }
    if (!y || y->kind != SY_VAR || n->nkids != 2 || !n->kids[1] || n->kids[1]->kind == N_RANGE)
    {
        refuse(lw, n,
               "an element of a BOOLEAN ARRAY PACKED (BITS) that lies inside a "
               "record or has two dimensions: not built (BUGS.md A2)");
        return NULL;
    }
    f = find_fsym(lw, y);
    if (f && (f->kind == F_DESC || f->kind == F_PTR))
    {
        /* F_PTR: a row declared in a routine on the ND-100, whose frame word holds the
         * address of the word of index 0, as the first word of a descriptor does
         * (packed_local_bits; tests/oracle100 PKR6: LDX ,B -170) */
        base = new_expr(lw, IRX_DESC, 4);
        base->value = (int32_t)f->offset;
    }
    else
    {
        if (f && f->dims.ndims == 1)
        {
            base = new_local(lw, f->offset, 1);
            lo = f->dims.lo[0];
        }
        else if (!f && var_of(lw, y) && var_of(lw, y)->elem_size == 0)
        {
            base = new_expr(lw, IRX_VAR, 1);
            set_var(lw, base, y);
            lo = base->var->lower;
        }
        else
        {
            refuse(lw, n,
                   "an element of this BOOLEAN ARRAY PACKED (BITS): its bounds are "
                   "not known here (BUGS.md A2)");
            return NULL;
        }
        /*
         * ND-100: THE BASE IS THE WORD THE ELEMENT WITH INDEX 0 WOULD LIE IN
         *
         * Rule: the start of the array less two bytes for every 16 below its lowest
         *   index (rounded down) - an even number of bytes, a word address.
         * Why: PLANC-100 F reaches element i as bit (i MOD 16), counted from the top, of
         *   the word (i / 16) from an address word, and that word holds the address for
         *   index 0: "SAD ZIN SHR 4 ; LDX * ; RADD SA DX" (ir.h, IRX_BITELEM).
         * Evidence: tests/oracle100 PKM9 - pd(8:15), pe(5:20) and pg(17:40) printed byte
         *   by byte after stores: pg with 17, 32 and 40 set is 64 0 128 128, so 17 lies
         *   in the first word of pg and the address word is one word in front of it;
         *   PKM8 - pb(1:16) as a parameter: LDT * with LR 461, the start of pb
         *   (listing 667).
         * Limit: a data-element of the module. One declared in a routine is reached
         *   through its frame word (F_PTR above; packed_local_bits, tests/oracle100 PKR6).
         */
        if (nd100)
        {
            base->value -= 2 * (lo >= 0 ? lo / 16 : -((-lo + 15) / 16));
        }
        else
        {
            base->value -= packed_byte_of(lo);
        }
    }
    index = fit(lw, lower_expr(lw, n->kids[1]), 4);
    if (!index)
    {
        return NULL;
    }
    e = new_expr(lw, IRX_BITELEM, nd100 ? bool_size(lw) : 4);
    e->a = base;
    e->b = index;
    e->is_bool = 1;
    return e;
}

/*
 * THE START VALUE OF A BOOLEAN ARRAY PACKED
 *
 * Rule: one value per element, TRUE is a 1 bit, each at the place of its element: the
 *   element with the lowest index at bit (lowest index MOD 8) of the first byte, counted
 *   from the top of the byte.
 * Why / evidence: PLANC-500 G, tests/oracle/be PKA01 - "pi(0:7) := (TRUE, FALSE, TRUE,
 *   TRUE, FALSE, FALSE, FALSE, TRUE)" is the byte 177 (10110001), and the elements read
 *   back as written.
 * Limit: a list with exactly one TRUE or FALSE per element; anything else returns 0 and
 *   is refused by name (fewer values than elements was not measured). A lowest index
 *   that is no multiple of 8 follows from where the elements lie (packed_bit_elem);
 *   tests/oracle/be PKA02 reads such a start value back.
 */
/*
 * ND-100 (`unit` 2, the bytes the array is made of whole): the element with the lowest
 *   index lies at bit (lowest index MOD 16) of the first WORD, counted from the top of
 *   the word - the array starts at the word that holds its lowest index.
 * Evidence: PLANC-100 F, tests/oracle100 PKN1 - "ps(0:7) := (TRUE, FALSE, TRUE, TRUE,
 *   FALSE, FALSE, FALSE, TRUE)" is the word 130400B (the bytes 177, 0); "pj(3:12) :=
 *   (TRUE, TRUE, FALSE, FALSE, TRUE, FALSE, TRUE, FALSE, FALSE, TRUE)" is 014510B (25,
 *   72); "pk(14:18) := (TRUE, FALSE, TRUE, TRUE, TRUE)" is 000002B 160000B - and pj
 *   reads back as written (PKN1.out).
 */
static int packed_bits_init(const fe_node *init, uint8_t *image, uint32_t size, uint32_t count,
                            int32_t lo, uint32_t unit)
{
    uint32_t c;
    uint32_t bit;

    if (!init || init->kind != N_LIST || init->nkids != count)
    {
        return 0;
    }
    for (c = 0; c < init->nkids; c++)
    {
        const fe_node *k = init->kids[c];
        if (!k || k->kind != N_BOOL)
        {
            return 0;
        }
        if (unit == 2u)
        {
            bit = (uint32_t)(lo - (16 * (lo >= 0 ? lo / 16 : -((-lo + 15) / 16)))) + c;
        }
        else
        {
            bit = (uint32_t)(lo - (8 * packed_byte_of(lo))) + c;
        }
        if (bit / 8u >= size)
        {
            return 0;
        }
        if (k->ivalue)
        {
            image[bit / 8u] |= (uint8_t)(0x80u >> (bit % 8u));
        }
    }
    return 1;
}

/*
 * THE START VALUE OF A COMPONENT OF SOME BITS
 *
 * Rule: the low `bit_width` bits of the value are the bits bit_first .. bit_first +
 *   bit_width - 1 of the component's pack word, and the pack word's first byte holds its
 *   top eight bits: bit n of the word is bit (n MOD 8) of the byte (31 - n) / 8 from the
 *   start of the word.
 * Why: that is where the component lies (layout_record) - the same bits Wn PUTBF writes.
 * Evidence: PLANC-500 G, tests/oracle/be PKU09 - "pr : v := (TRUE, 5, -3, TRUE)" with
 *   BOOLEAN, RANGE (0:7), RANGE (-8:7), BOOLEAN reads back 1, 5, -3, 1, and the data
 *   area of our object for it is the real one byte for byte (tests/bytes/MATCH).
 * Limit: the ND-500 layout (a pack word of 4 bytes); on the ND-100 a start value of a
 *   record with such a component was not measured: 0, refused. A bit that would lie
 *   past the end of the record: 0 (cannot happen with a layout layout_record made).
 *   `size` is the size of the whole data-element.
 */
static int packed_field_init(lowerer *lw, uint8_t *image, uint32_t size, const fe_sym *f,
                             int32_t val)
{
    uint32_t b;
    /* ND-100: the same rule over a pack word of 16 bits - bit n of the word is bit (n MOD
     * 8) of the byte (15 - n) / 8 from the start of the word. Measured on PLANC-100 F,
     * tests/oracle100 PKN2: BOOLEAN, (0:7), (-8:7), BOOLEAN, (0:15), (0:7) with the start
     * value (TRUE, 5, -3, FALSE, 9, 6) is the one word 156516B, and the components read
     * back 5, -3, 9, 6 (PKN2.out). */
    const uint32_t top = fe_layout(lw->res->opt.data_layout)->machine == 100 ? 15u : 31u;

    if (f->bit_width > 31 || f->bit_first + f->bit_width > top + 1u)
    {
        return 0;
    }
    for (b = 0; b < f->bit_width; b++)
    {
        uint32_t n = f->bit_first + b;
        uint32_t at = f->offset + ((top - n) / 8u);
        if (!(((uint32_t)val >> b) & 1u))
        {
            continue;
        }
        if (at >= size)
        {
            return 0;
        }
        image[at] |= (uint8_t)(1u << (n % 8u));
    }
    return 1;
}

/*
 * A BOOLEAN ARRAY PACKED DECLARED INSIDE A ROUTINE
 *
 * Rule: it takes the bytes from the one that holds its lowest index to the one with its
 *   highest, at the next free byte of the frame.
 * Why / evidence: PLANC-500 G, tests/oracle/be PKA01 - "BOOLEAN ARRAY PACKED : la(0:19)"
 *   then "INTEGER : m" in a routine without parameters: la is the 3 bytes at B.24B
 *   (BI STZ B.24B(W1)) and m lies at B.30B.
 * Limit: one dimension, bounds known at compile time, no start value (not measured
 *   inside a routine). The ND-500 layout only.
 */
static void lower_local_array_100(lowerer *lw, const fe_node *d, uint32_t es,
                                  const bounds *dims); /* lower.c */

static void packed_local_bits(lowerer *lw, const fe_node *d)
{
    const fe_sym *y = d->sym;
    bounds dims;
    uint32_t k;
    fsym *f;

    if (y->kind != SY_VAR || !decl_bounds(d, &dims) || dims.ndims != 1 ||
        dims.hi[0] < dims.lo[0])
    {
        refuse(lw, d,
               "this BOOLEAN ARRAY PACKED (BITS) declared inside a routine: not one "
               "dimension with known bounds (BUGS.md A2)");
        return;
    }
    if (fe_layout(lw->res->opt.data_layout)->machine == 100)
    {
        /*
         * ND-100: AS ANY ARRAY DECLARED IN A ROUTINE
         *
         * Rule: one word among the locals, filled on entry with the address of the word
         *   index 0 lies in (COPY SB DA ; AAA d ; STA ,B word), the words of the row behind
         *   the waiting values - lower_local_array_100 with the row as words; an element
         *   is reached through that word as through the first word of a parameter's
         *   descriptor (packed_bit_elem: IRX_DESC).
         * Why: "BOOLEAN ARRAY PACKED : lp(0:19)" in a routine: COPY SB DA ; AAA 0 ; STA ,B
         *   -170, then "FALSE =: lp(k)" LDA ,B -172 ; SAD ZIN SHR 4 ; LDX ,B -170 ; ...
         *   (tests/oracle100 PKR6, code 462-477; PKP1 the same).
         * Limit: lowest index 0 (the only one measured), no start value. */
        bounds words;
        if (dims.lo[0] != 0 || (d->nkids > 1 && d->kids[1]))
        {
            refuse(lw, d,
                   "a BOOLEAN ARRAY PACKED (BITS) declared inside a routine on the ND-100 "
                   "with a lowest index other than 0 or a start value: not measured "
                   "(BUGS.md A21)");
            return;
        }
        for (k = 2; k < d->nkids; k++)
        {
            if (d->kids[k])
            {
                refuse(lw, d->kids[k], "a start value or an equivalence inside a routine");
                return;
            }
        }
        memset(&words, 0, sizeof words);
        words.ndims = 1;
        words.lo[0] = 0;
        words.hi[0] = dims.hi[0] / 16; /* the words that hold bits 0 .. hi */
        lower_local_array_100(lw, d, 2, &words);
        f = find_fsym(lw, y);
        if (f != NULL)
        {
            f->dims = dims; /* the row's own bounds, for MININDEX / MAXINDEX and a debugger */
        }
        return;
    }
    for (k = 1; k < d->nkids; k++)
    {
        if (d->kids[k])
        {
            refuse(lw, d->kids[k], "a start value or an equivalence inside a routine");
            return;
        }
    }
    f = add_fsym(
        lw, y, F_SLOT,
        frame_alloc(lw, (uint32_t)(packed_byte_of(dims.hi[0]) - packed_byte_of(dims.lo[0]) + 1),
                    1u));
    f->dims = dims;
}

/*
 * A WHOLE BOOLEAN ARRAY PACKED AS AN ARGUMENT
 *
 * Rule: its descriptor is three words like any array's - the address element 0 would
 *   have, the lowest index, the highest index - and the address is that of the BYTE bit 0
 *   would lie in: the start of the array less (lowest index / 8, rounded down).
 * Why: the routine that gets it reaches element i as bit i from that address (BI TEST
 *   IND(B.24B)(W1)), so the address must be the one for bit 0.
 * Evidence: tests/oracle/be/PKA01 on PLANC-500 G. "parm(pb)" with pb(1:16): W2 := the
 *   address of pb; W2 =: R.24B:S; W SET1 R.30B:S; W MOVE 20B,R.34B:S, and the routine
 *   prints MININDEX 1, MAXINDEX 16 and the elements 1, 7 and 16 that were set. For
 *   pd(-8:7) the address in every BI instruction is one byte AFTER the start of pd
 *   (1355B: BI SET1 ...756B(W2), pd lies at 755B). The chat programs hand such an array
 *   to MON3 (tests/corpus/ndinsight/CHAT.PLNC line 5859).
 * Limit: an array of the module with one dimension, on the ND-500. On the ND-100 the
 *   descriptor of a row of bits was not measured: refused (BUGS.md A2). `e` is the
 *   IRX_ADDR_ARR the caller made, with the bounds in it and e->a the start of the array.
 */
static ir_expr *packed_bit_array_argument(lowerer *lw, const fe_node *at, ir_expr *e)
{
    int32_t lo = e->lo;
    if (e->a->kind != IRX_VAR)
    {
        refuse(lw, at,
               "a BOOLEAN ARRAY PACKED as a parameter that is not a data-element "
               "of the module (BUGS.md A2)");
        return NULL;
    }
    /*
     * ND-100: THE SAME THREE WORDS, THE ADDRESS IS THAT OF THE WORD BIT 0 WOULD LIE IN
     *
     * Rule: the start of the array less one word for every 16 below its lowest index.
     * Why: the routine that gets it reaches element i through "LDX ,B d ; RADD SA DX"
     *   with A = i / 16, so the first word of the descriptor must be the address for
     *   index 0.
     * Evidence: PLANC-100 F, tests/oracle100 PKM8 - "tst(pb, 7)" with pb(1:16) at 461: SAA
     *   20 ; COPY SA DD ; SAA 1 ; LDT * (LR 461) ; LDX ,B -176 ; STF ,X 6 (listing
     *   664-671); "tst(pa, 20)" with pa(0:31): SAA 37 ; SWAP CLD SA DD ; LDT * ; LDX ,B
     *   -176 ; STF ,X 6 (636-642); the routine prints MININDEX 1 and MAXINDEX 16, and
     *   the element it tests is the one that was set (PKM8.out).
     * Limit: an array of the module with one dimension. e->a keeps the size the caller
     *   gave it: the ND-100 back end takes the bytes to index 0 from e->a->value and
     *   nothing from its size (emit100_data.inc, desc_arg).
     */
    if (fe_layout(lw->res->opt.data_layout)->machine == 100)
    {
        e->a->value -= 2 * (lo >= 0 ? lo / 16 : -((-lo + 15) / 16));
        return e;
    }
    e->a->size = 1;
    e->a->value -= lo >= 0 ? lo / 8 : -((-lo + 7) / 8);
    return e;
}
