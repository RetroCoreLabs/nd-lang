/*
 * asm500_words.inc - which words of a "$*" instruction the PLANC-500 G assembler knows, and the
 * message OPERATION   NOT RECOGNIZED for the rest (BUGS.md A1). Included by asm500.inc, behind
 * its small helpers (a5_skip) and asm100.inc's (a1_word, a1_is_digit).
 *
 * WHERE THE TABLES COME FROM. The real compiler (PLANC-500 G, /PLANC-500-G00.DOM) holds the
 * names of its assembler in a table of records (the ASCII names are in the file from byte
 * 0x33100 on: "#MOVE", "#STZ", "RET", "NOOP", "R :=" ...). Which word is taken after which
 * type or register was MEASURED, not read from the record bytes: every name of that table was
 * given to the real compiler (tools/oracle/run-probes.sh, one $* line each) in the forms
 *
 *     N          N n          W N n,m          H N n,m   BY N n,m   F N n,m   D N n,m
 *     W1 N n     H1 N n       BY1 N n          F1 N n    D1 N n,m
 *
 * and the answer NOT RECOGNIZED or not was written down per name and per letter (about 3000
 * lines; the totals and the odd cases are in docs/measurements/inline-asm500-2026-10-21.md).
 * The 175 mnemonics of the ND-500 instruction list were given the same way. Nothing here is
 * taken from a manual.
 *
 * WHAT THE RULE IS (the measured part only):
 *   - A word is a run of letters, digits and "_". A word the real compiler does not know as the
 *     first word of an instruction is NOT RECOGNIZED, also a number (ASM13: "7 =: m").
 *   - W H BY F D alone is a type letter and takes a TYPED word after it ("W STZ n"); the same
 *     letter with a digit 1 to 4 is a register and takes a REGISTER word or an operator after
 *     it ("W1 AND n", "W1 := n"). A letter glued to the word is the same ("WSTZ n", measured
 *     with W H BY F D). W0, W5 and up, H0, H5, BY0, BY5, F0, D0 are NOT RECOGNIZED.
 *   - Which letters a typed or register word takes differs per word (SHA takes W H BY, FCONR
 *     takes W D, SMOVE the string words only BY, INVC only W): the tables below.
 *   - A word of the plain list is an instruction by itself (RET, NOOP, GO ...).
 *   - The special registers (L, HL, ST1, CAD ...) take ":=" and/or "=:" and nothing else.
 * What is NOT claimed (the form stays refused by name, never given the message): a symbol
 * where a word should stand, "IF ...", a word glued to a register that was not measured, the
 * letters of a word never tried.
 */

/* The letters a word is taken with. */
#define A5L_W  1u
#define A5L_H  2u
#define A5L_BY 4u
#define A5L_F  8u
#define A5L_D  16u

typedef struct
{
    const char *name;
    unsigned letters;
    uint8_t min_ops; /* fewer operands: MISSING OPERAND(S) */
    uint8_t max_ops; /* more operands: TOO MANY OPERANDS (for a loop: with the label) */
} a5_vocab;

/* Words taken after a type letter alone ("W STZ n") or glued to it ("WSTZ n"). */
static const a5_vocab a5_typed_words[] = {
    {"WHOLE", A5L_BY, 3, 3},
    {"RHOLE", A5L_BY, 3, 3},
    {"MHOLE", A5L_BY, 3, 3},
    {"PLCCN", A5L_W, 3, 3},
    {"NCPLC", A5L_W, 3, 3},
    {"MOVE", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"SWAP", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"COMP2", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"TEST", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 1, 1},
    {"ADD2", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"SUB2", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"MUL2", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"DIV2", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"ADD3", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 3, 3},
    {"SUB3", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 3, 3},
    {"MUL3", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 3, 3},
    {"DIV3", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 3, 3},
    {"STZ", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 1, 1},
    {"SET1", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 1, 1},
    {"INCR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 1, 1},
    {"DECR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 1, 1},
    {"SHL", A5L_W | A5L_H | A5L_BY, 2, 2},
    {"SHA", A5L_W | A5L_H | A5L_BY, 2, 2},
    {"SHR", A5L_W | A5L_H | A5L_BY, 2, 2},
    {"CLEBI", A5L_W | A5L_H | A5L_BY, 2, 2},
    {"SETBI", A5L_W | A5L_H | A5L_BY, 2, 2},
    {"LOOPI", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 3, 5},
    {"LOOPD", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 3, 5},
    {"LOOP", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 4, 5},
    {"SMOVE", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"SMVWH", A5L_BY, 4, 4},
    {"SMVUN", A5L_BY, 4, 4},
    {"SMVTR", A5L_BY, 3, 3},
    {"SMVTU", A5L_BY, 3, 3},
    {"SMOVN", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 3, 3},
    {"SCOMP", A5L_BY, 2, 2},
    {"SCOTR", A5L_BY, 3, 3},
    {"SCOPA", A5L_BY, 3, 3},
    {"SCOPT", A5L_BY, 4, 4},
    {"SSKIP", A5L_BY, 2, 2},
    {"SLOCA", A5L_BY, 2, 2},
    {"SSCAN", A5L_BY, 3, 3},
    {"SSPAN", A5L_BY, 3, 3},
    {"SMATCH", A5L_BY, 2, 2},
    {"SSPAR", A5L_BY, 2, 2},
    {"SCHPAR", A5L_BY, 2, 2},
    {"BMOVE", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 3, 3},
    {"SSMOV", A5L_BY, 3, 3},
    {"BICONV", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"BYCONV", A5L_W | A5L_H | A5L_F | A5L_D, 2, 2},
    {"HCONV", A5L_W | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"WCONV", A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"FCONV", A5L_W | A5L_H | A5L_BY | A5L_D, 2, 2},
    {"DCONV", A5L_W | A5L_H | A5L_BY | A5L_F, 2, 2},
    {"BYCONR", A5L_F | A5L_D, 2, 2},
    {"HCONR", A5L_F | A5L_D, 2, 2},
    {"WCONR", A5L_F | A5L_D, 2, 2},
    {"FCONR", A5L_W | A5L_D, 2, 2},
    {"RLADDR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 1, 1},
    {"BLADDR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 1, 1},
    {"TSET", A5L_BY, 1, 1},
    {"RIOM", A5L_H, 3, 3},
};

/* Words taken after a register ("W1 AND n", "F2 SQRT n"). The operators := =: + - * / are
 * taken by every register and are not listed. */
static const a5_vocab a5_register_words[] = {
    {"REXT", A5L_W, 1, 1},
    {"WEXT", A5L_W, 1, 1},
    {"PHYLADR", A5L_W, 1, 1},
    {"AREMB", A5L_W | A5L_H | A5L_BY, 2, 2},
    {"AMODB", A5L_W | A5L_H | A5L_BY, 2, 2},
    {"COMP", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 1, 1},
    {"INV", A5L_W | A5L_H | A5L_BY, 0, 0},
    {"INVC", A5L_W, 0, 0},
    {"ABS", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 0, 0},
    {"MUL4", A5L_W | A5L_H | A5L_BY, 3, 3},
    {"DIV4", A5L_W | A5L_H | A5L_BY, 3, 3},
    {"UMUL", A5L_W, 3, 3},
    {"UDIV", A5L_W, 3, 3},
    {"ADDC", A5L_W, 1, 1},
    {"SUBC", A5L_W, 1, 1},
    {"CLR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 0, 0},
    {"AND", A5L_W | A5L_H | A5L_BY, 1, 1},
    {"OR", A5L_W | A5L_H | A5L_BY, 1, 1},
    {"XOR", A5L_W | A5L_H | A5L_BY, 1, 1},
    {"GETBI", A5L_W | A5L_H | A5L_BY, 2, 2},
    {"PUTBI", A5L_W | A5L_H | A5L_BY, 2, 2},
    {"GETBF", A5L_W | A5L_H | A5L_BY, 3, 3},
    {"PUTBF", A5L_W | A5L_H | A5L_BY, 3, 3},
    {"AXI", A5L_F | A5L_D, 2, 2},
    {"IXI", A5L_W | A5L_H | A5L_BY, 2, 2},
    {"SQRT", A5L_F | A5L_D, 1, 1},
    /* POLY: one operand is MISSING OPERAND(S); five to nine are taken with no message
     * (probes ASP80, ASP81, ASP82 on PLANC-500 G). No TOO MANY OPERANDS was met, so no most
     * is known: a5_operand_list refuses more than eight by name before this one is reached. */
    {"POLY", A5L_F | A5L_D, 2, 255},
    {"REM", A5L_F | A5L_D, 3, 3},
    {"INT", A5L_F | A5L_D, 1, 1},
    {"INTR", A5L_F | A5L_D, 1, 1},
    {"MULAD", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"PSUM", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"LIND", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 3, 3},
    {"CIND", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 3, 3},
    {"SFILL", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 1, 1},
    {"SFILLN", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 2, 2},
    {"LADDR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 1, 1},
    {"CHAIN", A5L_W, 3, 3},
    {"GETB", A5L_W, 1, 1},
    {"RPGU", A5L_H, 1, 1},
    {"RWIP", A5L_H, 1, 1},
    {"RDUS", A5L_W | A5L_H | A5L_BY, 1, 1},
    {"SIN", A5L_F | A5L_D, 1, 1},
    {"ASIN", A5L_F | A5L_D, 1, 1},
    {"COS", A5L_F | A5L_D, 1, 1},
    {"ACOS", A5L_F | A5L_D, 1, 1},
    {"TAN", A5L_F | A5L_D, 1, 1},
    {"ATAN", A5L_F | A5L_D, 1, 1},
    {"ATAN2", A5L_F | A5L_D, 2, 2},
    {"EXP", A5L_F | A5L_D, 1, 1},
    {"ALOG", A5L_F | A5L_D, 1, 1},
    {"ALOG2", A5L_F | A5L_D, 1, 1},
    {"ALOG10", A5L_F | A5L_D, 1, 1},
    {"WPCONV", A5L_W, 1, 1},
    {"PWCONV", A5L_W, 1, 1},
    {"NEG", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D, 0, 0},
};

/* Instructions of one word (they take no type letter and no register). */
static const char *const a5_plain_words[] = {
    "RPHS",  "WPHS",  "SREGBL", "LREGBL", "SCNTXT", "LCNTXT", "JUMPS",  "SVERS",   "SCPUNO",
    "GO",    "JUMPG", "CALL",   "CALLG",  "INIT",   "ENTM",   "ENTD",   "ENTS",    "ENTF",
    "ENTSN", "ENTFN", "ENTT",   "ENTB",   "RET",    "RETK",   "RETB",   "RETBK",   "RETD",
    "RETT",  "NOOP",  "SETK",   "CLRK",   "FREEB",  "SOLO",   "TUTTI",  "SETE",    "CLTE",
    "BP",    "PCC",   "DCC",    "DMON",   "PMON",   "DMOF",   "PMOF",   "CPGU",    "CWIP",
    "PCTSB", "DCTSB", "PADD",   "PADDR",  "PSUB",   "PSUBR",  "PSHIFT", "PSHIFTR", "PCOMP",
    "PMPY",  "PMPYR", "PPACK",  "PPACKR", "PUPACK", "PUPACKR"};

/* Special registers: they take ":=" (the first list) and "=:" (both lists) and nothing else. */
static const char *const a5_special_from[] = {"R",   "B",   "L",   "HL",   "LL",  "ST1",
                                              "TOS", "THA", "CAD", "OTE1", "OTE2"};
static const char *const a5_special_to_only[] = {"CED",  "CES",  "CAS",  "PS",    "P",    "MTE1",
                                                 "MTE2", "CTE1", "CTE2", "TEMM1", "TEMM2"};

/* Symbols that start an instruction in no table (measured). */
static const char *const a5_symbol_first[] = {"$", ",", "+", "*", "(", "\"", "@", "-"};

static int a5_in_list(const char *const *list, size_t n, const char *w)
{
    size_t i;
    for (i = 0; i < n; i++)
    {
        if (strcmp(list[i], w) == 0)
        {
            return 1;
        }
    }
    return 0;
}

/* The letters the word takes in the table, 0 if the word is not in it. */
static unsigned a5_vocab_letters(const a5_vocab *tab, size_t n, const char *w)
{
    size_t i;
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].name, w) == 0)
        {
            return tab[i].letters;
        }
    }
    return 0;
}

/* "W", "H", "BY", "F", "D" at the start of w: the bit, and *len = the characters it takes. */
static unsigned a5_letter_at(const char *w, size_t *len)
{
    if (w[0] == 'B' && w[1] == 'Y')
    {
        *len = 2;
        return A5L_BY;
    }
    *len = 1;
    return w[0] == 'W'   ? A5L_W
           : w[0] == 'H' ? A5L_H
           : w[0] == 'F' ? A5L_F
           : w[0] == 'D' ? A5L_D
                         : 0u;
}

/* "W2", "H1", "BY4", "F3", "D1": the letter bit and *reg = 1 to 4, else 0. */
static unsigned a5_register_bit(const char *w, int *reg)
{
    size_t ll;
    unsigned b = a5_letter_at(w, &ll);
    if (!b || !w[ll] || w[ll + 1] || w[ll] < '1' || w[ll] > '4')
    {
        return 0;
    }
    *reg = w[ll] - '0';
    return b;
}

/* The entry of the table for a word, NULL if it is not in it. */
static const a5_vocab *a5_vocab_find(const a5_vocab *tab, size_t n, const char *w)
{
    size_t i;
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].name, w) == 0)
        {
            return &tab[i];
        }
    }
    return NULL;
}

/* The next token of [s, e): a word into w (upper case) with *is_word = 1, or a symbol (":=",
 * "=:" or one character) into w with *is_word = 0. Returns the end of the token, or s when
 * nothing is left. */
static const char *a5_token(const char *s, const char *e, char *w, size_t cap, int *is_word)
{
    size_t n;
    s = a5_skip(s, e);
    *is_word = 0;
    w[0] = 0;
    if (s >= e)
    {
        return s;
    }
    n = a1_word(s, e, w, cap);
    if (n)
    {
        *is_word = 1;
        return s + n;
    }
    if (s + 1 < e && ((s[0] == ':' && s[1] == '=') || (s[0] == '=' && s[1] == ':')))
    {
        w[0] = s[0];
        w[1] = s[1];
        w[2] = 0;
        return s + 2;
    }
    w[0] = s[0];
    w[1] = 0;
    return s + 1;
}

/* A word after a register or a type letter: 1 = NOT RECOGNIZED, 0 = taken or not claimed. */
static int a5_word_after(const char *r, const char *e, unsigned letter, const a5_vocab *tab,
                         size_t ntab, int bare)
{
    char v[40];
    int is_word;
    const char *t = a5_token(r, e, v, sizeof v, &is_word);
    if (t == r)
    {
        return 1; /* nothing behind the register or the letter (Q03, Q04) */
    }
    if (!is_word)
    {
        /* behind a register the operators are taken and another symbol is not claimed; behind
         * a type letter alone an operator is NOT RECOGNIZED ("W := n", measured for the five
         * letters and := =: + - * /) */
        return bare && (strcmp(v, ":=") == 0 || strcmp(v, "=:") == 0 || v[0] == '+' ||
                        v[0] == '-' || v[0] == '*' || v[0] == '/');
    }
    if (a1_is_digit(v[0]))
    {
        return 0; /* "W 1 := n": a digit behind the letter is not claimed */
    }
    return (a5_vocab_letters(tab, ntab, v) & letter) ? 0 : 1;
}

/* A special register (L, HL, CAD ...). r is after it. */
static int a5_special_not_recognized(const char *w1, const char *r, const char *e)
{
    char v[40];
    int is_word;
    int from = a5_in_list(a5_special_from, sizeof a5_special_from / sizeof a5_special_from[0], w1);
    const char *t = a5_token(r, e, v, sizeof v, &is_word);
    if (t == r || is_word)
    {
        return 1;
    }
    if (strcmp(v, "=:") == 0)
    {
        return 0;
    }
    if (strcmp(v, ":=") == 0)
    {
        return from ? 0 : 1;
    }
    return (v[0] == '+' || v[0] == '-' || v[0] == '*' || v[0] == '/') ? 1 : 0;
}

/* The first word w1 (upper case, n1 characters) of an instruction, r behind it, starts with a
 * type letter. 1 = NOT RECOGNIZED. */
static int a5_letter_not_recognized(const char *w1, const char *r, const char *e)
{
    size_t ll;
    unsigned letter = a5_letter_at(w1, &ll);
    const char *rest = w1 + ll;
    size_t k;
    int digits = 1;

    if (!letter)
    {
        return 1; /* the word is no letter and no table word */
    }
    if (*rest == 0)
    {
        return a5_word_after(r, e, letter, a5_typed_words,
                             sizeof a5_typed_words / sizeof a5_typed_words[0], 1);
    }
    for (k = 0; rest[k]; k++)
    {
        digits &= a1_is_digit(rest[k]);
    }
    if (digits)
    {
        if (rest[1] == 0 && rest[0] >= '1' && rest[0] <= '4')
        {
            return a5_word_after(r, e, letter, a5_register_words,
                                 sizeof a5_register_words / sizeof a5_register_words[0], 0);
        }
        return 1; /* W0, W5 to W9, W10 (U01 to U29, G23, G24) */
    }
    if (a1_is_digit(rest[0]))
    {
        return 1; /* "W1STZ", "W1ANDn" (G21, G25) */
    }
    /* a word glued to the letter: "WSTZ n" */
    return (a5_vocab_letters(a5_typed_words, sizeof a5_typed_words / sizeof a5_typed_words[0],
                             rest) &
            letter)
               ? 0
               : 1;
}

/* The conditions of "IF cond GO label" (the 20 of the real table; "IF K RET" is the one with RET). */
static const char *const a5_if_conditions[] = {"=",  "Z",  "><", "-Z",  ">",  "<",  "S",
                                               ">=", "-S", "<=", "K",   "-K", ">>", ">>=",
                                               "C",  "<<", "-C", "<<=", "ST", "-ST"};

/* "IF" has been read, r is behind it. 1 = NOT RECOGNIZED: the condition is none of the twenty
 * and no condition starts it (glued text such as "IFKGO" is not claimed), or what follows it is
 * not GO (RET only after K; probes of the batteries r7: "IF = RET", "IF K", "IF K FOO" ...). */
static int a5_if_not_recognized(const char *r, const char *e)
{
    char cond[8];
    char tail[8];
    size_t n = 0;
    size_t i;
    const char *q = a5_skip(r, e);
    int is_cond = 0;
    int glue = 0;

    while (q + n < e && !a1_is_blank(q[n]) && n < sizeof cond - 1)
    {
        cond[n] = a1_upper(q[n]);
        n++;
    }
    cond[n] = 0;
    if (!n || (q + n < e && !a1_is_blank(q[n])))
    {
        return 0; /* nothing, or a very long token */
    }
    for (i = 0; i < sizeof a5_if_conditions / sizeof a5_if_conditions[0]; i++)
    {
        size_t cl = strlen(a5_if_conditions[i]);
        is_cond |= strcmp(cond, a5_if_conditions[i]) == 0;
        glue |= strncmp(cond, a5_if_conditions[i], cl) == 0;
    }
    if (!is_cond)
    {
        return glue ? 0 : 1;
    }
    q = a5_skip(q + n, e);
    n = a1_word(q, e, tail, sizeof tail);
    if (!n)
    {
        return q >= e; /* "IF K" and nothing behind it */
    }
    if (n >= sizeof tail)
    {
        return 0;
    }
    if (strcmp(tail, "GO") == 0)
    {
        return 0;
    }
    if (strcmp(tail, "RET") == 0)
    {
        return strcmp(cond, "K") != 0;
    }
    return strncmp(tail, "GO", 2) != 0 && strncmp(tail, "RET", 3) != 0;
}

/* One instruction [s, e), blanks trimmed, not empty. 1 = the real compiler says OPERATION
 * NOT RECOGNIZED for it (this and nothing else is claimed); 0 = it is taken, or it is not
 * claimed and the caller refuses it by name. */
static int a5_not_recognized(const char *s, const char *e)
{
    char w1[40];
    size_t n1 = a1_word(s, e, w1, sizeof w1);
    const char *r;

    if (!n1)
    {
        /* a symbol first: measured NOT RECOGNIZED for these (G50 to G57, U38 to U44); "%" and
         * ";" are no instruction and ":=" is another message, so they are not claimed */
        char sym[2];
        sym[0] = *s;
        sym[1] = 0;
        return a5_in_list(a5_symbol_first, sizeof a5_symbol_first / sizeof a5_symbol_first[0],
                          sym) ||
               (s + 1 < e && s[0] == '=' && s[1] == ':');
    }
    if (n1 >= sizeof w1)
    {
        return 0; /* a very long word: not claimed */
    }
    r = s + n1;
    if (a1_is_digit(w1[0]))
    {
        return 1; /* a number first (ASM13 line "7 =: m", G46 to G49) */
    }
    if (a5_in_list(a5_plain_words, sizeof a5_plain_words / sizeof a5_plain_words[0], w1))
    {
        return 0;
    }
    if (a5_in_list(a5_special_from, sizeof a5_special_from / sizeof a5_special_from[0], w1) ||
        a5_in_list(a5_special_to_only, sizeof a5_special_to_only / sizeof a5_special_to_only[0],
                   w1))
    {
        return a5_special_not_recognized(w1, r, e);
    }
    if (w1[0] == 'I' && w1[1] == 'F')
    {
        return w1[2] == 0 && a5_if_not_recognized(r, e);
    }
    if (w1[0] == 'W' || w1[0] == 'H' || w1[0] == 'F' || w1[0] == 'D' ||
        (w1[0] == 'B' && w1[1] == 'Y'))
    {
        return a5_letter_not_recognized(w1, r, e);
    }
    return 1;
}
