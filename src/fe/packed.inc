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
 *
 * WHAT IS MEASURED AND NOT BUILT - refused here by name, BUGS.md A2
 *   - A component of some bits. PLANC-500 G writes the bit instructions of the ND-500:
 *         value into register n;  Wn PUTBF word,first-bit,width     (width 1: Wn PUTBI
 *         word,bit)             Wn GETBF word,first-bit,width       (width 1: Wn GETBI)
 *     a range with a negative bound is then widened by sign with W SHA Wn,32-width and
 *     W SHA Wn,-(32-width); a BOOLEAN component as the condition of an IF is BYn := the
 *     byte it lies in, BYn AND mask, IF = GO. "word" is the pack word (fe_sym.offset),
 *     "first-bit" fe_sym.bit_first. docs/be-nd500/code-patterns.md section 15 has every
 *     shape with its probe line (tests/oracle/be/PKR06, tests/oracle/dcl/PKR01-PKR04).
 *     The intermediate form has no place that is some bits of a word yet, and no back end
 *     the instructions.
 *   - An element of a BOOLEAN ARRAY PACKED. PLANC-500 G: BI SET1 / BI STZ array(Wn) for a
 *     constant, W BICONV value,array(Wn) for a value, BI TEST array(Wn) in a condition,
 *     BI WCONV array(Wn),place and BIn := array(Wn) for the value (tests/oracle/be/PKA01;
 *     code-patterns.md section 15). IRX_BIT (ir.h) names such a bit already - it was made
 *     for sets - but the back ends only write the set forms of it, and a store of a
 *     value that is not a constant has no form at all.
 *   - A BOOLEAN ARRAY PACKED declared inside a routine (PKA01: BI STZ B.24B(W1)).
 *   - Everything on the ND-100: what PLANC-100 F writes to reach a bit was not measured
 *     (only where the bits lie, tests/oracle100/PKL1).
 *
 * What a later change must not do: lower a component with bit_width set, or an element
 * of a bit array, as plain storage of the size of its type. That is what happened until
 * 2026-10-12 (four bytes for each BOOLEAN) and it compiled programs that were wrong.
 */

static int packed_is_bit_array(const fe_type *t)
{
    return t && t->kind == TY_ARRAY && t->packed && t->base && t->base->kind == TY_BOOLEAN;
}

/* An index on, or a declaration inside a routine of, a BOOLEAN ARRAY PACKED: refused by
 * name. Returns 1 when it refused. `t` is the type of the array. */
static int packed_bits_refused(lowerer *lw, const fe_node *at, const fe_type *t)
{
    if (t && t->kind == TY_POINTER)
        t = t->base;
    if (!packed_is_bit_array(t))
        return 0;
    refuse(lw, at, "an element of a BOOLEAN ARRAY PACKED (BITS), or such an array inside "
                   "a routine: measured, not built (BUGS.md A2)");
    return 1;
}

/* "record . name" where the component is some bits of a pack word, or an equivalence
 * the real compiler itself places wrongly: refused by name. Returns 1 when it refused. */
static int packed_component_refused(lowerer *lw, const fe_node *at, const fe_sym *fld)
{
    if (!fld)
        return 0;
    if (fld->bit_width) {
        refuse(lw, at, "a component of some bits in a RECORD PACKED: measured, not built "
                       "(BUGS.md A2)");
        return 1;
    }
    if (fld->same_as && !fld->placed) {
        /* layout_record, rule 6: PLANC-500 G reads "16 bits = an 8-bit component" one
         * byte in front of it (probe tests/oracle/dcl/PKR05) */
        refuse(lw, at, "a component of a RECORD PACKED that shares its place with a "
                       "narrower one (BUGS.md A18)");
        return 1;
    }
    return 0;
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
    if (fe_layout(lw->res->opt.data_layout)->machine == 100 || e->a->kind != IRX_VAR) {
        refuse(lw, at, "a BOOLEAN ARRAY PACKED as a parameter on the ND-100, or one that "
                       "is not a data-element of the module (BUGS.md A2)");
        return NULL;
    }
    e->a->size = 1;
    e->a->value -= lo >= 0 ? lo / 8 : -((-lo + 7) / 8);
    return e;
}
