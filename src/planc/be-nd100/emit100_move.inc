/*
 * emit100_move.inc - a text or BYTES moved into BYTES on the ND-100: the library routine
 * 5MOVE. Part of emit100.c (included there; it uses desc_arg of emit100_data.inc).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the probes
 * tests/oracle100 TM1 (texts and BYTES of the module), TM2 (BYTES parameters) and TM3
 * (an INTEGER array moved into another, BYTES that do not start at 0). The catalogue with
 * the listing lines is docs/be-nd100/move-patterns.md ("MV n" below is a section of it).
 *
 * WHAT PLANC-100 F DOES (MV 1): "source =: target" between two BYTES, or a text and a
 * BYTES, is a call of 5MOVE with two array parameters - the three words of the source
 * (address for index 0, lowest index, highest index) at words 6, 7, 10B of the new stack
 * element, the three words of the target at 11B, 12B, 13B - and a PAIR OF WORDS in A and
 * D, loaded with LDD from a pair in the list:
 *     'abcdef' =: b6       SAA 5 ; SWAP CLD SA DD ; LDT * (the text) ; LDX ,B -176 ;
 *                          STF ,X 6 ; SAA 5 ; SWAP CLD SA DD ; LDT * (b6) ; STF ,X 11 ;
 *                          LDD * (1, 1) ; JPL I (5MOVE ; JPL I (5ERET     (TM1 510-523)
 * The word after the call is the error exit, as after every call.
 *
 * WHAT THE PAIR MEANS, as far as it was measured (MV 2): A is the number of BYTES in one
 * element - 1 for BYTES and for a text, 2 for an INTEGER array ("ia =: ib" is LDD * (2,
 * 1), TM3 525 and 607-610). D was 1 in every case measured; what it stands for is not
 * known. This file only writes the pair (1, 1), for bytes.
 *
 * WHAT IS MOVED (MV 3, from what the programs printed): as many elements as the SHORTER
 * of the two has. 'AB' =: b6 leaves b6(2:5) as they were (TM1 prints ABcdef); 'abcdefgh'
 * =: b3 moves three characters. That is the library's work; nothing here depends on it.
 *
 * LIMIT: bytes only - the front end hands over nothing else (IRX_TEXT_MOVE, ir.h). A
 * whole INTEGER array stored into another is refused by the front end for every target;
 * the pair for it is measured (above) and not built: BUGS.md nd100 D13.
 */

/* st is IRX_TEXT_MOVE: st->a the source, st->b the target, each a text, a BYTES
 * data-element or a BYTES parameter. */
static void text_move(emitter *em, const ir_expr *st)
{
    if (em->why)
    {
        return;
    }
    if (st->handler || st->leave_slot)
    {
        refuse(em, "a text moved into BYTES under an ON ROUTINEERROR handler or inside a "
                   "routine in a routine");
        return;
    }
    if (st->a == NULL || st->b == NULL)
    {
        refuse(em, "a text move without a source or a target");
        return;
    }
    /* the two descriptors, the source first: desc_arg writes each as an array argument
     * is written (emit100_data.inc; TM2 466-474: a text into a BYTES WRITE parameter is
     * SAA 1 ; SWAP CLD SA DD ; LDT * ; LDX ,B -176 ; STF ,X 6 ; LDF ,B -172 ; STF ,X 11) */
    /* whole BYTES in an element of an array of records whose index is worked out as the
     * target: its product is worked out before the source is described, "uvwxy =:
     * ar(i).bs" is (LDA I i) ; MPY * ; STA ,B t ; SAA 4 ; SWAP CLD SA DD ; LDT * (the text) ;
     * LDX ,B -176 ; STF ,X 6 ; SAA 4 ; SWAP CLD SA DD ; LDT * ar ; LDX ,B t ; RADD SX DT ;
     * AAT 1 ; LDX ,B -176 ; STF ,X 11 (tests/oracle100 DRT2, real code 526-544) */
    {
        int t = velem_text_prep(em, st->b);
        if (em->why)
        {
            return;
        }
        em->text_t = t;
        desc_arg(em, st->a, X_PARAM);
        desc_arg(em, st->b, X_PARAM + 3);
        if (t != 0)
        {
            temp_put(em);
        }
        em->text_t = 0;
    }
    if (em->why)
    {
        return;
    }
    /* the pair (1, 1): bytes; (2, 1) for a whole INTEGER array into another (TM3, TM18,
     * TM19: the front end gives the move the size 2). A pair of constants is a word pair of
     * its own every time (TM1 702-703, 711-712, 716-717: three moves, three pairs). */
    ref(em, "ldd", content_of(em, st->size == 2 ? "2" : "1", "1"));
    ref(em, "jpl i", library(em, "5MOVE"));
    ref(em, "jpl i", library(em, "5ERET"));
    em->x_frees = 0;
}
