/*
 * emit100_arrays.inc - arrays and BYTES declared in a routine or in the main program, for
 * the ND-100. Part of emit100.c (included there; it uses that file's items, insn(), ref()
 * and the register memory).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the probes
 * tests/oracle100 DA5, LA1, LA2 and LV1 to LVT ("LV1 462" below is the line with address
 * 462 of the linker's LIST-BRF-CODE of LV1; the catalogue is docs/be-nd100/data-patterns.md
 * 2.6 and 2.15).
 *
 * WHAT PLANC-100 F DOES (the front end gives each array ONE word of the stack element,
 * lower.c lower_local_array_100):
 *     COPY SB DA              A := B                                        (LV1 462)
 *     AAA 0                   made "AAA - 161" when the routine is finished: A := the word
 *                             the elements start at (an AFR group)           (LV1 463)
 *     AAA -1                  to where the first array has its index 0, left out when that
 *     STA ,B -167             is 0 (DA5, LVQ); the word of the array         (LV1 464-465)
 *     AAA 5                   to the next array's index 0 (the elements of the first, and
 *     STA ,B -165             the difference of the two origins), left out when 0 (LVQ 464-
 *                             465: two arrays, one STA after the other)       (LV1 466-467)
 * a delta that does not fit AAA (more than 127 or less than -128) is "ADD * (a word of a
 * list)" (LVA 465: ADD * 23 with the word 150). The code stands after the store of an
 * in-value and before the first statement (LVR 462-464); in the main program after the
 * five words of 5INIT (LV2 534).
 * THE ELEMENTS lie behind the words for values that wait - behind every word the routine
 * ever takes - and the count word behind 5ENTR / 5INIT covers them (LV1: 22B words, the
 * elements end at word 27B).
 * THE ORDER of the arrays - which one's elements come first - is NOT the order of the
 * declarations: it is the order of a table of 64 places, the place of a name being
 *     ((first character * 8) XOR third character) AND 63
 * of the NAME IN UPPER CASE (the third character is 0 for a name of one or two
 * characters), the places in rising order and, within one place, the older declaration
 * first. No other character of the name matters, nor its length. Measured with 62 names
 * (LVC to LVP: one array per name, the order read from the STA lines) and all earlier probes
 * (DA5: lb before loc; LV8 and LV9: the same names in two orders; LVG, LVE, LVF: names that
 * share a first character). The cause in the real compiler - a hash table of 64 chains for
 * the names of a block that is walked from place 0 up - was not read from its code.
 * LIMIT: arrays of one or two dimensions of one-word elements and BYTES, as many as ARR_MAX;
 * the frame must stay within the reach of AAA (the word the elements start at is at most
 * word 255 of the stack element); a delta in a word of a list is a plain constant word.
 * The ELEMENTS may take more than 255 words (LBA, LBB, LBC: only the deltas and the count
 * word grow); above 32767 words refused, not measured.
 */

#define ARR_MAX 128

/* The place of a name in the table of the real compiler. */
static int arr_place(const char *name)
{
    int c0 = 0;
    int c2 = 0;
    if (name != NULL && name[0] != 0)
    {
        c0 = toupper((unsigned char)name[0]);
        if (name[1] != 0)
        {
            c2 = toupper((unsigned char)name[2]); /* name[2] may be the end: 0 */
        }
    }
    return ((c0 << 3) ^ c2) & 63;
}

/* Called for every routine and for the main program (set_routine): puts the arrays of the
 * routine in the order the real compiler gives them and works out where each one's elements
 * lie, counted in words from where the elements start. */
static void arrays_reset(emitter *em)
{
    const ir_local_array *a;
    int n = 0;
    int i;
    int j;
    int64_t at = 0;

    em->narr = 0;
    em->arr_words = 0;
    for (a = em->rt->arrays; a != NULL; a = a->next)
    {
        if (n >= ARR_MAX)
        {
            refuse(em, "more than 128 arrays declared inside one routine");
            return;
        }
        em->arr[n++] = a;
    }
    /* a stable insertion sort by the place: equal places keep the order of the declarations */
    for (i = 1; i < n; i++)
    {
        const ir_local_array *x = em->arr[i];
        int px = arr_place(x->name);
        for (j = i - 1; j >= 0 && arr_place(em->arr[j]->name) > px; j--)
        {
            em->arr[j + 1] = em->arr[j];
        }
        em->arr[j + 1] = x;
    }
    for (i = 0; i < n; i++)
    {
        em->arr_off[i] = (int)at;
        at += em->arr[i]->words;
        /* No limit at 255 words: PLANC-100 F writes the same entry code for more (probes
         * LBA, LBB, LBC of tests/oracle100: arrays of 255 and 256 words, a BYTES of 1024
         * words, the delta as "ADD *" of a word of the list, count words 1010B and 2461B).
         * Above 32767 words nothing was measured. */
        if (at > 32767)
        {
            refuse(em, "arrays declared inside a routine that take more than 32767 words");
            return;
        }
    }
    em->narr = n;
    em->arr_words = (int)at;
}

/* The word of the stack element, counted after the head, the elements of the arrays start
 * at: behind every word the routine takes (parameters, locals, handlers, waiting values). */
static int arr_base(const emitter *em)
{
    return em->max_frame > em->frame_words ? em->max_frame : em->frame_words;
}

/* The displacement of the first "AAA" of the entry code, B - 200B + the word the elements
 * start at; it is printed when the routine is finished. */
static int arr_start_disp(const emitter *em)
{
    return X_PARAM + arr_base(em) - 128;
}

/* The entry code of the arrays; the first statement of the routine comes behind it. */
static void array_entry(emitter *em)
{
    int i;
    int64_t prev = 0;

    if (em->why || em->narr == 0)
    {
        return;
    }
    insn(em, "copy sb da");
    insn(em, "aaa 0"); /* the number is made when the routine is finished */
    em->items[em->nitems - 1].aaa = 1;
    for (i = 0; i < em->narr; i++)
    {
        const ir_local_array *a = em->arr[i];
        int64_t idx0 = em->arr_off[i] + (int64_t)a->origin;
        int64_t delta = idx0 - prev;
        if (delta >= -128 && delta <= 127)
        {
            if (delta != 0)
            {
                insn(em, "aaa %d", (int)delta);
            }
        }
        else
        {
            ref(em, "add", constant_word(em, (int32_t)delta));
        }
        insn(em, "sta ,b %d", frame_at(em, (int64_t)a->offset));
        prev = idx0;
    }
    /* what A, T and X hold behind it is nothing the statements may use */
    em->a_var = em->t_var = NULL;
    em->x_frees = 0;
}
