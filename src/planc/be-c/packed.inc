/*
 * packed.inc - part of emit_c.c (included there, in front of the conditions): THE C TEXT
 * THAT REACHES SINGLE BITS - a component of some bits of a RECORD PACKED (ir.h,
 * IRX_BITFIELD) and an element of a BOOLEAN ARRAY PACKED / BITS (IRX_BITELEM).
 *
 * WHERE THE BITS LIE is the front end's business (src/planc/fe/layout.inc: layout_record,
 * pack_width, bit_array_bytes). This file follows src/planc/be-nd500/packed.inc function by
 * function: where that file writes an instruction PLANC-500 G was measured to write,
 * this file writes ONE C statement that does to the byte array what the ND-500
 * Reference Manual says the instruction does. "ND5 n" is a line of that manual
 * (ND-05.009.4); "PKR06 536B" the instruction at address 536B of the real compiler's
 * listing of probe tests/oracle/be/PKR06 (docs/measurements/packed-2026-10-13.md).
 *
 * THE WIDTHS - host types are not the machine's, so they are said once here and again at
 * every place they matter:
 *   - A PACK WORD is 4 bytes of the byte array, the first byte its top eight bits. It is
 *     read with planc_ld4 and written with planc_st4, which build and cut the 32 bits
 *     byte by byte. No host integer lies over PLANC storage.
 *   - A register is uint32_t: an ND-500 integer register (W1 to W4) has exactly 32 bits,
 *     and uint32_t has exactly 32 bits on every host.
 *   - A bit number of a component (0 to 31), counted from the BOTTOM of the pack word,
 *     and a width (1 to 31) are constants written into the text. Every host shift below
 *     is by 0 to 31 on a uint32_t: defined in C. The two shifts that widen by the sign
 *     are NOT host shifts: they are planc_sha, the runtime's X SHA.
 *   - An index of a row of bits is a 32-bit register WITH SIGN, held in a uint32_t. The
 *     runtime's planc_bit takes the byte at (index / 8 rounded toward minus infinity)
 *     from the address, in 32 bits that wrap, and the bit (index & 7) from the top of
 *     that byte - index -8 is the top bit of the byte in front (PKA01 1355B: the operand
 *     is the byte AFTER the start of pd(-8:7), and -8 reaches the start). The rounding is
 *     written there without a signed host shift (src/planc/runtime/planc_rt.h, planc_bit_byte).
 *
 * WHAT THIS FILE DOES NOT COPY: which register an instruction uses. The host program has
 * no register memory; every part result is a C temporary t[n] (emit_c.c, "HOW A VALUE IS
 * HELD"). The ORDER in which storage is read and written is the ND-500 emitter's.
 */

static int packed_is(const ir_expr *e)
{
    return e && (e->kind == IRX_BITFIELD || e->kind == IRX_BITELEM);
}

/* The mask of the low `width` bits (width 1 to 31). */
static uint64_t packed_mask(int width)
{
    return (UINT64_C(1) << width) - UINT64_C(1);
}

/*
 * THE ADDRESS OF THE PACK WORD OF A COMPONENT, in a C temporary
 *
 * Rule: the pack word is the place IRX_BITFIELD.a - 4 bytes at the component's offset in
 *   the record, reached as any record component is (a data-element of the module, a word
 *   of the frame, or `offset` bytes behind an address). Its address is worked out once
 *   and kept in a temporary; the read and the store both use it.
 * Why: the ND-500 instruction names the word once as an operand (R.0B:S, B.24B:S, W2.0B)
 *   and R or the pointer is loaded in front of it (src/planc/be-nd500/packed.inc,
 *   packed_field_read: asm_place).
 * Evidence: PKR06 417B "n =: v.py": W1 := n; R := address of v; W1 PUTBF R.0B:S,34B,3B;
 *   1624B through a pointer: W3 PUTBF W2.0B,34B,3B.
 * Limit: the kinds place_addr knows (IRX_VAR, IRX_LOCAL, IRX_AT); anything else is
 *   refused there by name.
 */
static txt packed_word(cg *g, const ir_expr *p)
{
    prep pr;
    if (p->kind == IRX_BITFIELD && p->short_range)
    {
        /* a range with a negative bound in the fewer bits PLANC-500 G gives it (ir.h,
         * short_range; BUGS.md A19): the owner's decision of 2026-12-19 copies G's width on
         * the ND-500 only; every use reaches the pack word here, so this refuses them all */
        refuse(g, "a range with a negative bound in fewer bits than its values need (BUGS.md "
                  "A19; built for the ND-500 only)");
    }
    pr = place_prepare(g, p->a);
    txt r = new_temp(g);
    out(g, "    %s = %s;\n", r.s, place_addr(g, p->a, pr).s);
    return r;
}

/* The index of an element of a row of bits: a constant or a plain data-element is read
 * where the element is used, anything else is worked out first - a 4-byte value (ir.h,
 * IRX_BITELEM.b; PKA01 357B: W1 := 3B, a word load). */
static txt packed_index(cg *g, const ir_expr *p)
{
    return is_operand(p->b, 4) ? operand(g, p->b, 4) : gen(g, p->b);
}

/*
 * READING A PLACE PACKED BY BITS INTO A REGISTER
 *
 * A component of some bits:
 *   Rule: Wn GETBF word,bit,width - the 32 bits of the pack word are shifted down by
 *     `bit` and everything above `width` bits is zero. For a width of one bit the
 *     instruction is Wn GETBI word,bit; the C statement is the same with width 1. A
 *     component whose type can be negative is then widened by its sign with the same two
 *     shifts the real program has: W SHA Wn,32-width and W SHA Wn,-(32-width).
 *   Why: GETBF "the upper bits of the register are zero filled" (ND5 5410); SHA shifts
 *     with the sign, a negative count to the right (ND5 5161-5175; runtime planc_sha).
 *   Evidence: PKR06 536B "v.py =: n": W2 GETBF R.0B:S,34B,3B; 735B: W2 GETBI R.0B:S,37B;
 *     631B "v.ps =: n" with ps RANGE (-8:7), 4 bits: W3 GETBF R.0B:S,30B,4B; W SHA W3,34B;
 *     W SHA W3,-34B. tests/oracle/dcl/PKR03 63B, an INTEGER1 behind a BOOLEAN.
 *   Widths: the word is 32 bits (planc_ld4); `bit` is 0 to 31, `width` 1 to 31, so the
 *     host shift ">> bit" on a uint32_t is defined; the mask has `width` low bits. The
 *     register after the two SHA is a whole 32-bit word with the sign in every upper
 *     bit, whatever the size of the component's type - as on the ND-500, where the next
 *     instruction is BY WCONV BY3,W2 or BY MOVE W2,place and takes the low byte.
 *
 * An element of a row of bits:
 *   Rule: BIn := array(Wm) (or BI WCONV array(Wm),Wn on the way into a parameter): the
 *     register is 1 when the bit is set and 0 when it is not.
 *   Why: ND5 9329 - the result of a conversion from BI is zero or one.
 *   Evidence: tests/oracle/be PKA01 763B: W3 := 3B; BI2 := pa(W3); 637B: BI WCONV
 *     pa(W2),R.24B:S.
 *   Widths: the base is a 32-bit address, the index a 32-bit register (planc_bit, see
 *     the head of this file for a negative index).
 */
static txt packed_read(cg *g, const ir_expr *e)
{
    txt r;
    txt w;
    txt base;
    txt ix;
    int width;

    if (e->kind == IRX_BITELEM)
    {
        ix = packed_index(g, e);
        base = array_base(g, e->a);
        r = new_temp(g);
        out(g, "    %s = planc_bit(%s, %s);\n", r.s, base.s, ix.s);
        return r;
    }
    width = (int)e->lo;
    if (width < 1 || width > 31 || e->value < 0 || e->value + width > 32)
    {
        refuse(g, "a component of this many bits");
        return mk("0u");
    }
    w = packed_word(g, e);
    r = new_temp(g);
    out(g, "    %s = (planc_ld4(%s) >> %" PRId64 "u) & 0x%" PRIx64 "u;\n", r.s, w.s,
        (int64_t)e->value, packed_mask(width));
    if (e->hi)
    {
        /* W SHA Wn,32-width ; W SHA Wn,-(32-width): the count is a byte with sign */
        out(g, "    %s = planc_sha(4, %s, %du);\n", r.s, r.s, 32 - width);
        out(g, "    %s = planc_sha(4, %s, 0x%xu);\n", r.s, r.s,
            (unsigned)((256 - (32 - width)) & 0xFF));
    }
    return r;
}

/*
 * A PLACE PACKED BY BITS AS A CONDITION
 *
 * Rule:
 *   an element of a row of bits     BI TEST array(Wn); IF = GO when it is FALSE
 *   a BOOLEAN component of one bit  BYn := the BYTE the bit lies in; BYn AND mask;
 *                                   IF = GO when it is FALSE. The byte is the one at
 *                                   (31 - bit) / 8 from the start of the pack word and
 *                                   the mask has the bit (31 - bit) MOD 8 counted from
 *                                   the top of that byte.
 *   Returns 0 for anything else: the value is then read like any value (packed_read)
 *   and tested by the caller.
 * Why: PLANC-500 G writes that - not GETBI and a test (src/planc/be-nd500/packed.inc,
 *   packed_jump).
 * Evidence: PKA01 701B "IF pa(i) THEN": W2 := i; BI TEST pa(W2); IF = GO. PKR06 1033B
 *   "IF v.pz THEN" (bit 37B): BY2 := R.0B:S; BY2 AND 200B; IF = GO; 1065B "IF NOT v.pq
 *   THEN" (bit 15B): BY2 := R.2B; BY2 AND 40B; IF >< GO.
 * Widths: ONE byte of the array is read (planc_ld1), not the pack word; the mask is one
 *   of 0x80 to 0x01.
 */
static int packed_jump(cg *g, const ir_expr *e, int target, int when)
{
    txt w;
    txt r;
    txt base;
    txt ix;
    int from_top;

    if (e->kind == IRX_BITELEM)
    {
        ix = packed_index(g, e);
        base = array_base(g, e->a);
        out(g, "    if (%splanc_bit(%s, %s))", when ? "" : "!", base.s, ix.s);
        go(g, target);
        return 1;
    }
    if (e->kind != IRX_BITFIELD || !e->is_bool || e->lo != 1 || e->value < 0 || e->value > 31)
    {
        return 0;
    }
    from_top = 31 - (int)e->value;
    w = packed_word(g, e);
    r = new_temp(g);
    out(g, "    %s = planc_ld1(%s + %du);\n", r.s, w.s, from_top / 8);
    out(g, "    %s = %s & 0x%xu;\n", r.s, r.s, 0x80u >> (from_top % 8));
    out(g, "    if (%s %s 0u)", r.s, when ? "!=" : "==");
    go(g, target);
    return 1;
}

/*
 * A STORE INTO A PLACE PACKED BY BITS (IRX_STORE whose place is one)
 *
 * A component of some bits:
 *   Rule: the value is brought into a register as it is, without cutting it down first;
 *     then the address of the pack word is made; then Wn PUTBF word,bit,width - the low
 *     `width` bits of the register replace the bits bit .. bit + width - 1 of the pack
 *     word, and no other bit of the word changes. One bit: Wn PUTBI word,bit.
 *   Why: PUTBF stores the low `width` bits of the register (ND5 5437), PUTBI its lowest
 *     bit (ND5 5286). The front end hands "n =: v.py" over with n cut to the type of the
 *     component (IRX_NARROW); the real compiler loads the whole word (PKR06 417B:
 *     W1 := n) and so does this file - the same bits are stored.
 *   Evidence: PKR06 417B, 447B, 470B, 502B, 525B, 207B, 1624B, 1411B
 *     (src/planc/be-nd500/packed.inc, packed_store, has each line).
 *   Widths: the pack word is read as 32 bits, changed, and all 4 bytes are written back;
 *     the mask is `width` low bits shifted up by `bit`, both constants, 0 to 31. A
 *     record of 3 bytes has a pack word that reaches one byte past its end: that byte is
 *     read and written back as it was.
 *   The value of the store, when it is used (`used`; "m =: v.py =: n"): the register
 *     UNCUT, as PLANC-500 G hands it on (tests/oracle/be PKU08: W1 := m; W1 PUTBF;
 *     W1 =: n - the real program prints 13 where the component holds 5, and 300 where
 *     it holds 4; with a sign BY WCONV BY2,W3; W3 =: n). The manual's value is the cut
 *     one (RM 6148, 6163); ours copies the real compiler since card R2 (owner's rule of
 *     2026-10-13; docs/be-nd500/byte-differences.md 27). Until then this file cut the
 *     register (Wn AND mask, or the two W SHA).
 *
 * An element of a row of bits:
 *   Rule: the constant TRUE is BI SET1 array(Wn), FALSE BI STZ array(Wn); any other
 *     value W BICONV value,array(Wn) - the bit is set when the WORD is not 0.
 *   Why: ND5 9329 (a conversion to BI gives 1 for every value but 0).
 *   Evidence: PKA01 357B, 412B, 534B "i > 9 =: pa(i + 2)": the relation first, then
 *     W3 := i; W3 + 2B; W BICONV B.24B:S,pa(W3).
 *   Widths: a BOOLEAN value is a word of 4 bytes (planc_z4); a narrower one would be cut
 *     to its own size first, as the ND-500 emitter cleans the register.
 *   The ND-500 emitter also writes BI SET1 for a data-element its register memory knows
 *     holds 1 (PKA01 515B); here that is the general statement, which sets the same bit.
 *
 * Order, both kinds (src/planc/be-nd500/packed.inc, packed_store): the value first - a plain
 * data-element is read at the store, code is worked out now - then the pointer or the
 * index of the place, then the store.
 */
static txt packed_store(cg *g, const ir_expr *e, int used)
{
    const ir_expr *dst = e->b;
    const ir_expr *src = e->a;
    txt v;
    txt w;
    txt r;
    txt base;
    txt ix;
    int width;
    int lazy;

    if (dst->kind == IRX_BITFIELD && dst->shape == 1)
    {
        /* BIT(word, bit) as a store target (ir.h, IRX_WORDBIT): measured on PLANC-500 G
         * only */
        refuse(g, "BIT as a store target (built for the ND-500 only)");
        return mk("0u");
    }

    if (dst->kind == IRX_BITFIELD)
    {
        width = (int)dst->lo;
        if (width < 1 || width > 31 || dst->value < 0 || dst->value + width > 32)
        {
            refuse(g, "a component of this many bits");
            return mk("0u");
        }
        if (src->kind == IRX_NARROW)
        {
            src = src->a;
        }
        lazy = is_operand(src, src->size);
        v = lazy ? mk("0u") : gen(g, src);
        w = packed_word(g, dst);
        r = new_temp(g);
        out(g, "    %s = %s;\n", r.s, lazy ? operand(g, src, src->size).s : v.s);
        out(g,
            "    planc_st4(%s, (planc_ld4(%s) & ~0x%" PRIx64 "u) | ((%s & 0x%" PRIx64
            "u) << %" PRId64 "u));\n",
            w.s, w.s, packed_mask(width) << dst->value, r.s, packed_mask(width),
            (int64_t)dst->value);
        /* the value of the store is the register UNCUT (card R2, see the head comment) */
        (void)used;
        return r;
    }
    lazy = is_operand(src, src->size);
    v = lazy ? mk("0u") : gen(g, src);
    ix = packed_index(g, dst);
    base = array_base(g, dst->a);
    if (src->kind == IRX_CONST)
    {
        out(g, "    planc_bit_put(%s, %s, %d);\n", base.s, ix.s, src->value ? 1 : 0);
        return mk("0x%" PRIx64 "u", (uint64_t)(uint32_t)src->value);
    }
    r = new_temp(g);
    out(g, "    %s = planc_z%d(%s);\n", r.s, src->size, lazy ? operand(g, src, src->size).s : v.s);
    out(g, "    planc_bit_put(%s, %s, %s != 0u);\n", base.s, ix.s, r.s);
    return r;
}
