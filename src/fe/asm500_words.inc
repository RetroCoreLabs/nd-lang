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
#define A5L_W 1u
#define A5L_H 2u
#define A5L_BY 4u
#define A5L_F 8u
#define A5L_D 16u

typedef struct
{
    const char *name;
    unsigned letters;
} a5_vocab;

/* Words taken after a type letter alone ("W STZ n") or glued to it ("WSTZ n"). */
static const a5_vocab a5_typed_words[] = {
    {"WHOLE", A5L_BY},
    {"RHOLE", A5L_BY},
    {"MHOLE", A5L_BY},
    {"PLCCN", A5L_W},
    {"NCPLC", A5L_W},
    {"MOVE", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SWAP", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"COMP2", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"TEST", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"ADD2", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SUB2", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"MUL2", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"DIV2", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"ADD3", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SUB3", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"MUL3", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"DIV3", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"STZ", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SET1", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"INCR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"DECR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SHL", A5L_W | A5L_H | A5L_BY},
    {"SHA", A5L_W | A5L_H | A5L_BY},
    {"SHR", A5L_W | A5L_H | A5L_BY},
    {"CLEBI", A5L_W | A5L_H | A5L_BY},
    {"SETBI", A5L_W | A5L_H | A5L_BY},
    {"LOOPI", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"LOOPD", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"LOOP", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SMOVE", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SMVWH", A5L_BY},
    {"SMVUN", A5L_BY},
    {"SMVTR", A5L_BY},
    {"SMVTU", A5L_BY},
    {"SMOVN", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SCOMP", A5L_BY},
    {"SCOTR", A5L_BY},
    {"SCOPA", A5L_BY},
    {"SCOPT", A5L_BY},
    {"SSKIP", A5L_BY},
    {"SLOCA", A5L_BY},
    {"SSCAN", A5L_BY},
    {"SSPAN", A5L_BY},
    {"SMATCH", A5L_BY},
    {"SSPAR", A5L_BY},
    {"SCHPAR", A5L_BY},
    {"BMOVE", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SSMOV", A5L_BY},
    {"BICONV", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"BYCONV", A5L_W | A5L_H | A5L_F | A5L_D},
    {"HCONV", A5L_W | A5L_BY | A5L_F | A5L_D},
    {"WCONV", A5L_H | A5L_BY | A5L_F | A5L_D},
    {"FCONV", A5L_W | A5L_H | A5L_BY | A5L_D},
    {"DCONV", A5L_W | A5L_H | A5L_BY | A5L_F},
    {"BYCONR", A5L_F | A5L_D},
    {"HCONR", A5L_F | A5L_D},
    {"WCONR", A5L_F | A5L_D},
    {"FCONR", A5L_W | A5L_D},
    {"RLADDR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"BLADDR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"TSET", A5L_BY},
    {"RIOM", A5L_H},
};

/* Words taken after a register ("W1 AND n", "F2 SQRT n"). The operators := =: + - * / are
 * taken by every register and are not listed. */
static const a5_vocab a5_register_words[] = {
    {"REXT", A5L_W},
    {"WEXT", A5L_W},
    {"PHYLADR", A5L_W},
    {"AREMB", A5L_W | A5L_H | A5L_BY},
    {"AMODB", A5L_W | A5L_H | A5L_BY},
    {"COMP", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"INV", A5L_W | A5L_H | A5L_BY},
    {"INVC", A5L_W},
    {"ABS", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"MUL4", A5L_W | A5L_H | A5L_BY},
    {"DIV4", A5L_W | A5L_H | A5L_BY},
    {"UMUL", A5L_W},
    {"UDIV", A5L_W},
    {"ADDC", A5L_W},
    {"SUBC", A5L_W},
    {"CLR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"AND", A5L_W | A5L_H | A5L_BY},
    {"OR", A5L_W | A5L_H | A5L_BY},
    {"XOR", A5L_W | A5L_H | A5L_BY},
    {"GETBI", A5L_W | A5L_H | A5L_BY},
    {"PUTBI", A5L_W | A5L_H | A5L_BY},
    {"GETBF", A5L_W | A5L_H | A5L_BY},
    {"PUTBF", A5L_W | A5L_H | A5L_BY},
    {"AXI", A5L_F | A5L_D},
    {"IXI", A5L_W | A5L_H | A5L_BY},
    {"SQRT", A5L_F | A5L_D},
    {"POLY", A5L_F | A5L_D},
    {"REM", A5L_F | A5L_D},
    {"INT", A5L_F | A5L_D},
    {"INTR", A5L_F | A5L_D},
    {"MULAD", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"PSUM", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"LIND", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"CIND", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SFILL", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"SFILLN", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"LADDR", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
    {"CHAIN", A5L_W},
    {"GETB", A5L_W},
    {"RPGU", A5L_H},
    {"RWIP", A5L_H},
    {"RDUS", A5L_W | A5L_H | A5L_BY},
    {"SIN", A5L_F | A5L_D},
    {"ASIN", A5L_F | A5L_D},
    {"COS", A5L_F | A5L_D},
    {"ACOS", A5L_F | A5L_D},
    {"TAN", A5L_F | A5L_D},
    {"ATAN", A5L_F | A5L_D},
    {"ATAN2", A5L_F | A5L_D},
    {"EXP", A5L_F | A5L_D},
    {"ALOG", A5L_F | A5L_D},
    {"ALOG2", A5L_F | A5L_D},
    {"ALOG10", A5L_F | A5L_D},
    {"WPCONV", A5L_W},
    {"PWCONV", A5L_W},
    {"NEG", A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D},
};

/* Instructions of one word (they take no type letter and no register). */
static const char *const a5_plain_words[] = {
    "RPHS",   "WPHS",  "SREGBL", "LREGBL", "SCNTXT", "LCNTXT", "JUMPS", "SVERS",   "SCPUNO",
    "GO",     "JUMPG", "CALL",   "CALLG",  "INIT",   "ENTM",   "ENTD",  "ENTS",    "ENTF",
    "ENTSN",  "ENTFN", "ENTT",   "ENTB",   "RET",    "RETK",   "RETB",  "RETBK",   "RETD",
    "RETT",   "NOOP",  "SETK",   "CLRK",   "FREEB",  "SOLO",   "TUTTI", "SETE",    "CLTE",
    "BP",     "PCC",   "DCC",    "DMON",   "PMON",   "DMOF",   "PMOF",  "CPGU",    "CWIP",
    "PCTSB",  "DCTSB", "PADD",   "PADDR",  "PSUB",   "PSUBR",  "PSHIFT", "PSHIFTR", "PCOMP",
    "PMPY",   "PMPYR", "PPACK",  "PPACKR", "PUPACK", "PUPACKR"};

/* Special registers: they take ":=" (the first list) and "=:" (both lists) and nothing else. */
static const char *const a5_special_from[] = {"R",   "B",    "L",    "HL",   "LL",   "ST1",
                                              "TOS", "THA",  "CAD",  "OTE1", "OTE2"};
static const char *const a5_special_to_only[] = {"CED",  "CES",  "CAS",   "PS",    "P",
                                                 "MTE1", "MTE2", "CTE1",  "CTE2",  "TEMM1",
                                                 "TEMM2"};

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
    return w[0] == 'W' ? A5L_W : w[0] == 'H' ? A5L_H : w[0] == 'F' ? A5L_F : w[0] == 'D' ? A5L_D : 0u;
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
                             rest) & letter)
               ? 0
               : 1;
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
        return 0; /* IF forms are not claimed */
    }
    if (w1[0] == 'W' || w1[0] == 'H' || w1[0] == 'F' || w1[0] == 'D' ||
        (w1[0] == 'B' && w1[1] == 'Y'))
    {
        return a5_letter_not_recognized(w1, r, e);
    }
    return 1;
}
