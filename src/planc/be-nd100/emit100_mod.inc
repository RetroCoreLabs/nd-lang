/*
 * emit100_mod.inc - modules for the ND-100: EXPORT and IMPORT of data-elements and of
 * routines, and a module without a main program. Part of emit100.c (included there, in
 * front of the register memory, which asks mod_content_var).
 *
 * EVERY RULE BELOW WAS READ FROM OBJECTS THE REAL PLANC-100 F WROTE and from programs
 * the real BRF-LINKER made of two of them: the probes tests/oracle100 MA1 + MA2, MB1 +
 * MB2, MD1 + MD2 (a main module and a module without a main program each; run with
 * tools/oracle/run-probes100.sh MA1.PLNC+MA2.PLNC). The catalogue with the listing
 * lines is docs/be-nd100/module-patterns.md ("MP n" below is a section of it).
 *
 * WHAT PLANC-100 F DOES (MP 1 - 4):
 *   EXPORT   an ENTR group with the name in front of the data-element or at the first
 *            word of the routine; nothing else changes - inside its own module an
 *            exported name is reached like any other (LR, MD2 52 and 72)
 *   IMPORT   no room and no code; the word of the list that would hold the address is a
 *            REF group with the name. The instructions are the same ones (LDA I, LDX I,
 *            LDA ,X I, LDT + LBYT, LDX * + LDA ,X k, JPL I), and the register memory
 *            treats an imported data-element like one of the module (MD1 500-503, 520-526)
 *   a name   is cut to its first SEVEN characters (LONGERNAME is LONGERN, MB2 1)
 *   an array is known to other modules by the address its index 0 WOULD have: the ENTR
 *            stands between two SRL groups when that is not the first word of the array
 *            (MD2 1, 4, 12, 23)
 *   no main  the unit is its data and its routines; the eight zero words and the MAIN
 *            group stand only in a module with a main program (MA2)
 *
 * HOW A NAME IS WRITTEN IN THE TEXT: with one underscore in front, like the names of the
 * library (emit100.c, "NAMES IN THE TEXT"); aout2brf takes it off. So no PLANC name can
 * be taken for a register or an instruction by the assembler.
 *
 * REFUSED, each with its own message: a name with ALIAS (not measured on PLANC-100); a
 * name that is not letters and digits; two names of one module that are the same in
 * their first seven characters (the linker would take them for one, and the register
 * memory would not know they are one place); an exported array of more than one
 * dimension or of elements that are not one word or one byte when its index 0 is not
 * its first element (mod_entry_shift).
 */

#define MOD_NAME_MAX 7 /* MP 3: the characters of a name the object holds */

static int content_of(emitter *em, const char *w0, const char *w1); /* emit100.c */

/*
 * RULE: the name other modules and the loader see is the first seven characters of the
 * PLANC name, in capitals.
 * WHY: "EXPORT longername" is ENTR LONGERN and "IMPORT (INTEGER : longername)" is REF
 * LONGERN (tests/oracle100 MB2 listing line 1, MB1 714; MP 3). A BRF symbol holds seven
 * characters (docs/be-nd100/brf-decoded.md 2).
 * LIMIT: letters and digits only - what the six-bit code of a BRF symbol makes of
 * another character in a PLANC name was not measured, so such a name is refused. A name
 * with ALIAS is refused: PLANC-100 was not asked what it writes for one.
 * Returns the name with an underscore in front, in `out` (MOD_NAME_MAX + 2 bytes), or
 * NULL after refusing.
 */
static const char *mod_name(emitter *em, const char *name, const char *alias, char *out)
{
    size_t i;
    if (alias != NULL)
    {
        refuse(em, "EXPORT or IMPORT of a name with ALIAS (what PLANC-100 writes for it is "
                   "not measured)");
        return NULL;
    }
    if (name == NULL || name[0] == 0)
    {
        refuse(em, "EXPORT or IMPORT of something without a name");
        return NULL;
    }
    out[0] = '_';
    for (i = 0; i < MOD_NAME_MAX && name[i] != 0; i++)
    {
        char c = name[i];
        if (c >= 'a' && c <= 'z')
        {
            c = (char)(c - 'a' + 'A');
        }
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
        {
            refuse(em, "EXPORT or IMPORT of a name that is not letters and digits (what "
                       "PLANC-100 writes for it is not measured)");
            return NULL;
        }
        out[i + 1] = c;
    }
    out[i + 1] = 0;
    return out;
}

/* 1 if two names are the same for the loader: the same in their first seven characters. */
static int mod_same_name(const char *a, const char *b)
{
    return a != NULL && b != NULL && strncmp(a, b, MOD_NAME_MAX) == 0;
}

/*
 * RULE: two names of one module that other modules or the loader see must differ in
 * their first seven characters, or the module is refused.
 * WHY: both would be the one symbol the linker knows. For this back end there is a
 * second reason: the register memory names a data-element by its declaration, so it
 * would hold two imported names for two places while they are one - a store into the
 * one would leave an old value "known" for the other.
 * LIMIT: measured 2026-10-19 (docs/measurements/export-names-2026-10-19.md): PLANC-100 F
 * compiles such a module with no message and the BRF loader says "Redefinition. First
 * applies"; its object was not compared. Ours stops with a message that names the cause
 * (BUGS.md PE1).
 */
/*
 * RULE: two IMPORTED ROUTINES whose names are the same in their first seven characters are
 * taken: each name has a word of its own in the list, shared by the calls of that name, and
 * both words carry the one REF of the seven characters (routine_word, mod_same_before).
 * WHY: PLANC-100 F, measured 2026-12-24 (tests/oracle100 NS71, NS72, NS74, NS75; 0
 * diagnostics each): NS71 "sleepera ; sleeperb" is JPL I to two words, REF SLEEPER at
 * each; NS74 calls SLsleep, SLsleepShort, SLsleep and writes two words with REF SLSLEEP,
 * the first and the third call to the first. An import that is not used writes no word
 * (NS72, NS75; the phase-R programs ECHOPL, ECHOSH, ECHOUD, FINGER with the SLIB include).
 * LIMIT: two imported data-elements alike (NS73: two words with REF COUNTER as well) stay
 * refused - the register memory knows an imported data-element by its word's text
 * (mod_content_var) and would take the two for one. An exported name beside an imported
 * one, or two exported names, were not measured and stay refused.
 */
static int mod_two_imported_routines(const ir_unit *u, size_t i, size_t j)
{
    const ir_routine *a;
    const ir_routine *b;
    if (i < u->nvars || j < u->nvars)
    {
        return 0;
    }
    a = &u->routines[i - u->nvars];
    b = &u->routines[j - u->nvars];
    return a->external && b->external && !a->exported && !b->exported && !a->is_main &&
           !b->is_main && a->alias == NULL && b->alias == NULL && !a->library && !b->library;
}

/* How many imported routines before `rt` have a name the same as its own in the first seven
 * characters (mod_two_imported_routines): 0 for the first of them. */
static int mod_same_before(const emitter *em, const ir_routine *rt)
{
    const ir_unit *u = em->unit;
    size_t i;
    int n = 0;
    for (i = 0; i < u->nroutines && &u->routines[i] != rt; i++)
    {
        if (u->routines[i].external && !u->routines[i].library &&
            mod_same_name(u->routines[i].name, rt->name))
        {
            n++;
        }
    }
    return n;
}

static void mod_check_names(emitter *em)
{
    const ir_unit *u = em->unit;
    size_t i;
    size_t j;
    for (i = 0; i < u->nvars + u->nroutines && !em->why; i++)
    {
        const char *a;
        int seen_a;
        if (i < u->nvars)
        {
            a = u->vars[i].name;
            seen_a = u->vars[i].external || u->vars[i].exported;
        }
        else
        {
            const ir_routine *r = &u->routines[i - u->nvars];
            a = r->name;
            seen_a = r->external || r->exported || r->is_main;
        }
        if (!seen_a)
        {
            continue;
        }
        for (j = i + 1; j < u->nvars + u->nroutines; j++)
        {
            const char *b;
            int seen_b;
            if (j < u->nvars)
            {
                b = u->vars[j].name;
                seen_b = u->vars[j].external || u->vars[j].exported;
            }
            else
            {
                const ir_routine *r = &u->routines[j - u->nvars];
                b = r->name;
                seen_b = r->external || r->exported || r->is_main;
            }
            if (seen_b && mod_same_name(a, b) && !mod_two_imported_routines(u, i, j))
            {
                refuse(em, "two exported or imported names that are the same in their first "
                           "seven characters (the loader knows a name by seven)");
                return;
            }
        }
    }
}

/* The word of a list that holds the address of an imported data-element: its name, which
 * becomes a REF group (MP 1.1: "LDA I * 162" with REF GV at the word, MA1 506 and 670).
 * For an array the name stands for the address of index 0 (mod_entry_shift), which is
 * what every instruction on an element wants. */
static int mod_address_of(emitter *em, const ir_var *v)
{
    char w[MOD_NAME_MAX + 2];
    if (mod_name(em, v->name, v->alias, w) == NULL)
    {
        return content_of(em, "0", NULL); /* refused: the text is never written */
    }
    return content_of(em, w, NULL);
}

/* The imported data-element a word of a list is the address of ("_NAME"), or NULL: the
 * register memory's name for it (emit100_regs.inc, content_var). mod_check_names has
 * seen to it that no two imported names are one symbol. */
static const ir_var *mod_content_var(const emitter *em, const char *text)
{
    const ir_unit *u = em->unit;
    size_t i;
    size_t n;
    if (text[0] != '_')
    {
        return NULL;
    }
    n = strlen(text + 1);
    for (i = 0; i < u->nvars; i++)
    {
        const ir_var *v = &u->vars[i];
        if (v->external && v->name != NULL && strncmp(v->name, text + 1, MOD_NAME_MAX) == 0 &&
            (strlen(v->name) >= MOD_NAME_MAX ? n == MOD_NAME_MAX : strlen(v->name) == n))
        {
            return v;
        }
    }
    return NULL;
}

/*
 * RULE: the entry of an exported array is the address its element with index 0 would
 * have. Returns the number of words from the first word of the data-element to that
 * address (0 or less for bounds from 0 up; more than 0 for a negative lowest index).
 * WHY (tests/oracle100 MD2, the listing lines given; MP 2):
 *     INTEGER ARRAY : hi10(10:12)  at word 1      SRL 177767 ; ENTR HI10 ; SRL 1     (1)
 *     BYTES : bt2(2:7)             at word 4      SRL 3 ; ENTR BT2 ; SRL 4           (4)
 *     INTEGER ARRAY : neg(-2:1)    at word 23     SRL 25 ; ENTR NEG ; SRL 23         (23)
 *     INTEGER ARRAY : garr(0:4)                   ENTR GARR, no SRL             (MA2 3)
 * and the module that imports it uses the name as the address for index 0: "hi10(11)"
 * is SAX 13 ; LDA ,X I with REF HI10 at the word (MD1 545-546 and 701), "bt2(3)" SAX 3 ;
 * LDT with REF BT2 ; LBYT (MD1 613-615 and 704). A word array moves by its lowest index, BYTES
 * by half of it (two bytes to a word).
 * Two dimensions the same with the index both lowest indexes make together:
 *     INTEGER ARRAY ARRAY : m2d(1:2,1:3)  at word 12   SRL 6 ; ENTR M2D ; SRL 12    (12)
 * which is 12B - (1 * 3 + 1) = 6: the front end hands that sum over as ir_var.index0,
 * in bytes.
 * Elements of two words the same, the address in words: "INTEGER4 ARRAY : l4(1:16)" at
 * word 1 is SRL 177777 ; ENTR L4 ; SRL 1 - two words in front - and "n4(-1:2)" at 256
 * has its entry at 260 (tests/oracle100 MX2, listing 1 and 256; the chat server CHATSV:
 * memberMagic(1:16) at 23 with ENTR at 21).
 * BYTES with an odd distance - an odd lowest index, or two dimensions whose lowest
 * indexes make an odd one together - has its entry at the word index 0 lies in, counted
 * with the unused byte in front: "b2(1:16, 1:16)" at 41 is SRL 31 ; ENTR B2 ; SRL 41 (17
 * bytes: 8 words), "b3(1:3, 0:2)" at 242 has ENTR at 241, "b1(1:4)" and "b5(0:1, 1:3)"
 * have no SRL (MX2, listing 41, 242, 253, 266; bytes_index0 in emit100_data.inc).
 * LIMIT: elements of one byte, one word or two words. An array of records with index 0
 * away from its first element is refused: where PLANC-100 puts its entry was not
 * measured. BYTES with a negative odd lowest index never comes here (emit_data refuses
 * it, BUGS.md nd100 D13).
 */
static int64_t bytes_index0(int64_t off); /* emit100_data.inc */

static int64_t mod_entry_shift(emitter *em, const ir_var *v)
{
    if (!v->is_array || v->index0 == 0)
    {
        return 0;
    }
    if (v->elem_size == 1 && v->index0 < 0)
    {
        return bytes_index0((int64_t)v->index0) / 2;
    }
    if ((v->elem_size == 2 || v->elem_size == 1 || v->elem_size == 4) && v->index0 % 2 == 0)
    {
        return (int64_t)v->index0 / 2;
    }
    refuse(em, "EXPORT of an array whose index 0 is not its first element and whose "
               "elements are not one byte, one word or two words (where PLANC-100 puts "
               "its entry is not measured)");
    return 0;
}

/* The lines in front of an exported data-element or routine: the name is made global,
 * and a stab says how far its entry lies from here when that is not 0 (aout2brf.h,
 * AOUT16_N_ENTRY: the converter writes SRL ; ENTR ; SRL for it). */
static void mod_export(emitter *em, const char *name, const char *alias, int64_t shift)
{
    char w[MOD_NAME_MAX + 2];
    if (mod_name(em, name, alias, w) == NULL)
    {
        return;
    }
    out(em, "\t.globl %s\n", w);
    if (shift != 0)
    {
        out(em, "\t.stabs \"%s\",0xa4,0,0,%" PRId64 "\n", w, shift);
    }
    out(em, "%s:\n", w);
}
