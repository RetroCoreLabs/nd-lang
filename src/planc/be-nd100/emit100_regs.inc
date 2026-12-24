/*
 * emit100_regs.inc - part of emit100.c: what PLANC-100 F remembers about its registers,
 * and where it writes its address words.
 *
 * Every rule here was measured on code the real PLANC-100 F wrote; the tables with the
 * probe name and the listing lines for every row are docs/be-nd100/byte-rules.md ("BR n"
 * below is a section of that file). The probes are tests/oracle100/RG*, PS*, PJ*, PT*,
 * PZ*, PD01, PF01, PX1, PL01 and N100A..D.
 *
 * THE ONE LIMIT THAT COMES BEFORE ALL OTHERS (the owner's): the register memory may only
 * leave out work whose result is already there. It must never change what a program
 * computes. So everything here FORGETS BY DEFAULT: a line made by any path this file does
 * not know (new_item) forgets A and T, and a register is kept only over the instructions
 * named in regs_insn and regs_ref, each of which cannot change it.
 *
 * ONE MEMORY, FOUR REGISTERS. A and T name a data-element of the module or a word of the
 * frame (frame_var); X is known to hold FREES or nothing (regs_x); Z is the data-element
 * last set to 0 (regs_z). A call forgets all four. At a label A and X are joined over
 * every way to it, T and Z are forgotten.
 *
 * Open, each in BUGS.md section "nd100": D9 (two corners of the list rule that are not
 * measured). D12 (a result the real compiler's memory gets wrong) is copied since
 * 2026-11-29: binary_div in emit100.c.
 */

/* ======================================================================================
 * 1. THE REGISTER MEMORY (BR 1)
 * ====================================================================================== */

static int starts(const char *s, const char *with)
{
    return strncmp(s, with, strlen(with)) == 0;
}

/* The data-element a word of a list is the address of ("Lv<n>"), or NULL. */
static const ir_var *content_var(const emitter *em, int content_index)
{
    const char *t = em->contents[content_index].text[0];
    /* an imported data-element: its name stands at the word ("_NAME"). The real
     * compiler remembers it like one of the module - "sv =: gq ; gq + 1 =: k" is LDA I ;
     * STA I ; AAA 1 with no load of gq, "k / sv =: i ; i + sv =: j" has RADD ST DA
     * (tests/oracle100 MD1, listing 500-503, 520-526; emit100_mod.inc) */
    if (em->contents[content_index].cname != NULL)
    {
        return em->contents[content_index].tvar; /* a named constant: a stand-in */
    }
    if (em->contents[content_index].words == 1 && t[0] == '_')
    {
        return mod_content_var(em, t);
    }
    if (em->contents[content_index].words != 1 || t[0] != 'L' || t[1] != 'v')
    {
        return NULL;
    }
    return &em->unit->vars[text_int(t + 2)];
}

/*
 * RULE: a one-word parameter, value word or local of the routine is a data-element for the
 * register memory like one of the module: A and T are known to hold "the word at B + d".
 *
 * WHY: PLANC-100 F leaves the same loads out for them (BR 1.9): "p =: x ; x + 1 =: y" is
 * LDA ,B p ; STA ,B x ; AAA 1 ; STA ,B y (RL01 463-466), "p =: x ; p + 2 =: y" loads p
 * again (RL01 503-507: after the store A is x, one data-element), "g / x =: y ; g / x =: h"
 * has one LDT ,B x (RL02), and a routine with an in-value starts STA ,B in ; SHA 1 (BE01
 * 536-537).
 *
 * HOW: the memory names a data-element by a pointer to its ir_var. A word of the frame has
 * no ir_var, so each of the 256 words B can reach has a stand-in here, used only for its
 * address: frame_var(d) is the name of "the word at B + d". Nothing is ever read from a
 * stand-in.
 *
 * LIMIT: only the words the front end laid out (parameters, value word, locals:
 * B_FIRST .. B_FIRST + frame_words - 1) have a name. The words this back end takes for
 * values that wait (temp_get) have none: a register is never known to hold one of those,
 * and nothing was measured that needs it. A call forgets everything, so a WRITE parameter
 * that is copied back cannot leave an old value known.
 */
static const ir_var regs_frame_word[256];

static const ir_var *frame_var(const emitter *em, int d)
{
    if (d == B_FREES) /* FREES is a word like the others (regs_x) */
    {
        return &regs_frame_word[d + 128];
    }
    /* ERRCODE, word 5 of the stack element, is a word like the others too: the entry of
     * a handler stores A into it (STA ,B -173) and "ERRCODE =: h" as the first statement
     * of the handler is then STA I h with no load (tests/oracle100 HN3, listing 515-516;
     * "ERRCODE + 1" is AAA 1, HN4 661-662; emit100_on.inc, on_entry) */
    if (d == B_FIRST - 1)
    {
        return &regs_frame_word[d + 128];
    }
    if (d < B_FIRST || d > 127)
    {
        return NULL;
    }
    /* the parameters, the value word and the locals; and a word the front end made by
     * itself (a limit, the word of a handler) from the statement on that makes it, at
     * the place this back end gave it (emit100_on.inc, on_take) */
    if (d >= B_FIRST + em->frame_words)
    {
        int i;
        for (i = 0; i < em->nhmap; i++)
        {
            if (em->hmap[i].d == d)
            {
                return &regs_frame_word[d + 128];
            }
        }
        return NULL;
    }
    return &regs_frame_word[d + 128];
}

/* 1 if op is "<name> ,b <d>"; then *d is the displacement. */
static int frame_op(const char *op, const char *name, int *d)
{
    size_t n = strlen(name);
    if (strncmp(op, name, n) != 0 || strncmp(op + n, " ,b ", 4) != 0)
    {
        return 0;
    }
    *d = text_int(op + n + 4);
    return 1;
}

/* A new routine starts with nothing known. Called for the first line of every routine. */
static void regs_reset(emitter *em)
{
    em->a_var = em->t_var = em->z_var = em->z_before = NULL;
    em->x_frees = em->x_before = 0;
    em->dead = 0;
    if (em->caplabs)
    {
        memset(em->lab_a, 0, em->caplabs * sizeof *em->lab_a);
        memset(em->lab_n, 0, em->caplabs * sizeof *em->lab_n);
        memset(em->lab_x, 0, em->caplabs * sizeof *em->lab_x);
    }
}

/*
 * RULE: after a whole instruction (one that needs no word of a list), A and T are known
 * to hold what they held before only if the instruction is in the two lists below.
 *
 * WHY: PLANC-100 F keeps using a value it left in A or T (BR 1.1, 1.6). Which
 * instructions it believes keep a register was not read from its code, so this is the
 * machine's own truth instead: an instruction is listed only if it cannot change the
 * register (ND-100 Reference Manual ND-06.014.2A, the instruction descriptions).
 *
 * LIMIT: never add an instruction to a list because a probe would match with it. A is
 * kept over a store into the stack element (STA ,B: A is what was stored), LDT, SAT, SKP
 * and COPY SA DT - and NOT over a store through X (measured: see keeps_a).
 * T is kept over a store into the stack element (STA ,B), over the instructions that
 * work on A alone, over RDIV ST (A,D divided by T: quotient in A, remainder in D) and
 * over a skip. T is NOT kept over a store through X: that word could be the data-element
 * T is a copy of.
 */
/*
 * RULE (BUGS.md nd100 D39): a variable that is the CONTROL VARIABLE of a FOR statement
 * anywhere in the module is never forgotten over a store through X into an element of an
 * array: A still holds it behind "STA ,X I ,B q" (an array of the routine or a parameter),
 * where any other variable is loaded again. The loop does not have to be the one the
 * statement stands in, or be in front of it, or in the same routine.
 * WHY (tests/oracle100 DQ1 to DQ12, real object and program file):
 *   n =: q(0) ; n =: r              LDA n ; SAX 0 ; STA ,X I q ; LDA n ; STA r  (DQ1: a
 *                                   parameter, reloaded; DQ2: a local set before, the same)
 *   FOR i ... DO i =: q(0) ; i =: r ENDFOR   LDA i ; SAX 0 ; STA ,X I q ; STA r   (DQ6)
 *   FOR j ... DO FOR i ... DO j =: q(0) ; j =: r ...        no reload of j (DQ7)
 *   FOR i ... ENDFOR ; i =: q(0) ; i =: r                   no reload of i (DQ8)
 *   i =: q(0) ; i =: r ; FOR i ... ENDFOR                   no reload, the loop comes later
 *                                                           (DQ10)
 *   gi =: q(0) ; gi =: r, and FOR gi in the routine before it (DQ11) or behind it (DQ12)
 *   FOR i ... DO i =: q(0) ENDFOR ends with COPY SA DX, not LDX ,B i (DQ3: LVT, D39)
 * Why the real compiler does this is not known; a control variable cannot be assigned in
 * its loop, which would make it safe from a store through an address, but the loop being
 * behind the store or in another routine says it is a property of the variable for the
 * whole module (a first pass over the source), not of the loop.
 * LIMIT: the stores "STA ,X I ,B" of one word; not measured: "STA ,X 6" (the arguments of
 * a call, where A is forgotten for an ordinary variable: BE02 546-551), STZ, STF, STD,
 * a control variable of two words, or one of an IMPORTed data-element.
 */
static int ctl_var(emitter *em, const ir_var *v)
{
    const ir_routine *r;
    const ir_stmt *s;
    size_t i;

    if (v == NULL)
    {
        return 0;
    }
    if (em->ctl_mod == NULL)
    {
        em->ctl_mod = (char *)calloc(em->unit->nvars + 1u, 1);
        if (em->ctl_mod == NULL)
        {
            refuse(em, "out of memory");
            return 0;
        }
        for (i = 0; i < em->unit->nroutines; i++)
        {
            r = &em->unit->routines[i];
            for (s = r->body; s != NULL; s = s->next)
            {
                /* a one-word data-element of the module, as is_global (emit100.c, which
                 * stands further down than this file) says */
                if ((s->kind == IRS_LOOP_UP || s->kind == IRS_LOOP_DOWN) && s->e != NULL &&
                    s->e->kind == IRX_VAR && s->e->size == 2 && s->e->var != NULL &&
                    s->e->value == 0 && !s->e->var->is_record)
                {
                    em->ctl_mod[s->e->var - em->unit->vars] = 1;
                }
            }
        }
    }
    if (v >= em->unit->vars && v < em->unit->vars + em->unit->nvars)
    {
        return em->ctl_mod[v - em->unit->vars];
    }
    if (v >= regs_frame_word && v < regs_frame_word + 256)
    {
        if (em->ctl_rt != em->rt)
        {
            memset(em->ctl_frame, 0, sizeof em->ctl_frame);
            em->ctl_rt = em->rt;
            if (em->rt != NULL)
            {
                for (s = em->rt->body; s != NULL; s = s->next)
                {
                    if ((s->kind == IRS_LOOP_UP || s->kind == IRS_LOOP_DOWN) && s->e != NULL &&
                        s->e->kind == IRX_LOCAL && s->e->size == 2 && s->e->value % 2 == 0 &&
                        s->e->value >= 0 && s->e->value / 2 < 256)
                    {
                        em->ctl_frame[s->e->value / 2] = 1;
                    }
                }
            }
        }
        return em->ctl_frame[v - regs_frame_word];
    }
    return 0;
}

/* What the words of the frame say about the registers (regs_insn). Split out of regs_insn();
 * the code is unchanged. */
static void regs_frame_insn(emitter *em, const ir_var *a, const ir_var *t, const ir_var *z, const char *op)
{
    const ir_var *p;
    int d;

    /* The words of the frame (frame_var above; BR 1.9). A store into a word makes A
     * known to hold it and T and Z forget it; a load makes the register known to hold
     * it; STZ makes every register forget it and Z hold it. A word that has no name (a
     * waiting value) leaves the register that was loaded unknown. */
    if (frame_op(op, "sta", &d))
    {
        p = frame_var(em, d);
        if (p != NULL)
        {
            em->a_var = p;
            if (t == p)
            {
                em->t_var = NULL;
            }
            if (z == p)
            {
                em->z_var = NULL;
            }
        }
        if (d == B_FREES)
        {
            em->x_frees = 0; /* FREES itself changed (frees_add) */
        }
    }
    else if (frame_op(op, "lda", &d))
    {
        em->a_var = frame_var(em, d);
    }
    else if (frame_op(op, "ldt", &d))
    {
        em->t_var = frame_var(em, d);
    }
    else if (frame_op(op, "stz", &d))
    {
        p = frame_var(em, d);
        if (a == p)
        {
            em->a_var = NULL;
        }
        if (t == p)
        {
            em->t_var = NULL;
        }
        em->z_var = p;
        if (d == B_FREES)
        {
            em->x_frees = 0;
        }
    }
    else if (frame_op(op, "ldx", &d))
    {
        /* RULE (regs_x): "LDX ,B -176" leaves X known to hold FREES. */
        em->x_frees = d == B_FREES;
        em->z_var = z;
    }
    else if (starts(op, "copy sa dx"))
    {
        /* X := A: X holds FREES if A is known to hold it (need_x) */
        em->x_frees = a != NULL && a == frame_var(em, B_FREES);
    }
}

/* A is NOT kept over a store through X ("sta ,x"): the real compiler loads again
 * behind one - "mix(x, y, x)" is LDA ,B x ; STA ,X 6 ; LDA ,B x ; STA ,X 10 (BE02
 * 546-551), "v2(g, g)" the same with LDA I g twice (RL05). */
/* "aax", "sax": they change X and nothing else (ND-06.014.2A), and the real compiler
 * goes on using A behind them - "70 =: x ; 0 =: r ; IF x < ia(k + 1)" is SAA 106 ; STA
 * I x ; STZ I r ; LDX I k ; AAX 1 ; LDT ,X I ; SKP DA LST ST with no load of x
 * (tests/oracle100 EL8, the first IF; regs_ref has the LDX I). */
/* "stz ,x": STZ through X does not use A, and the real compiler goes on using A behind it:
 * "5 =: i ; i ** 0" is SAA 5 ; STA I i ; LDX ,B -176 ; STZ ,X 6 ; JPL I (5IXI with no load
 * of i (tests/oracle100 XG5, listing 546-550). A store of A through X ("sta ,x") is not
 * on the list: the real compiler loads again behind that one. */
static const char *const keeps_a[] = {"sta ,b", "stz ,b", "ldt ", "ldx ,b", "sat ", "skp ",
                                      "copy sa dt", "copy sa dx", "aax ", "sax ", "stz ,x",
                                      /* AAT adds a number to T and nothing else
                                       * (ND-06.014.2A); it follows LDT in the address of
                                       * BYTES inside a record, in front of LBYT and SBYT */
                                      "aat ",
                                      /* B to T: the address of a local record */
                                      "copy sb dt"};
static const char *const keeps_t[] = {"sta ,b",
                                      "stz ,b",
                                      "lda ",
                                      "ldx ,b",
                                      "saa ",
                                      "aaa ",
                                      "add ",
                                      "sub ",
                                      "radd sx da",
                                      "mpy ",
                                      "sha ",
                                      "rdiv st",
                                      (".word " WORD_SAD_SHR_16),
                                      "skp ",
                                      "copy cm1 ad1 sa da",
                                      "radd sa da",
                                      "rsub sa da",
                                      "radd st da",
                                      "rsub st da",
                                      "copy ad1 st da",
                                      "copy sa dx",
                                      /* COPY SD DA, the remainder of RDIV into A, changes A
                                       * alone: "WHILE n MOD d >< 0" at the end of a FOR
                                       * body is LDT I d ; RDIV ST ; COPY SD DA ; JAZ and the
                                       * step behind it COPY ST DX with no load of d
                                       * (tests/oracle100 EZL, listing 537-543) */
                                      "copy sd da"};
/* X (regs_x below): everything this back end writes that cannot change X */
/* "ldf ,b": LDF loads T, A and D from three words and leaves X alone (ND-06.014.2A).
 * The second array argument of a call has no second LDX: "two(v, k + 1, w)" is LDF ,B
 * v ; LDX ,B -176 ; STF ,X 6 ; LDA ,B k ; AAA 1 ; STA ,X 11 ; LDF ,B w ; STF ,X 12
 * (tests/oracle100 RL07, listing 514-523). */
/* "copy sb da": A := B, nothing else changes (ND-06.014.2A). The operands of a
 * MONITOR_CALL that are words of the stack element follow each other with ONE load of
 * X: COPY SB DA ; AAA -165 ; LDX ,B -176 ; STA ,X 6 ; COPY SB DA ; AAA -171 ; STA ,X 7
 * (tests/oracle100 MC2, listing 556-564; emit100_mon.inc). */
/* "stf ,b": STF stores T, A and D and changes no register (ND-06.014.2A). The
 * second of two arguments that are parts of arrays has no second load of X: STF ,B
 * -172 ; LDF ,B -172 ; LDX ,B -176 ; STF ,X 6 ; ... STF ,B -172 ; LDF ,B -172 ; STF ,X
 * 11 (tests/oracle100 SA1, listing 1111-1122; emit100_part.inc). */
static const char *const keeps_x[] = {
    "copy sb da", "stf ,b", "radd sx da", "ldf ,b", "sta ", "stz ", "std ,x", "stf ,x", "lda ",
    "ldt ", "saa ", "sat ", "aaa ", "add ", "sub ", "mpy ", "sha ", "rdiv st",
    (".word " WORD_SAD_SHR_16), "skp ", "copy sa dt", "copy st da", "copy cm1 ad1 sa da",
    "swap cld sa dd", "copy sx da", "copy ad1 sx da", "radd sa da", "rsub sa da", "radd st da",
    "rsub st da", "copy ad1 st da",
    /* NOT of a 16-bit value, EXR ST (the variable SHIFT) and REXO ST DA (XOR) change no
     * X: "r2(1, NOT i)", "r2(1, i SHIFT j)" and "OUTPUT(1,'I7',p XOR y)" have no second
     * LDX before STA ,X / STD ,X (tests/oracle100 XX75, XX76, XO55, listing 616-617,
     * 625-626, 543-546) */
    "copy cm1 sa da", "exr st", "rexo st da",
    /* COPY SA DD (the highest index of a part into D)
                                        * changes D alone: "SAA 3 ; STA ,X 7 ; ... ; COPY SA
                                        * DD ; LDA ,B ; LDT * ; STF ,B t ; LDF ,B t ; STF ,X
                                        * 11" has no second LDX (the chat user interface
                                        * CHATUI, its real object at 32600-32605) */
    "copy sa dd",
    /* SHT shifts T and nothing else (ND-06.014.2A);
                                        * written for the address of a BYTES element,
                                        * where the real compiler does not load X
                                        * again behind it: "dif(ADDR(s(4)) ...,
                                        * ADDR(s(0)) ...)" is ... STA ,X 6 ; SAT 0 ;
                                        * SHT SHR 1 ; LDA * ; RADD ST DA ; STA ,X 7
                                        * (tests/oracle100 DF1, listing 1001-1006) */
    "sht ",
    /* AAT changes T alone: the second descriptor of a text move into BYTES inside a
     * record is LDT * ; AAT 1 ; STF ,X 11 with no second LDX (tests/oracle100 DRD5) */
    "aat ",
    /* COPY SB DT: B to T, the address of a local record (tests/oracle100 DRT1: the second
     * descriptor of a text move into BYTES in a local record has no second LDX) */
    "copy sb dt",
    /* LDF ,X reads three words and changes no register but T, A and D: the copy back of a REAL
     * WRITE parameter is LDX ,B -176 ; LDF ,X 6 ; STF I h and the next argument has no second
     * LDX (tests/oracle100 RH02). The arithmetic on T,A,D from the stack element changes no X
     * either: `w1(g, h) + g =: k ; g + w1(g, h)` has no second LDX (RN03). */
    "ldf ,x", "fad ,b", "fsb ,b", "fmu ,b", "fdv ,b",
    /* BSET BCM 170 DT (the minus of T,A,D) changes T alone (RN03) */
    "bset bcm 120 dt"};

static void regs_insn(emitter *em, const ir_var *a, const ir_var *t, const char *op)
{
    const ir_var *z = em->z_before;
    int x = em->x_before;
    size_t i;
    em->a_var = em->t_var = em->z_var = NULL;
    em->x_frees = 0;
    for (i = 0; i < sizeof keeps_a / sizeof keeps_a[0]; i++)
    {
        if (starts(op, keeps_a[i]))
        {
            em->a_var = a;
        }
    }
    for (i = 0; i < sizeof keeps_t / sizeof keeps_t[0]; i++)
    {
        if (starts(op, keeps_t[i]))
        {
            em->t_var = t;
        }
    }
    for (i = 0; i < sizeof keeps_x / sizeof keeps_x[0]; i++)
    {
        if (starts(op, keeps_x[i]))
        {
            em->x_frees = x;
        }
    }
    /* the control variable of a FOR stays in A over a store into an array element (D39) */
    if (starts(op, "sta ,x i ,b ") && a != NULL && ctl_var(em, a))
    {
        em->a_var = a;
    }
    /* Z (regs_z below) is kept over what keeps T, and over a load of T */
    for (i = 0; i < sizeof keeps_t / sizeof keeps_t[0]; i++)
    {
        if (starts(op, keeps_t[i]))
        {
            em->z_var = z;
        }
    }
    if (starts(op, "ldt ") || starts(op, "sat ") || starts(op, "copy sa dt") ||
        starts(op, "copy st da"))
    {
        em->z_var = z;
    }
    regs_frame_insn(em, a, t, z, op);
    /* RULE: "COPY SA DT" with A known to hold v leaves T known to hold v too.
     * WHY: "5 =: b ; a < b =: p ; a = b =: q" is SAA 5 ; STA I b ; COPY SA DT ; LDA I a ;
     * SKP DA LST ST ... STA I p ; LDA I a ; SKP DA EQL ST (tests/oracle100 DB1, listing
     * 505-520): the second relation has no LDT I b, and nothing but this COPY put b
     * into T.
     * LIMIT: the instruction copies A to T, so T holds what A held - the machine's own
     * truth; t_var is given up by everything that gives it up after an LDT I. */
    if (starts(op, "copy sa dt"))
    {
        em->t_var = a;
    }
    /* RULE: "COPY ST DA" leaves A known to hold what T is known to hold, and T as it was.
     * WHY: it is the load the real compiler writes for a data-element that is in T (eval
     * in emit100.c, case IRX_VAR; DB2 701-707).
     * LIMIT: the instruction copies T to A and changes nothing else. */
    if (starts(op, "copy st da"))
    {
        em->a_var = t;
        em->t_var = t;
    }
}

/*
 * RULE: "LDA I v" and "STA I v" leave A known to hold the data-element v, and nothing
 * else: A is remembered as ONE data-element, the last one loaded or stored. "LDT I v"
 * leaves T known to hold v. A store into v makes T forget v.
 *
 * WHY, with the evidence (BR 1.1 - 1.6):
 *   - "5 =: a ; a =: b" is SAA 5, STA a, STA b (RG01 501-503): the store left a in A.
 *   - "a =: b ; a + 1 =: c" is LDA a, STA b, LDA a, AAA 1 (RG01 562-566): after the store
 *     A is b and no longer a - one data-element, not a set.
 *   - "DO WHILE a < 10 ... ENDDO ; a + 2 =: b" is LDA a, SAT 12, SKP, JMP out ... out:
 *     AAA 2 (RG08 613-623): a load is remembered too.
 *   - "5 =: a ; 5 =: b" loads the 5 twice (RG01 520-523): constants are not remembered.
 *   - "b / a =: c ; b / a =: d" has one LDT I a (RG09 505-514); "b / a =: c ; 5 =: a ;
 *     b / a =: d" has two (RG10 531-544): the store into a made T forget it.
 *
 * LIMIT: an instruction that takes a word of a list and is not named here forgets both
 * registers; a call (JPL) does. Do not make a second data-element "also in A": the real
 * compiler does not (RG02 546-551), and the bytes would differ.
 */
static void regs_ref(emitter *em, const ir_var *a, const ir_var *t, const char *op,
                     int content_index)
{
    const ir_var *v = content_var(em, content_index);
    const ir_var *z = em->z_before;
    em->a_var = em->t_var = em->z_var = NULL;
    /* X (regs_x below) is kept over the instructions named here, none of which can
     * change X (loads of A, T and D, stores of A and of zero, arithmetic and logic on A):
     * not over a call (JPL), a load of X, or anything not named. Z (regs_z) is kept over
     * the same, but a store into the data-element it names. */
    em->x_frees = 0;
    if (starts(op, "lda") || starts(op, "sta") || starts(op, "ldt") || starts(op, "stz") ||
        starts(op, "add") || starts(op, "sub") || starts(op, "mpy") || starts(op, "ldd") ||
        starts(op, "and") || starts(op, "ora"))
    {
        em->x_frees = em->x_before;
        if (!(v != NULL && z == v && strcmp(op, "sta i") == 0))
        {
            em->z_var = z;
        }
    }
    else if (starts(op, "ldf") || starts(op, "stf") || starts(op, "fad") || starts(op, "fsb") ||
             starts(op, "fmu") || starts(op, "fdv"))
    {
        /* the instructions on T,A,D change no X: behind LDF I and STF I the next argument of a
         * call has no second LDX (RH02: LDX ,B -176 ; LDF ,X 6 ; STF I h ; LDF I g ; STF ,X 6) */
        em->x_frees = em->x_before;
    }
    if (strcmp(op, "stz i") == 0 && v)
    {
        em->z_var = v;
    }
    if (strcmp(op, "lda i") == 0 && v)
    {
        em->a_var = v;
        em->t_var = t;
    }
    else if (strcmp(op, "sta i") == 0 && v)
    {
        em->a_var = v;
        em->t_var = t == v ? NULL : t;
    }
    else if (strcmp(op, "ldt i") == 0 && v)
    {
        em->a_var = a;
        em->t_var = v;
    }
    else if (strcmp(op, "stz i") == 0 && v)
    {
        /* RULE: "STZ I v" keeps A and T, but neither is known to hold v any longer.
         * WHY: "TRUE =: p ; FALSE =: q ; p AND q =: r" is SAA 1 ; STA I p ; STZ I q ; AND I
         * q ; STA I r (tests/oracle100 DB2, listing 507-513): p is still known to be in A
         * behind the STZ. That T is kept was not in a probe; STZ changes no register
         * (ND-06.014.2A), which is the ground the lists of regs_insn stand on.
         * LIMIT: v itself is 0 now, so a register that was a copy of v is forgotten. */
        em->a_var = a == v ? NULL : a;
        em->t_var = t == v ? NULL : t;
    }
    else if (strcmp(op, "sta ,x i") == 0 || strcmp(op, "stz ,x i") == 0)
    {
        /* RULE: a store into an element of a word array of the module ("STA ,X I *",
         * and "STZ ,X I *" the same) leaves A known to hold what it held.
         * WHY (STZ): "0 =: memberUsed(i)" behind "STA ,B d ; LDX ,B i" is ... STZ ,X I
         * memberUsed ; LDX ,B -176 ; STA ,X 6 ; LDA ,B d ... - A still holds d, the next
         * use of d has no load (the chat server, reapDead, real object at 23357; BUGS.md
         * nd100 D36). STZ changes no register (ND-06.014.2A).
         * WHY: "k =: ia(at + 1) ; k + 1 =: ia(at + 2)" is AAX 1 ; LDA I k ; STA ,X I ia ;
         * AAA 1 ; LDX I at ; AAX 2 ; STA ,X I ia (tests/oracle100 EM2, listing 636-644):
         * no load of k behind the store. (A store through X plus a number, "STA ,X 6",
         * does make A forget: regs_insn, keeps_a.)
         * LIMIT: A itself is not changed by a store. The data-element A is a copy of
         * could only be hit by this store with an index outside the bounds of the
         * array, which nothing checks and the manual does not define (emit100_idx.inc
         * has the same limit for X). T is not kept: not measured. An element of an
         * array PARAMETER ("STA ,X I ,B d") is another instruction and forgets. */
        em->a_var = a;
    }
    else if (strcmp(op, "ldt") == 0 && v != NULL && em->contents[content_index].cname)
    {
        /* T := the word of a named constant: T is known to hold it (the stand-in), A stays */
        em->a_var = a;
        em->t_var = v;
    }
    else if (starts(op, "ldt"))
    {
        /* T := a constant or an address ("ldt"), or an element through X ("ldt ,x i"):
         * A stays. RULE: a load of T, whatever its operand, leaves A known to hold what
         * it held. WHY: "ia(t) =: h ; IF h > ib(t) THEN ib(t) =: h ENDIF ; h RETURN" is
         * LDX ,B t ; LDA ,X I ia ; STA ,B h ; LDT ,X I ib ; SKP DT LST SA ; JMP ; LDA ,X I ib
         * ; STA ,B h and then no load of h behind the label - A holds h on both ways
         * (tests/oracle100 RM1; the chat server's buildStatus, its real object at
         * 12627-12632). LIMIT: LDT changes T alone (ND-06.014.2A). */
        em->a_var = a;
    }
    else if (strcmp(op, "ldx i") == 0 || strcmp(op, "ldx") == 0)
    {
        /* RULE: a load of X through a word of a list (an index: a data-element or a
         * constant) leaves A known to hold what it held.
         * WHY: "70 =: x ; 0 =: r ; IF x < ia(k + 1)" has no load of x behind LDX I k ; AAX
         * 1 (tests/oracle100 EL8, listing 641-645; the description of the right operand
         * comes before the left one is loaded: emit100_pair.inc).
         * LIMIT: LDX changes X alone (ND-06.014.2A). T is not kept: not measured. */
        em->a_var = a;
    }
    else if (strcmp(op, "lda") == 0 || strcmp(op, "lda ,x i") == 0 || starts(op, "add") ||
             starts(op, "sub") || starts(op, "mpy"))
    {
        /* A changed, T did not. "LDA ,X I *", the load of an element of a module array,
         * is one of them: "want =: ... ; IF rowShown(i) >< want THEN ... ENDIF ; want
         * ..." is STA ,B want ; COPY SA DT ; LDX ,B i ; LDA ,X I rowShown ; SKP DA UEQ ST
         * ; JMP ; COPY ST DA - T still holds want behind the element's load (the chat
         * client CHAT, real object at 44006; BUGS.md nd100 D42 place 2). LDA changes A
         * alone (ND-06.014.2A). */
        em->t_var = t;
    }
}

/* Makes room for label l in the three lists. Returns 1; 0 when memory is short (the unit is
 * refused and the caller must not index the lists). */
static int regs_labels(emitter *em, int l)
{
    size_t need = (size_t)l + 1u;
    size_t old = em->caplabs;
    size_t newcap;
    const ir_var **new_a;
    int *new_n;
    char *new_x;
    if (need <= old)
    {
        return 1;
    }
    newcap = (need * 2u) + 16u;
    /* each list is kept as soon as it is moved, so a failure part-way loses nothing */
    new_a = (const ir_var **)realloc((void *)em->lab_a, newcap * sizeof *em->lab_a);
    if (new_a == NULL)
    {
        refuse(em, "out of memory");
        return 0;
    }
    em->lab_a = new_a;
    new_n = (int *)realloc(em->lab_n, newcap * sizeof *em->lab_n);
    if (new_n == NULL)
    {
        refuse(em, "out of memory");
        return 0;
    }
    em->lab_n = new_n;
    new_x = (char *)realloc(em->lab_x, newcap * sizeof *em->lab_x);
    if (new_x == NULL)
    {
        refuse(em, "out of memory");
        return 0;
    }
    em->lab_x = new_x;
    em->caplabs = newcap;
    memset((void *)(em->lab_a + old), 0, (em->caplabs - old) * sizeof *em->lab_a);
    memset(em->lab_n + old, 0, (em->caplabs - old) * sizeof *em->lab_n);
    memset(em->lab_x + old, 0, (em->caplabs - old) * sizeof *em->lab_x);
    return 1;
}

/* A jump to label l was written with A known to hold `a`: the label will be reached with
 * that, among others. A jump changes no register. */
static void regs_jump(emitter *em, int l, const ir_var *a, const ir_var *t)
{
    em->a_var = a;
    em->t_var = t;
    em->x_frees = em->x_before;
    em->z_var = em->z_before;
    if (l < 0)
    {
        return;
    }
    if (!regs_labels(em, l))
    {
        return;
    }
    /* a jump in code that is never reached is counted and brings nothing known */
    if (em->lab_n[l] == 0 && !em->dead)
    {
        em->lab_a[l] = a;
        em->lab_x[l] = (char)(em->x_frees != 0);
    }
    else
    {
        if (em->dead || em->lab_a[l] != a)
        {
            em->lab_a[l] = NULL;
        }
        if (em->dead || !em->x_frees)
        {
            em->lab_x[l] = 0;
        }
    }
    em->lab_n[l]++;
}

/* 1 if every way to label l of the routine being built is a jump of the intermediate
 * form that stands BEFORE the label (so that regs_jump has seen them all when the label
 * comes). A label that a later statement jumps to (the start of a loop) is not; nor is
 * any label of a routine with local subroutines, whose ways in this file does not follow. */
static const ir_routine *sub_routine_of(const emitter *em, const ir_routine *rt,
                                        const ir_stmt *sub_entry); /* emit100_routines.inc */

static int label_only_from_before(const emitter *em, int l)
{
    const ir_stmt *s;
    int past = 0;
    if (em->rt == NULL)
    {
        return 0;
    }
    /* a label of the back end's own whose maker says so (label_fwd in emit100_data.inc):
     * the local subroutines below still take the rule away */
    if (em->fwd_label == l + 1)
    {
        past = 1;
    }
    for (s = em->rt->body; s; s = s->next)
    {
        /* A handler (IRS_SUB_ENTRY with the place of ERRCODE in `e`) does not take the
         * rule away: its entry is reached by the JPL behind a call and by nothing else,
         * and that label never comes through regs_label (emit100_on.inc, on_entry, starts
         * it with nothing known); the label behind it has one way in, the jump round the
         * handler, which on_jump_round makes bring nothing. Every other local subroutine
         * is refused by the back end. */
        /* A routine inside the routine does not take it away either: its entry is reached
         * by calls only, and a label inside it by jumps inside it (EZ4: "IF p = 0 THEN
         * RETURN ENDIF ; p ERRETURN" in the inner routine is LDA ,B -170 ; JAF ; LDX ,B -171
         * ; JMP ,X 1 ; JMP I ,B -171 - p is known in A behind the label). */
        /* The JPL of a value of a FOR over a list (IRS_SUB_CALL) goes to the body's entry
         * only, and comes back to the word behind it: it takes the rule away for no other
         * label (EXE: "IF i = 3 THEN RETURN ENDIF ; y + i =: y" in such a body is LDA ,B
         * -167 ; SAT 3 ; SKP DA EQL ST ; JMP ; LDX ,B -171 ; JMP ,X 1 ; ADD I y - i known
         * in A behind the label). The body's entry (IRS_SUB_ENTRY with no routine) is
         * reached by those JPLs only, and its end JMP I ,B d comes back behind one of them,
         * never to a label: it takes the rule away for its own label only. */
        if ((s->kind == IRS_SUB_ENTRY && s->e == NULL && sub_routine_of(em, em->rt, s) == NULL &&
             s->label == l) ||
            (s->kind == IRS_SUB_CALL && s->label == l) ||
            s->kind == IRS_FATAL)
        {
            return 0;
        }
        if (s->kind == IRS_LABEL && s->label == l)
        {
            past = 1;
        }
        else if (past && s->label == l &&
                 (s->kind == IRS_JUMP || s->kind == IRS_JUMP_IF || s->kind == IRS_JUMP_UNLESS ||
                  s->kind == IRS_LOOP_UP || s->kind == IRS_LOOP_DOWN))
        {
            return 0;
        }
    }
    return past;
}

/*
 * RULE: at a label A is known to hold v only if it holds v on EVERY way to the label -
 * every jump to it and the code in front of it. T is forgotten at every label.
 *
 * WHY, with the evidence (BR 1.7):
 *   - "IF a < b THEN 5 =: d ELSE 6 =: d ENDIF ; d + 1 =: c" ends ... STA d, JMP, SAA 6,
 *     STA d, AAA 1 (RG03 610-616): both ways leave d in A, and it is used.
 *   - "1 =: d ; IF d < b THEN 2 =: d ENDIF ; d + 1 =: c": AAA 1 again (RG08 505-515).
 *   - "IF a < b THEN 5 =: d ELSE 6 =: c ENDIF ; d + 1 =: c" loads d (RG08 532-545).
 *   - the first statement of a loop loads again (RG08 562-564): at the start of a loop
 *     the jump back has not been compiled yet, so nothing can be known.
 *   - "IF c < a THEN 2 =: d ENDIF ; b / a =: c" has LDT I a twice (RG10 561-571) although
 *     both ways leave a in T: T is not carried over a label.
 *
 * LIMIT: this is only right while every jump to the label went through jump(). A label
 * some later statement jumps to is given up (label_only_from_before), and pool_check
 * refuses the routine if a jump to a label was made by another path. Not measured: a
 * label of a GO statement; it is handled by the same rule, which is right for what the
 * program computes whatever the real compiler does there.
 */
static void regs_label(emitter *em, int l)
{
    const ir_var *a = NULL;
    int seen;
    int reached = 1;
    int x = 0;
    if (!regs_labels(em, l))
    {
        return;
    }
    seen = em->lab_n[l];
    if (label_only_from_before(em, l))
    {
        if (em->dead)
        {
            a = seen ? em->lab_a[l] : NULL;
            x = seen ? em->lab_x[l] : 0;
            reached = seen > 0;
        }
        else
        {
            a = seen == 0 || em->lab_a[l] == em->a_var ? em->a_var : NULL;
            x = em->x_before && (seen == 0 || em->lab_x[l]);
        }
        em->lab_n[l] = -1 - seen; /* joined here: pool_check counts the jumps */
    }
    em->dead = !reached;
    em->a_var = a;
    em->t_var = NULL;
    em->x_frees = x;  /* regs_x: X is joined like A */
    em->z_var = NULL; /* regs_z: Z is not carried over a label */
}

/* The code after an unconditional jump is reached only through a label. */
static void regs_dead(emitter *em)
{
    em->dead = 1;
    em->a_var = em->t_var = em->z_var = NULL;
    em->x_frees = 0;
}

/* ======================================================================================
 * 2. THE LISTS OF ADDRESS WORDS (BR 2)
 * ======================================================================================
 *
 * WHAT THE REAL COMPILER DOES, as far as it was measured. It builds a routine with every
 * address counted, and while it does so it keeps a list of the words that instructions
 * need nearby (an instruction reaches 127 words forward and 128 back). Afterwards it
 * shortens the code in two ways without moving anything else: a comparison with 0 whose
 * jump is short becomes one instruction (JAP, JAN, JAZ, JAF), and a word kept for a jump
 * that turned out short is taken away. So the places where it wrote its lists are the
 * places that were right BEFORE the shortening. That is why this file lays a routine out
 * twice: pool_first with the first addresses and all the decisions, pool_last with the
 * addresses that are written.
 *
 * The rules of the first pass:
 *   P1  a word joins the list when the first instruction that needs it is made. A
 *       constant, a constant pair and a text each get a word of their own every time
 *       (PL01 672, 675: the constant 300 twice); the address of a data-element is one
 *       word for all its users.
 *   P2  an instruction uses a word already written if that is at most 127 words back
 *       (N100A 1072: -127; 1075: 128 back, not used).
 *   P3  a CALL (JPL I) puts its word on the list even when it uses an older one behind
 *       it, and at the list such a word is written only if an instruction before it
 *       needs it; that instruction is moved to the newest word it can reach (N100A 715,
 *       1075, 1106, 1205; N100D 716: not written; BE06 764: counts as the oldest though
 *       it is not written).
 *   P4  a jump forward puts a word for its target on the list. If the target comes before
 *       the list is written the word is never written, but it keeps its place as the
 *       oldest (N100D 1123 -> the list at 1317), and a list with nothing to write is
 *       still its jump, JMP * 1 (PF01 1071). If the list is written first, the word
 *       is written; when the target then comes within 127 words the jump is short and
 *       the word is taken away (N100B 652; PJ120 663), else the jump goes through it
 *       (N100D 1267, PT6, PZ1).
 *   P5  before every instruction: if the instruction is 124 words or more past the place
 *       where the OLDEST word of the list was put on it, the list is written there, with
 *       a jump round it (N100A 666, 1104; PL01 667; PD01 1067; PX1 1070). A skip and its
 *       jump, and a call and the call of the error exit behind it, are not parted: in
 *       front of those the limit is 122 (N100B 664, N100D 1314 and 2005, BE05 1141,
 *       PS121, PS123, PJ122, PD01 665).
 *   P6  a label belongs to the instruction behind it: a list written there stands in
 *       front of the label (PJ120 666-674).
 *   P7  the end of the routine is measured like an instruction (pool_first, at its end;
 *       RL06 1023-1046).
 *   P4b a jump forward to a label whose word was written in an earlier list uses that word
 *       while it is in reach (the chat client, real object at 5427, 5445, 5463; round
 *       eleven, byte-rules.md 6.1).
 *   P3b the word of a far jump back, the call of a handler ("JPL handler"), follows P3: a
 *       call that reaches an older word of the label needs none, the new word is written
 *       only if an instruction in front of it needs it, and that instruction moves to the
 *       newest word in reach (real object at 62241 to 62432; byte-rules.md 6.2).
 */

/*
 * regs_x - RULE: X is known to hold FREES after "LDX ,B -176" (or "COPY SA DX" with A
 * known to hold FREES) until a call, a store into FREES, a load of X, or anything that is
 * not on the list keeps_x of regs_insn / the list in regs_ref. At a label it is joined
 * like A: known only if it is known on every way to the label.
 *
 * WHY (BR 1.12): the real compiler writes the arguments of a call through X and loads X
 * only when it does not hold FREES already, from one statement to the next:
 *   - "rw(g) ; v(3)" is JPL ; JPL ; LDX ,B -176 ; LDA ,X 6 ; STA I g ; SAA 3 ; STA ,X 6
 *     (RX01 row 1): the copy-back loaded X, the next call uses it.
 *   - the same with "5 =: h" or "k / g =: h" in between (RX01 rows 2, 5), and with an
 *     OUTPUT behind it: SAA 1 ; STA ,X 6 (BE02 617-620).
 *   - "rw(g) ; IF g > 0 THEN 1 =: h ENDIF ; v(3)": no LDX behind the label; with "v(1)"
 *     in the THEN part there is one (RX01 rows 3, 4): joined at the label.
 *   - the first statement of a loop loads X again (RX02: DO ... v(x)).
 *   - behind "COPY SX DA ; AAA 7 ; STA ,B -176" X is loaded again (N100E 1533-1537):
 *     FREES changed.
 *
 * LIMIT: x_frees may only be 1 while X really holds the value of the word B-176; a store
 * through X does not change X or that word (the new stack element starts where FREES
 * points, outside this routine's own). Code written by a path that does not go through
 * insn / ref / jump / label forgets (new_item).
 *
 * regs_z - RULE: "STZ v" leaves v known to be the data-element last set to 0. A value
 * that is exactly that data-element is then stored with STZ, as a plain store and as an
 * argument; nothing else uses it.
 *
 * WHY (BR 1.11): "0 =: a ; a =: b" is STZ I a ; STZ I b; "0 =: a ; a =: b ; b =: c" three
 * STZ; "0 =: a ; 0 =: b ; a =: c" loads a (one data-element, the last); "0 =: a ; 5 =: b ;
 * a =: c" is STZ c (kept over SAA and STA of another); "0 =: a ; v(a)" is LDX ; STZ ,X 6;
 * behind a label it is forgotten ("0 =: a ; IF d > 0 THEN 1 =: c ENDIF ; a =: b" loads
 * a); "0 =: a ; d + a" and "IF a = 0" load a (all RZ01); a local the same (RL06).
 *
 * LIMIT: z_var is given up at a store into the data-element, a call, a label, a store
 * through X and everything not listed - so the data-element is 0 whenever z_var names it.
 */

/* The first pass counts in addresses of its own. */
enum
{
    K_ONE,
    K_VAR,
    K_CALL,
    K_JUMP,
    K_BACK
};

#define POOL_LIMIT 124 /* P5 */
#define POOL_GROUP 2   /* P5: a skip and its jump, a call and its error exit */

static int entry_words(const emitter *em, const entry *en);
static item *new_item(emitter *em, item_kind kind); /* emit100.c */

static int ref_kind(const emitter *em, const item *it)
{
    const char *t = em->contents[it->n].text[0];
    if ((starts(it->op, "jpl") && !it->asm_data) || it->asm_call)
    {
        return K_CALL;
    }
    if (em->contents[it->n].bound_of != NULL || em->contents[it->n].cname != NULL)
    {
        return K_VAR; /* the highest index of an array: one word for all
                                           its uses (bound_word in emit100.c; probe PW1) */
    }
    if (em->contents[it->n].words == 1 && !(t[0] >= '0' && t[0] <= '9') && t[0] != '-')
    {
        return K_VAR; /* the address of something: one word for all */
    }
    return K_ONE; /* a number: a word of its own every time */
}

static int new_entry(emitter *em, int kind, int content_index, int lab, int64_t at, int user)
{
    entry *en;
    entry *bigger =
        (entry *)grow(em, em->entries, &em->capentries, em->nentries + 1, sizeof *em->entries);
    if (bigger == NULL)
    {
        return 0; /* out of memory: the unit is refused; entry 0 is reserved memory */
    }
    em->entries = bigger;
    en = &em->entries[em->nentries];
    memset(en, 0, sizeof *en);
    en->kind = kind;
    en->content = content_index;
    en->label = lab;
    en->created = at;
    en->user = user;
    en->after_item = -2; /* not in a list yet */
    en->skip_label = -1;
    return (int)em->nentries++;
}

static int pk_is_skip(const char *op); /* emit100_packed.inc */

/* P5: is line i the first of two that may not be parted? */
static int pool_group(const emitter *em, size_t i)
{
    const item *it = &em->items[i];
    const item *next;
    size_t j = i + 1;
    while (j < em->nitems && em->items[j].kind == IT_BREAK)
    {
        j++;
    }
    if (j >= em->nitems)
    {
        return 0;
    }
    next = &em->items[j];
    if (it->kind == IT_INSN && starts(it->op, "skp") && next->kind == IT_JUMP)
    {
        return 1;
    }
    /* A skip and the one instruction behind it that is no jump are a pair too: "SKP DA EQL ;
     * BSET BCM 170 DA" of -p.x (tests/oracle100 R8N16, real object 713) has the list in
     * front of the SKP at t = 122 (oldest word used at 521). */
    if (it->kind == IT_INSN && starts(it->op, "skp") && next->kind == IT_INSN)
    {
        return 1;
    }
    if (it->kind == IT_INSN && pk_is_skip(it->op) && next->kind == IT_JUMP)
    {
        return 1; /* BSKP, the skip on one bit: emit100_packed.inc */
    }
    /* a call and the call of the error exit behind it. The call of 5ERET itself with
     * another call behind it is no such pair: "JPL I (5UTI4 ; JPL I (5ERET ; JPL I (5QUIT"
     * at t = 121, 122, 123 has no list in front of any of the three (RL06 1023-1025;
     * BR 2.5), where a pair starting at the 5ERET would have had one at 122. */
    /* With a handler in force the word behind the call is "JPL handler" (item.errw;
     * emit100_on.inc, error_exit): it is the second word of the pair like JPL I (5ERET,
     * and never the first of one. Not measured at the edge of a list (no probe has a
     * call under a handler 122 words past the oldest word); it is one mechanism in the
     * real compiler - the word behind the call - so it is taken to be the same. */
    if (((it->kind == IT_REF && starts(it->op, "jpl") &&
          strcmp(em->contents[it->n].text[0], "_5ERET") != 0) ||
         (it->kind == IT_JUMP && it->call && !it->errw)) &&
        ((next->kind == IT_REF && starts(next->op, "jpl") &&
          strcmp(em->contents[next->n].text[0], "_5ERET") == 0) ||
         (next->kind == IT_JUMP && next->call && next->errw)))
    {
        return 1;
    }
    return 0;
}

typedef struct
{
    int64_t lc;      /* the address of the next line, first pass */
    size_t first;    /* entries[first..] are on the list */
    int64_t *label1; /* first-pass address of every label */
    char *defined;
    char *here;  /* the label stands at the place where a list is being
                                   written (pool_write, P4) */
    int64_t ghosts; /* the words of calls left out of the lists so far (P3):
                                   in the first count each still takes a place (P2) */
    /* P8: the words that are already known to be taken away again, as first-pass addresses
     * (pool_note_removed): the skip in front of a jump on A that turned out short, and a
     * word of a jump that turned out short. */
    int64_t *removed;
    size_t nremoved;
    size_t capremoved;
    int oom; /* 1: memory ran short while this pass ran; pool_first refuses the unit */
} pass1;

/* P8: a word at first-pass address `at` is taken away. */
static void pool_note_removed(pass1 *p, int64_t at)
{
    if (p->nremoved == p->capremoved)
    {
        size_t newcap = p->capremoved ? 2 * p->capremoved : 64;
        int64_t *bigger = (int64_t *)realloc(p->removed, newcap * sizeof *p->removed);
        if (bigger == NULL)
        {
            p->oom = 1;
            return;
        }
        p->removed = bigger;
        p->capremoved = newcap;
    }
    p->removed[p->nremoved++] = at;
}

/* P8: first-pass address x as it is when the words taken away so far are gone. */
static int64_t pool_compact(const pass1 *p, int64_t x)
{
    size_t k;
    int64_t n = 0;
    for (k = 0; k < p->nremoved; k++)
    {
        if (p->removed[k] < x)
        {
            n++;
        }
    }
    return x - n;
}

/* P8: the jump item `jp` is short: the skip in front of a jump on A goes (pool_shorten),
 * counted now, when the jump is known to be short. */
static void pool_note_short(emitter *em, pass1 *p, const item *jp)
{
    size_t i = (size_t)(jp - em->items);
    if (jp->jax[0] && !jp->on_a && i > 0 && em->items[i - 1].kind == IT_INSN &&
        starts(em->items[i - 1].op, "skp"))
    {
        pool_note_removed(p, em->items[i - 1].addr1);
    }
}

/* P3, P4, P5: the list is written in front of line `before` (-1: at the end of the
 * routine, where no jump round it is needed). */
static void pool_write(emitter *em, pass1 *p, int before)
{
    size_t k;
    size_t j;
    int64_t at = p->lc + (before >= 0 ? 1 : 0);
    int any = 0;

    for (k = p->first; k < em->nentries; k++)
    {
        entry *en = &em->entries[k];
        int write = 1;
        if (en->kind == K_JUMP)
        {
            write = !p->defined[en->label] && /* P4: the target is not there yet */
                    !p->here[en->label] &&    /* nor at this very place */
                    !en->ghost;               /* P4b: not for a jump that has an older word */
        }
        else if (en->kind == K_CALL)
        {
            write = 0; /* P3: only for an instruction in reach */
            for (j = 0; j < em->nitems; j++)
            {
                item *it = &em->items[j];
                /* P8: "in reach" is counted in the addresses as they are when the words
                 * already known to be taken away are gone, not in the first ones */
                int64_t way =
                    it->kind == IT_REF ? pool_compact(p, at) - pool_compact(p, it->addr1) : 0;
                /* a call that reaches an older word of the same address needs no new one */
                int old_ok = it->kind == IT_REF && it->older &&
                             pool_compact(p, it->addr1) -
                                     pool_compact(p, em->entries[it->older - 1].addr1) <=
                                 REACH;
                if (it->kind == IT_REF && it->forward && it->placed && it->n == en->content &&
                    (starts(it->op, "jpl") || it->asm_call) && way <= REACH && !old_ok)
                {
                    write = 1;
                    it->entry = (int)k; /* moved to the newest word in reach */
                }
            }
        }
        else if (en->kind == K_BACK)
        {
            /* P3 for the word of a far jump back: it is written if an instruction needs
             * it - one that has no older word of this label in reach, counted as for a
             * call - and that instruction is moved to the newest word in reach. */
            write = 0;
            for (j = 0; j < em->nitems; j++)
            {
                item *it = &em->items[j];
                int64_t way;
                int64_t old_ok;
                if (it->kind != IT_JUMP || !it->is_long || !it->placed || it->n != en->label ||
                    it->entry < 0 || em->entries[it->entry].kind != K_BACK)
                {
                    continue;
                }
                if (!it->call)
                { /* a plain jump back: its own word */
                    if (it->entry == (int)k)
                    {
                        write = 1;
                    }
                    continue;
                }
                way = pool_compact(p, at) - pool_compact(p, it->addr1);
                old_ok = it->older && pool_compact(p, it->addr1) -
                                              pool_compact(p, em->entries[it->older - 1].addr1) <=
                                          REACH;
                if (way <= REACH && !old_ok)
                {
                    write = 1;
                    it->entry = (int)k;
                }
            }
        }
        en->after_item = before;
        en->skip_label = em->nskips;
        en->written = write;
        if (!write && en->kind == K_CALL)
        {
            p->ghosts++; /* left out, and still a place in the first count */
        }
        if (!write)
        {
            continue;
        }
        en->addr1 = at;
        at += entry_words(em, en);
        any = 1;
        if (en->kind == K_VAR || en->kind == K_CALL)
        {
            em->contents[en->content].placed1 = en->addr1;
            em->contents[en->content].ghosts1 = p->ghosts;
            em->contents[en->content].placed_entry = (int)k + 1;
        }
        else if (en->kind == K_JUMP)
        {
            size_t jx;
            for (jx = 0; jx < em->nitems; jx++) /* every jump that shares the word */
            {
                if (em->items[jx].kind == IT_JUMP && em->items[jx].entry == (int)k)
                {
                    em->items[jx].is_long = 1; /* until the target says otherwise */
                    em->items[jx].entry = (int)k;
                }
            }
            em->items[en->user].is_long = 1;
            em->items[en->user].entry = (int)k;
        }
    }
    p->first = em->nentries;
    if (any)
    {
        p->lc = at;
        em->nskips++;
    }
    else if (before >= 0)
    {
        /* P4: a list with no word to write is still its jump, to the next word: 124001B
         * JMP * 1 (PF01 1071, 124 words after the jump of an IF whose target came long
         * ago) */
        em->items[before].lone = 1 + em->nskips++;
        p->lc++;
    }
}

/* P4, P6: label l stands at the first-pass address p->lc. */
static void pool_label(emitter *em, pass1 *p, int l)
{
    size_t k;
    p->label1[l] = p->lc;
    p->defined[l] = 1;
    for (k = 0; k < em->nentries; k++)
    {
        entry *en = &em->entries[k];
        item *jp;
        if (en->kind != K_JUMP || en->label != l || en->resolved)
        {
            continue;
        }
        en->resolved = 1;
        /* every jump that has the word (P4a: two jumps to one label share it while it is
         * on the list) */
        {
            size_t j;
            int users = 0;
            int shorts = 0;
            for (j = 0; j < em->nitems; j++)
            {
                jp = &em->items[j];
                if (jp->kind != IT_JUMP || jp->entry != (int)k || jp->n != l)
                {
                    continue;
                }
                users++;
                if (k >= p->first)
                { /* still on the list: a short jump */
                    jp->is_long = 0;
                    jp->entry = -1;
                    pool_note_short(em, p, jp); /* P8 */
                    shorts++;
                }
                else if (en->written && p->lc - jp->addr1 <= REACH)
                {
                    jp->is_long = 0; /* short: the word is not needed for it */
                    jp->entry = -1;
                    pool_note_short(em, p, jp);
                    shorts++;
                }
            }
            if (k < p->first && en->written && users > 0 && shorts == users)
            {
                en->dropped = 1;                 /* written, and not needed after all */
                pool_note_removed(p, en->addr1); /* P8 */
            }
        }
    }
}

/*
 * RULE (P5, said exactly): the place a list is measured from is not simply where its
 * oldest word was put on it. Every word on the list has the place it will get in the
 * list - as many words in as the things in front of it take - and what counts is, for
 * each thing on the list, "where it was put on the list, less the words in front of it,
 * less its own words beyond the first". The list is measured from the smallest of those.
 * WHY: a constant pair takes TWO words. With single words alone a thing put on the list
 * later never counts before an older one (one instruction puts at most one on it), so
 * this is "124 words past the oldest" (every probe of byte-rules.md 2). With a pair:
 *     the pair is the oldest: the list comes 123 words past it (tests/oracle100 QP1: LDD
 *       * at 711, the list in front of 1104; LK: LDD * at 1077, the list at 1272);
 *     a single word, then a pair one word later: 123 past the single word (QP3: STZ I w
 *       at 711, LDD * at 712, the list at 1104);
 *     a single constant in the same two places: 124 (QP2, QP4: the list at 1105).
 * It is what a compiler does that keeps the LAST word of everything on its list two
 * words inside the reach of the instruction that needs it.
 * LIMIT: a word that is on the list and is never written (a call that uses an older
 * word, a jump whose target came) counts for the places behind it like one that is
 * written; measured only with pairs, where nothing of that kind stood in front.
 */
static int64_t pool_oldest(const emitter *em, const pass1 *p)
{
    int64_t best = 0;
    int64_t off = 0;
    size_t k;
    for (k = p->first; k < em->nentries; k++)
    {
        int words = entry_words(em, &em->entries[k]);
        int64_t from = em->entries[k].created - off - (words - 1);
        if (k == p->first || from < best)
        {
            best = from;
        }
        off += words;
    }
    return best;
}

/* Sets the first pass up; returns the list of waiting labels, or NULL when out of memory.
 * Split out of pool_first(); the code is unchanged. */
static size_t *pool_first_init(emitter *em, pass1 *p, int64_t start)
{
    size_t c;
    size_t *wait; /* the labels in front of the next instruction (P6) */

    em->nentries = 0;
    em->nskips = 0;
    for (c = 0; c < em->ncontents; c++)
    {
        em->contents[c].placed_entry = 0;
    }
    p->lc = start;
    p->first = 0;
    p->ghosts = 0;
    p->removed = NULL;
    p->nremoved = p->capremoved = 0;
    p->oom = 0;
    p->label1 = (int64_t *)calloc((size_t)em->nlabels + 2u, sizeof *p->label1);
    p->defined = (char *)calloc((size_t)em->nlabels + 2u, 1);
    p->here = (char *)calloc((size_t)em->nlabels + 2u, 1);
    wait = (size_t *)calloc(em->nitems + 1u, sizeof *wait);
    if (p->label1 == NULL || p->defined == NULL || p->here == NULL || wait == NULL)
    {
        refuse(em, "out of memory");
        free(p->label1);
        free(p->defined);
        free(p->here);
        free(wait);
        return NULL;
    }
    return wait;
}

/* Clears what the first pass sets in every line.
 * Split out of pool_first(); the code is unchanged. */
static void pool_items_reset(emitter *em)
{
    size_t i;

    for (i = 0; i < em->nitems; i++)
    {
        em->items[i].entry = -1;
        em->items[i].is_long = 0;
        em->items[i].forward = 0;
        em->items[i].placed = 0;
        em->items[i].gone = 0;
        em->items[i].lone = 0;
        em->items[i].older = 0;
    }
}

/* P5: writes a list in front of a line that is too far from the oldest word.
 * Split out of pool_first(); the code is unchanged. */
static void pool_first_limit(emitter *em, pass1 *p, const size_t *wait, size_t nwait,
                         const item *it, size_t i)
{
    size_t k;

    /* RULE: in front of the first skip (or jump on A) of a relation between 32-bit
     * values the limit is 119: five words less than 124, whatever the relation and
     * however many words its skips and jumps are (three to five).
     * WHY: probes with that first word 117 to 123 words past the call of 5INIT, the
     * oldest thing on the list: at 118 no list is written there, at 119 the list
     * stands in front of it - "a4 < b4" (tests/oracle100 QA118, QA119), "a4 = b4"
     * (QB118, QB119), "a4 >< b4" (QC118, QC119), "a4 >= b4" (QG118, QG119), "a4 <
     * 0" (QD118, QD119), "a4 = 0" (QE118, QE119), "a4 >< 0" (QF118, QF120). The
     * loads in front of the skips are measured like any instruction (QA122: LDD I
     * at 121 has no list in front of it, the skip at 122 has).
     * The same field gives the copy loop of a REAL8 its limit of 120 (four words;
     * emit100_real8.inc, r8_copy_loop; tests/oracle100 R8N20 to R8N24).
     * LIMIT: item.ahead is set by long_cond_jump (emit100_long.inc) and by r8_copy_loop,
     * nothing else. Five is the longest of these sequences; that the three-word one has
     * the same limit says the real compiler asks for the room of the longest. */
    if (p->first < em->nentries &&
        p->lc - pool_oldest(em, p) >= POOL_LIMIT - (it->ahead           ? it->ahead
                                                    : pool_group(em, i) ? POOL_GROUP
                                                                        : 0))
    {
        for (k = 0; k < nwait; k++)
        {
            p->here[em->items[wait[k]].n] = 1;
        }
        pool_write(em, p, (int)(nwait ? wait[0] : i));
        for (k = 0; k < nwait; k++)
        {
            p->here[em->items[wait[k]].n] = 0;
        }
    }
}

/* A line that uses a word of the list (P1, P2, P3, P8).
 * Split out of pool_first(); the code is unchanged. */
static void pool_first_ref(emitter *em, pass1 *p, item *it, size_t i)
{
    size_t k;

    int kind = ref_kind(em, it);
    content *co = &em->contents[it->n];
    int pend = -1;
    if (kind != K_ONE)
    {
        for (k = p->first; k < em->nentries; k++)
        {
            if (em->entries[k].kind == kind && em->entries[k].content == it->n)
            {
                pend = (int)k;
            }
        }
    }
    if (kind == K_ONE || (kind == K_CALL && pend < 0))
    {
        pend = new_entry(em, kind, it->n, -1, p->lc, (int)i); /* P1, P3 */
    }
    /* P2, said exactly (BUGS.md nd100 D11, closed): the distance to a word that
     * is written is counted in the FIRST addresses, and in those a word of a call
     * that was left out of a list (P3) still takes its place - so every such
     * word between the old word and the instruction makes the way one longer.
     * When it is more than 127 the address gets a NEW word on the list; which of
     * the two the instruction then takes is settled by pool_aim.
     * WHY: "LDA I r" 127 words behind the word with the address of r takes that
     * word (LDA I * -177) and the next list has a second word for r, which the
     * next "STA I r" takes (tests/oracle100 EL6, listing 1637, 2036, 2060, 2065;
     * no other instruction could have put it on that list). The list at 1637 is
     * r, then the words of the two calls of an OUTPUT that used older words and
     * were left out, then i: 127 + 2 in the first count. In N100A the same
     * instruction 127 words behind its word puts no second word on the list
     * (1072; the list at 1105): the list its word stands in is the first of the
     * program, with every word written. */
    /* P8: whether a CALL needs a word of its own is not settled when it is made but
     * when the list is written (pool_write): then it is counted in the addresses
     * as they are with the words already known to be taken away gone, and a call
     * that reaches an older word of the same routine needs none. "JPL I (5ERET"
     * 126 words behind its word as written, 128 in the first count, takes the
     * old word and no new one stands in the list (the chat server, real object at
     * 32037; "JPL I" 127 behind in the routine behind it, at 40162; BUGS.md nd100
     * D36). Not measured for the address of a data-element (K_VAR), which keeps
     * the first count and pool_aim. */
    if (kind == K_VAR && co->placed_entry &&
        (p->lc + p->ghosts - co->ghosts1) - co->placed1 <= REACH)
    {
        it->entry = co->placed_entry - 1; /* P2 */
    }
    else
    {
        if ((kind == K_VAR || kind == K_CALL) && co->placed_entry)
        {
            it->older = co->placed_entry;
        }
        if (pend < 0)
        {
            pend = new_entry(em, kind, it->n, -1, p->lc, (int)i); /* P1 */
        }
        it->entry = pend;
        it->forward = 1;
    }
}

/* A jump to a label that is not defined yet (P4).
 * Split out of pool_first(); the code is unchanged. */
static void pool_first_jump_forward(emitter *em, pass1 *p, item *it, size_t i)
{
    size_t k;

    /* P4a: a second jump to a label whose word is on the list and not yet
     * written uses that word (the chat server, real object at 42634 and 42637:
     * "JMP I" and "JMP I" through ONE word). For a word that has been written
     * already see P4b below. */
    int pend = -1;
    int ghost = -1;
    for (k = p->first; k < em->nentries; k++)
    {
        if (em->entries[k].kind == K_JUMP && em->entries[k].label == it->n)
        {
            if (em->entries[k].ghost)
            {
                ghost = (int)k;
            }
            else
            {
                pend = (int)k;
            }
        }
    }
    /* P4b: a second jump to a label whose word was WRITTEN in an earlier list
     * uses that word while it is in reach, and no new word is made (the chat
     * client, real object at 5427, 5445 and 5463: the ends of the INCASE groups
     * of showStatus jump to the end of the routine through the word of the
     * list at 5265, 126 words back; nine jumps share it, the list in front of
     * the first of them wrote it). The reach is counted in the first addresses
     * like P2. LIMIT: not measured where the word is exactly 127 or 128 words
     * back, nor where the label came in between (then it is a short jump).
     * ROUND TWELVE (tests/oracle100 EA00 to EA19, D43 item 1): the reach is
     * 127 words in the first count and 128 is not reached (EA09: JMP I * -177,
     * EA10: a new word), and the jump that uses the older word still puts a
     * word of its own on the list: the list behind it stands 124 words past
     * THAT jump (EA09: the last list 124 after the jump), the word is not
     * written (a "ghost", as the word of a call that uses an older one, P3).
     * LIMIT: a later jump to the same label whose older word is out of reach
     * takes the ghost of the list and the ghost is then written; not measured
     * (it needs two jumps of one label 128 apart on one list). */
    if (pend < 0)
    {
        for (k = 0; k < p->first; k++)
        {
            if (em->entries[k].kind == K_JUMP && em->entries[k].label == it->n &&
                em->entries[k].written && p->lc - em->entries[k].addr1 <= REACH)
            {
                pend = (int)k;
            }
        }
    }
    if (pend >= 0 && (size_t)pend < p->first)
    {
        it->is_long = 1;
        if (ghost < 0)
        {
            ghost = new_entry(em, K_JUMP, -1, it->n, p->lc, (int)i);
            em->entries[ghost].ghost = 1;
        }
        it->entry = pend;
    }
    else if (pend < 0 && ghost >= 0)
    {
        em->entries[ghost].ghost = 0; /* needed after all: written */
        it->entry = ghost;
    }
    else
    {
        it->entry =
            pend >= 0 ? pend : new_entry(em, K_JUMP, -1, it->n, p->lc, (int)i); /* P4 */
    }
}

/* RULE: a call back that is short (JPL to the handler of an ON ... ENDON, in reach) puts
 * the word of its target on the list all the same, as a far call does; the word is
 * written only if a later far call to the same target needs it (pool_write, P3), and that
 * call then uses this word.
 * WHY: tests/oracle100 BKR3: the first OUTPUT's call of the handler is "JPL *-..." (short),
 * the second one, 129 words back when the words taken away are gone, goes through a word,
 * and the real PLANC-100 F writes that word in the list in front of the word of the
 * variable the stores between the two calls use (the word was put on the list at the first
 * call). BKR0 to BKR2: two short calls, no word written, the lists unchanged.
 * LIMIT: measured for the calls of a handler; a jump back that is not a call is left as it
 * was. */
static void pool_first_call_back_short(emitter *em, pass1 *p, const item *it, size_t i)
{
    size_t k;
    if (!it->call)
    {
        return;
    }
    for (k = p->first; k < em->nentries; k++)
    {
        if (em->entries[k].kind == K_BACK && em->entries[k].label == it->n)
        {
            return; /* already on the list */
        }
    }
    (void)new_entry(em, K_BACK, -1, it->n, p->lc, (int)i);
}

/* A jump back that is too long.
 * Split out of pool_first(); the code is unchanged. */
static void pool_first_jump_far_back(emitter *em, pass1 *p, item *it, size_t i)
{
    size_t k;

    /* a jump back that is too long goes through a word with the address of
     * its target (N100D 2343); two such jumps to one target share the word
     * while it is on the list */
    int pend = -1;
    for (k = p->first; k < em->nentries; k++)
    {
        if (em->entries[k].kind == K_BACK && em->entries[k].label == it->n)
        {
            pend = (int)k;
        }
    }
    /* P3 for a far jump back (a call of the handler, "JPL handler"): the word
     * written in an earlier list for the same label is remembered (item.older)
     * and used in the end if it is in reach (pool_aim); a new word is put on
     * this list all the same and is written only if an instruction before it
     * needs it (pool_write). */
    for (k = 0; k < p->first && it->call; k++)
    {
        if (em->entries[k].kind == K_BACK && em->entries[k].label == it->n &&
            em->entries[k].written)
        {
            it->older = (int)k + 1;
        }
    }
    if (pend < 0)
    {
        pend = new_entry(em, K_BACK, -1, it->n, p->lc, (int)i);
    }
    it->entry = pend;
    it->is_long = 1;
}

/* P7 and the end of the first pass.
 * Split out of pool_first(); the code is unchanged. */
static void pool_first_end(emitter *em, pass1 *p, size_t *wait, size_t nwait)
{
    size_t k;

    for (k = 0; k < nwait; k++)
    {
        pool_label(em, p, em->items[wait[k]].n);
    }
    /* P7: the end of the routine is measured like an instruction. If it is 124 words or
     * more past the oldest thing on the list, the last list has a jump round it like a
     * list in the middle, though nothing but the texts follows.
     * WHY: RL06 1023-1046: "JPL I (5UTI4 ; JPL I (5ERET ; JPL I (5QUIT" stand 121, 122
     * and 123 words past the oldest, and behind them comes JMP * 21, the list of 16 words
     * with (5QUIT as its last, and the end. With the end at 123 or less there is no jump
     * (every other probe).
     * LIMIT: measured at the end of a main program; the end of a routine is taken to be
     * the same (one mechanism). */
    if (p->first < em->nentries && p->lc - pool_oldest(em, p) >= POOL_LIMIT)
    {
        pool_write(em, p, (int)em->nitems - 1);
    }
    pool_write(em, p, -1);
    free(p->removed);
    free(p->label1);
    free(p->defined);
    free(p->here);
    free(wait);
    if (p->oom)
    {
        refuse(em, "out of memory");
    }
}

/* The first pass: every line gets its first address, every instruction its word. */
static void pool_first(emitter *em, int64_t start)
{
    pass1 p;
    size_t i;
    size_t k;
    size_t *wait; /* the labels in front of the next instruction (P6) */
    size_t nwait = 0;

    /* the end of the routine is a place where a list can be written with a jump round
     * it (P7 below): it needs a line to stand in front of */
    if (em->nitems == 0 || em->items[em->nitems - 1].kind != IT_BREAK)
    {
        new_item(em, IT_BREAK);
    }
    wait = pool_first_init(em, &p, start);
    if (wait == NULL)
    {
        return;
    }
    pool_items_reset(em);
    for (i = 0; i < em->nitems; i++)
    {
        item *it = &em->items[i];
        if (it->kind == IT_BREAK)
        {
            continue;
        }
        if (it->kind == IT_LABEL)
        {
            wait[nwait++] = i;
            continue;
        }
        /* P5 */
        pool_first_limit(em, &p, wait, nwait, it, i);
        for (k = 0; k < nwait; k++) /* P6 */
        {
            pool_label(em, &p, em->items[wait[k]].n);
        }
        nwait = 0;
        it->addr1 = p.lc;
        it->placed = 1;
        if (it->kind == IT_REF && it->share)
        {
            /* RULE: the second instruction that uses ONE constant pair takes the word
             * the first one put on the list; no word is made for it.
             * WHY: "a4 + 70000" is LDD I a4 ; LDT * 62 ; RADD ST DD ; RADD ADC DA ; ADD *
             * 56, and the two instructions reach the two words of one pair, 1B 010560B
             * (tests/oracle100 LA, listing 634-640 and 716-717; emit100_long.inc,
             * long_const_add).
             * LIMIT: the line it shares with stands in front of it and is the one that
             * made the word; nothing else sets `share`. */
            it->entry = em->items[it->share - 1].entry;
            it->forward = 1;
        }
        else if (it->kind == IT_REF)
        {
            pool_first_ref(em, &p, it, i);
        }
        else if (it->kind == IT_JUMP && it->near)
        {
            /* RULE: the jump inside a relation between 32-bit values (to the instruction
             * behind the relation's last jump) puts NO word on the list.
             * WHY: with a word kept for it as for any jump forward (P4), that word was
             * the oldest thing on the list behind the first relation after a list, and
             * the next list came too early (tests/oracle100 LG: with a word kept for
             * every such jump its third list stood two words in front of where the real
             * one stands, listing 1535; without, all its lists are the real ones).
             * LIMIT: only the jumps long_cond_jump marks; their target is three words
             * on, or one list further. */
        }
        else if (it->kind == IT_JUMP)
        {
            if (!p.defined[it->n])
            {
                pool_first_jump_forward(em, &p, it, i);
            }
            /* P8 for a jump back: the reach is counted in the addresses as they are when
             * the words already known to be taken away are gone (pool_compact), as for a
             * word of a list. WHY: the chat client CHAT (ndchat 1f7d9ff, real PLANC-100 F
             * object at 62724): "JPL *-177" to the routine at 62525, 135 words back in the
             * first count and 128 when the 7 words taken away in between are gone; a
             * JPL I through a word was ours. Probes BKR0 to BKR3 (tests/oracle100): the
             * second call of the handler 128 words back in that count is short (BKR2),
             * 129 goes through a word (BKR3). */
            else if (pool_compact(&p, p.label1[it->n]) - pool_compact(&p, p.lc) >= -128)
            {
                pool_note_short(em, &p, it); /* P8: a jump back that is short */
                pool_first_call_back_short(em, &p, it, i);
            }
            else
            {
                pool_first_jump_far_back(em, &p, it, i);
            }
        }
        p.lc++;
    }
    pool_first_end(em, &p, wait, nwait);
}

/*
 * RULE: a comparison with 0 whose jump is short is one instruction, a jump on A.
 *
 * WHY: the real compiler writes "SKP <relation with 0> ; JMP" when the jump is long
 * (PZ1 504: SKP DA LST ; JMP I) and JAP, JAN, JAZ or JAF when it is short (N100B
 * 1153-1215), and the places of its lists are those of the two-word form (PJ120..123,
 * N100D 1102 - BR 2.5). So the two words are made first and one is taken away here.
 * There is no jump on A for "greater than 0" and "0 or less": those stay SKP + JMP
 * (N100B 1157, 1204).
 *
 * LIMIT: only for a jump that is short in the first pass; the line in front of the jump
 * must be the skip that was made with it.
 */
static void pool_shorten(emitter *em)
{
    size_t i;
    for (i = 1; i < em->nitems; i++)
    {
        item *it = &em->items[i];
        /* not a jump on A that was written as one from the start (item.on_a: a 32-bit
         * value compared with 0, emit100_long.inc) - the line in front of it is not its */
        if (it->kind == IT_JUMP && it->jax[0] && !it->is_long && !it->on_a &&
            em->items[i - 1].kind == IT_INSN && starts(em->items[i - 1].op, "skp"))
        {
            em->items[i - 1].gone = 1;
        }
    }
}

/* The second pass: the addresses that are written. Lists stand where the first pass put
 * them; the words taken away since are left out. */
static void pool_last(emitter *em, int64_t start)
{
    size_t i;
    size_t k;
    int64_t addr = start;
    int before;

    for (k = 0; k < em->nentries; k++)
    {
        em->entries[k].addr = 0;
    }
    for (i = 0; i <= em->nitems; i++)
    {
        int64_t first = -1;
        int wrote = 0;
        int kept = 0;
        before = i < em->nitems ? (int)i : -1;
        for (k = 0; k < em->nentries; k++)
        {
            entry *en = &em->entries[k];
            if (en->after_item != before || !en->written)
            {
                continue;
            }
            wrote = 1;
            if (en->dropped)
            {
                continue;
            }
            if (!kept && before >= 0)
            {
                addr++; /* the jump round the list */
            }
            kept = 1;
            if (first < 0)
            {
                first = addr;
            }
            en->addr = addr;
            addr += entry_words(em, en);
        }
        /* A list that held nothing but the word of a jump that turned out short is its
         * jump alone, JMP * 1, like the list with nothing to write of P4.
         * WHY: PE1 663-1062: SKP ; JMP * 176 at 664, 124 words on JMP * 1 at 1060, one
         * more instruction, and the target at 1062 - the word of the jump stood between
         * 1060 and 1061 in the first count and was taken away. */
        if (wrote && !kept && before >= 0)
        {
            for (k = 0; k < em->nentries; k++)
            {
                if (em->entries[k].after_item == before && em->entries[k].written)
                {
                    em->items[i].lone = 1 + em->entries[k].skip_label;
                }
            }
        }
        if (i == em->nitems)
        {
            break;
        }
        if (em->items[i].lone)
        {
            addr++; /* the jump of a list with no word */
        }
        em->items[i].addr = addr;
        if (em->items[i].kind == IT_LABEL)
        {
            em->label_addr[em->items[i].n] = addr;
        }
        else if (em->items[i].kind != IT_BREAK && !em->items[i].gone)
        {
            addr++;
        }
    }
}

/*
 * RULE (BUGS.md nd100 D11, closed): an instruction that put a new word on the list,
 * because the word with the same address behind it was too far when the routine was
 * first counted, takes the OLD word after all if that is at most 127 words back in the
 * addresses that are written. The new word stays in its list, used or not.
 * WHY: the real compiler decides what goes on a list with the first addresses and aims
 * its instructions with the last ones (the head of this section):
 *     "c < 3 =: p" is STA I * -172, the word 122 back; nine jumps on A that became one
 *       word each stand between, and the list behind the instruction has a second word
 *       for p that nothing uses (tests/oracle100 DB3, listing 671, 1063, 1102);
 *     LDT * -176 in the chat source CHATARR, 126 back, with the second word 27 words
 *       on (its real object, listing 2623);
 *     LDA I * -177 with the second word used by the next store (EL6 2036; pool_first).
 * LIMIT: only the address of a data-element, a routine or a text of the module (K_VAR);
 * the word of a call has its own rule (P3). 128 back is not taken (N100A 1075).
 */
static void pool_aim(emitter *em)
{
    size_t i;
    for (i = 0; i < em->nitems; i++)
    {
        item *it = &em->items[i];
        const entry *old;
        if (!((it->kind == IT_REF && !it->share) ||
              (it->kind == IT_JUMP && it->call && it->is_long)) ||
            !it->older)
        {
            continue;
        }
        old = &em->entries[it->older - 1];
        if (old->written && !old->dropped && old->addr != 0 && old->addr < it->addr &&
            it->addr - old->addr <= REACH)
        {
            it->entry = it->older - 1;
        }
    }
}

/* Every displacement is checked on the addresses that are written, and every label the
 * register memory was joined at (regs_label) must have had all its jumps seen. Nothing
 * out of reach is ever written: the unit is refused. */
static void pool_check(emitter *em)
{
    size_t i;
    size_t k;
    for (i = 0; i < em->nitems && !em->why; i++)
    {
        const item *it = &em->items[i];
        int64_t d = 0;
        if (it->kind == IT_REF || (it->kind == IT_JUMP && it->is_long))
        {
            if (it->entry < 0 || !em->entries[it->entry].written || em->entries[it->entry].dropped)
            {
                refuse(em, "an instruction whose address word was not written (a fault of "
                           "the ND-100 back end)");
                return;
            }
            d = em->entries[it->entry].addr - it->addr;
            if (it->kind == IT_REF)
            {
                d += it->half; /* the second word of a pair (emit100_long.inc) */
            }
        }
        else if (it->kind == IT_JUMP)
        {
            d = em->label_addr[it->n] - it->addr;
        }
        if (d < -128 || d > REACH)
        {
            refuse(em, "a statement so long that its address words are out of the "
                       "reach of its instructions (127 words)");
        }
    }
    for (k = 0; k < em->caplabs && !em->why; k++)
    {
        if (em->lab_n[k] < 0)
        {
            int jumps = 0;
            int label_at = -1;
            for (i = 0; i < em->nitems; i++)
            {
                const item *it = &em->items[i];
                if (it->kind == IT_LABEL && it->n == (int)k)
                {
                    label_at = (int)i;
                }
                else if (it->kind == IT_JUMP && !it->call && it->n == (int)k)
                {
                    if (label_at >= 0)
                    {
                        jumps = -1000000; /* a jump back to it */
                    }
                    jumps++;
                }
            }
            if (jumps < 0 || jumps > -1 - em->lab_n[k])
            {
                refuse(em, "a label that is reached by a jump the register memory did not "
                           "see (a fault of the ND-100 back end)");
            }
        }
    }
}

static void pool_print(emitter *em, int before)
{
    size_t k;
    int skip = -1;
    if (before >= 0 && em->items[before].lone)
    {
        skip = em->items[before].lone - 1;
        out(em, "\tjmp Lk%d\n", skip + em->lk_base);
    }
    for (k = 0; k < em->nentries; k++)
    {
        const entry *en = &em->entries[k];
        if (en->after_item != before || !en->written || en->dropped)
        {
            continue;
        }
        if (before >= 0 && skip < 0)
        {
            skip = en->skip_label;
            out(em, "\tjmp Lk%d\n", skip + em->lk_base);
        }
        if (en->content < 0)
        {
            out(em, "Lp%d:\t.word Ll%d\n", (int)k + em->lp_base, en->label + em->ll_base);
        }
        else
        {
            const content *c = &em->contents[en->content];
            out(em, "Lp%d:\t.word %s\n", (int)k + em->lp_base, c->text[0]);
            if (c->words >= 2)
            {
                out(em, "\t.word %s\n", c->text[1]);
            }
            if (c->words >= 3)
            {
                out(em, "\t.word %s\n", c->text[2]);
            }
            if (c->words == 4)
            {
                out(em, "\t.word %s\n", c->text[3]);
            }
        }
    }
    if (skip >= 0)
    {
        out(em, "Lk%d:\n", skip + em->lk_base);
    }
}
