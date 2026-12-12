/*
 * asm100.inc - a "$*" line for PLANC-100 F (BUGS.md A1), included by parse.c in front of
 * parse_asm.
 *
 * Every rule here is read from a probe run on the real PLANC-100 F and the real BRF-LINKER
 * (tests/oracle100 probes IA.. to IZ.., listing words from LIST-BRF-CODE); the measurements
 * and their lines are in docs/measurements/inline-asm100-2026-10-18.md. The real compiler
 * has a whole MAC assembler inside; this file takes the forms that were measured and
 * refuses every other by name (fe_refuse), never drops one.
 *
 * THE LINE: instructions parted by ';'. An empty instruction is nothing. '%' ends the line
 * (a comment, also over a ';' behind it). Upper and lower case are the same.
 *
 * ONE ERROR PER LINE, THE FIRST (IW01 to IW07): the instructions are read from left to
 * right and the message of the first mistake ends the line; two "$*" lines give one
 * message each (IW06).
 *
 * THE INSTRUCTION (word table below):
 *   memory reference   STZ STA STT STX STD LDD STF LDF MIN LDA LDT LDX ADD SUB AND ORA FAD
 *                      FSB FMU FDV MPY JMP JPL, 23 words (IZ01 to IZ23: each against 27
 *                      operand forms, 621 words, all equal to the rule below). The word is
 *                      base | flags | displacement:
 *                        "I" 01000B, ",X" 02000B, ",B" 00400B - added in, in any order,
 *                        "*" and blanks change nothing; a repeated I or ,X is ILL.
 *                        INSTRUCTION/EXPRESSION (IW15, IW16, IO32); "* *" is "*".
 *                      a PLANC name sets I and the displacement is the distance to the word
 *                      of the list of address words that holds its address (the back end);
 *                      a number is the displacement (low 8 bits). No operand: displacement 0.
 *   constant           SAA SAT SAX SAB AAA AAT AAX AAB with a number or none (IZ24 to IZ31).
 *   register pair      COPY SWAP RADD RSUB RAND REXO RORA with "S<r> D<r>", r in D P B L A T X:
 *                      base | source << 3 | destination, the register codes D=1 P=2 B=3 L=4
 *                      A=5 T=6 X=7 (IV01 to IV14: all 343 words).
 *   no operand         EXIT IOF ION POF PON LBYT SBYT; RDIV and RMPY with ST or SD.
 *
 * A NUMBER is octal. A digit 8 or 9 is ILL. CHARACTER; a letter right behind the digits
 * ("5B", "0x10") is ILL. REFERENCE(S). The value is taken modulo 2**16 (1000000 is 0,
 * 177777 is -1: IN17, IY01 to IY07) and must then be -200B to 177B, else ILL.
 * INSTRUCTION/EXPRESSION (200B, 377B, 400B, 7777B: IN09, IW18, IY08).
 *
 * MESSAGES: a word that is none of the table and no mnemonic the real compiler took is not
 * answered by ours (it could be an instruction we have not measured); the words below were
 * measured as "ILL. REFERENCE(S)" (IM.., IQ.. probes, bare and with "5") and ROT, STS as
 * "ILL. INSTRUCTION/EXPRESSION".
 *
 * NOT BUILT, each refused by name: an expression (n+2, 5+1, *+5: measured, the value of a
 * name with a number is ignored), a second number ("LDA 5 5" adds them), a routine, a constant
 * or a label as an operand, every other instruction (SKP, SHA, IOX, MON, TRA ...), COPY with
 * one operand or a flag word (CLD, CM1, CM2, AD1), ",B" behind a PLANC name (the back end:
 * nd100-as has no way to write it), and the order of two mistakes inside one instruction.
 */

typedef enum
{
    A1_MEM,
    A1_CONST,
    A1_PAIR,
    A1_NONE,
    A1_DIV,
    A1_REF,
    A1_INS
} a1_class;

typedef struct
{
    const char *name;
    unsigned word;
    a1_class cls;
} a1_mnemonic;

static const a1_mnemonic a1_table[] = {
    {"STZ", 0000000u, A1_MEM},
    {"STA", 0004000u, A1_MEM},
    {"STT", 0010000u, A1_MEM},
    {"STX", 0014000u, A1_MEM},
    {"STD", 0020000u, A1_MEM},
    {"LDD", 0024000u, A1_MEM},
    {"STF", 0030000u, A1_MEM},
    {"LDF", 0034000u, A1_MEM},
    {"MIN", 0040000u, A1_MEM},
    {"LDA", 0044000u, A1_MEM},
    {"LDT", 0050000u, A1_MEM},
    {"LDX", 0054000u, A1_MEM},
    {"ADD", 0060000u, A1_MEM},
    {"SUB", 0064000u, A1_MEM},
    {"AND", 0070000u, A1_MEM},
    {"ORA", 0074000u, A1_MEM},
    {"FAD", 0100000u, A1_MEM},
    {"FSB", 0104000u, A1_MEM},
    {"FMU", 0110000u, A1_MEM},
    {"FDV", 0114000u, A1_MEM},
    {"MPY", 0120000u, A1_MEM},
    {"JMP", 0124000u, A1_MEM},
    {"JPL", 0134000u, A1_MEM},
    {"SAA", 0170400u, A1_CONST},
    {"SAT", 0171000u, A1_CONST},
    {"SAX", 0171400u, A1_CONST},
    {"SAB", 0170000u, A1_CONST},
    {"AAA", 0172400u, A1_CONST},
    {"AAT", 0173000u, A1_CONST},
    {"AAX", 0173400u, A1_CONST},
    {"AAB", 0172000u, A1_CONST},
    {"COPY", 0146100u, A1_PAIR},
    {"SWAP", 0144000u, A1_PAIR},
    {"RADD", 0146000u, A1_PAIR},
    {"RSUB", 0146600u, A1_PAIR},
    {"RAND", 0144400u, A1_PAIR},
    {"REXO", 0145000u, A1_PAIR},
    {"RORA", 0145400u, A1_PAIR},
    {"EXIT", 0146142u, A1_NONE},
    {"IOF", 0150401u, A1_NONE},
    {"ION", 0150402u, A1_NONE},
    {"POF", 0150404u, A1_NONE},
    {"PON", 0150410u, A1_NONE},
    {"LBYT", 0142200u, A1_NONE},
    {"SBYT", 0142600u, A1_NONE},
    {"RDIV", 0141600u, A1_DIV},
    {"RMPY", 0141200u, A1_DIV},
    /* measured as ILL. REFERENCE(S), bare and with "5" (IM.., IQ..); NOSUCH is CH17 */
    {"NOSUCH", 0, A1_REF},
    {"BCLR", 0, A1_REF},
    {"BLD", 0, A1_REF},
    {"LBIT", 0, A1_REF},
    {"SBIT", 0, A1_REF},
    {"IDENT", 0, A1_REF},
    {"OPCOM", 0, A1_REF},
    {"EXAM", 0, A1_REF},
    {"DEPO", 0, A1_REF},
    {"REX", 0, A1_REF},
    {"SEX", 0, A1_REF},
    {"TSET", 0, A1_REF},
    {"CLEPT", 0, A1_REF},
    {"CLNREENT", 0, A1_REF},
    {"SETPT", 0, A1_REF},
    {"LDATX", 0, A1_REF},
    {"STATX", 0, A1_REF},
    {"LDXTX", 0, A1_REF},
    {"STXTX", 0, A1_REF},
    {"LDDTX", 0, A1_REF},
    {"STDTX", 0, A1_REF},
    {"LDFTX", 0, A1_REF},
    {"STFTX", 0, A1_REF},
    {"LDTTX", 0, A1_REF},
    {"STTTX", 0, A1_REF},
    {"LDBTX", 0, A1_REF},
    {"STBTX", 0, A1_REF},
    {"RMCL", 0, A1_REF},
    {"MOVEW", 0, A1_REF},
    {"BFILL", 0, A1_REF},
    {"MCLR", 0, A1_REF},
    {"NOP", 0, A1_REF},
    {"HALT", 0, A1_REF},
    {"TSB", 0, A1_REF},
    {"ADDC", 0, A1_REF},
    {"SUBC", 0, A1_REF},
    {"ANDC", 0, A1_REF},
    {"ORAC", 0, A1_REF},
    {"LDAC", 0, A1_REF},
    {"STZTX", 0, A1_REF},
    {"MINTX", 0, A1_REF},
    {"BSTCTX", 0, A1_REF},
    {"LBYTP", 0, A1_REF},
    {"SBYTP", 0, A1_REF},
    {"ENTER", 0, A1_REF},
    {"LEAVE", 0, A1_REF},
    {"CALL", 0, A1_REF},
    {"RET", 0, A1_REF},
    /* ILL. REFERENCE(S) alone on a "$*" line, one message for each line (tests/oracle100-fe
     * QP16, BUGS.md B25). Measured bare only; with an operand behind them they take the
     * operand shapes measured for the other words of this class (a1_not_an_instruction) */
    {"MOVBF", 0, A1_REF},
    {"MOVB", 0, A1_REF},
    {"PAN", 0, A1_REF},
    {"PANC", 0, A1_REF},
    {"ACTL", 0, A1_REF},
    /* ND-500 register names: ILL. REFERENCE(S) bare and with ":= n", ":= 5", ":= zz" (not
     * declared), "+ 1", "=: m" behind them (tests/oracle100-fe FASM1 to FASM5; probes ZG2 to
     * ZG6 and ZG8, docs/measurements/inline-asm100-2026-10-18.md section 4) */
    {"W1", 0, A1_REF},
    {"W2", 0, A1_REF},
    {"ROT", 0, A1_INS},
    {"STS", 0, A1_INS}};

/* The "form not measured" refusal text; the unit tests look for it. */
#define A1_NOT_MEASURED                                                                            \
    "an inline assembly instruction of a form that was not measured (BUGS.md A1)"

static int a1_is_blank(char c)
{
    return c == ' ' || c == '\t';
}

static int a1_is_alpha(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static int a1_is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static char a1_upper(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 0x20) : c;
}

/* A message of the line; the line is over. Returns 1. */
static int a1_error(parser *p, const planc_token *t, planc_diag_id id)
{
    command_error(p, t, id, planc_message_text(id));
    return 1;
}

static int a1_refuse(parser *p, const planc_token *t, const char *what)
{
    fe_refuse(p->res, t, what);
    return 1;
}

/* The word [s, e) in upper case into w (cap bytes); returns its length. Letters, digits and
 * the underscore make a word. */
static size_t a1_word(const char *s, const char *e, char *w, size_t cap)
{
    size_t n = 0;
    while (s + n < e && (a1_is_alpha(s[n]) || a1_is_digit(s[n]) || s[n] == '_'))
    {
        if (n + 1 < cap)
        {
            w[n] = a1_upper(s[n]);
        }
        n++;
    }
    w[n < cap ? n : cap - 1] = 0;
    return n;
}

/* A number at s: optional sign, octal digits. Rules in the head comment. Returns 0 and the
 * value (as the 16 bits the assembler keeps) in *v and the length in *len, 1 when the
 * message has been given, 2 when the form is refused. */
static int a1_number(parser *p, const planc_token *t, const char *s, const char *e, unsigned *v,
                     size_t *len)
{
    const char *b = s;
    int neg = 0;
    unsigned x = 0;
    size_t digits = 0;

    if (s < e && (*s == '+' || *s == '-'))
    {
        neg = *s == '-';
        s++;
    }
    while (s < e && a1_is_digit(*s))
    {
        if (*s > '7')
        {
            return a1_error(p, t, PLANC_D_ILL_CHARACTER);
        }
        x = (x << 3) | (unsigned)(*s - '0');
        digits++;
        s++;
    }
    if (digits == 0)
    {
        if (s < e && (*s == '(' || *s == '^' || *s == '.' || *s == '\'' || *s == '"'))
        {
            return a1_error(p, t, PLANC_D_ILL_CHARACTER); /* IN20 to IN22 */
        }
        a1_refuse(p, t, A1_NOT_MEASURED);
        return 2;
    }
    if (digits > 12)
    {
        a1_refuse(p, t, A1_NOT_MEASURED);
        return 2;
    }
    if (s < e && a1_is_alpha(*s))
    {
        return a1_error(p, t, PLANC_D_ILL_REFERENCE); /* "5B", "0x10" */
    }
    if (s < e && *s == '.')
    {
        return a1_error(p, t, PLANC_D_ILL_CHARACTER); /* "5." and "1.5" */
    }
    if (neg)
    {
        x = 0u - x;
    }
    x &= 0xFFFFu;
    if (x > 0177u && x < 0177600u)
    {
        return a1_error(p, t, PLANC_D_ILL_INSTRUCTION);
    }
    *v = x;
    *len = (size_t)(s - b);
    return 0;
}

/* A register letter of COPY and the like: D P B L A T X -> 1 .. 7, else 0. */
static unsigned a1_register(char c)
{
    switch (a1_upper(c))
    {
    case 'D':
        return 1;
    case 'P':
        return 2;
    case 'B':
        return 3;
    case 'L':
        return 4;
    case 'A':
        return 5;
    case 'T':
        return 6;
    case 'X':
        return 7;
    default:
        return 0;
    }
}

/* The kid of the line for one instruction. ivalue = word | kind << 16 | flags << 20, kind 0
 * a finished word, kind 1 a word whose operand is a PLANC name (kids[0], bound; the back end
 * works the displacement out); flags (kind 1): 1 I written, 2 ,X, 4 ,B, 8 "*". */
static void a1_emit(parser *p, fe_node *line, unsigned word, unsigned kind, unsigned flags,
                    fe_sym *y)
{
    fe_node *ins = node(p, N_DIRECTIVE);
    ins->ivalue = word | kind << 16 | flags << 20;
    if (kind == 1)
    {
        fe_node *opnd = node(p, N_NAME);
        opnd->sym = y;
        opnd->type = y->type;
        add(p, ins, opnd);
    }
    add(p, line, ins);
}

/* What a1_mem has read of the operand so far. */
typedef struct
{
    unsigned flag_i;
    unsigned flag_x;
    unsigned flag_b;
    unsigned star;
    unsigned disp;
    int have;
    fe_sym *y;
} a1_memop;

/* A ',' in the operand of a memory reference instruction: ",X" or ",B". *ps is at the ','.
 * Returns 0 when the part is read, 1 when the message was given or the form refused. */
static int a1_mem_comma(parser *p, const planc_token *t, const char **ps, const char *e,
                        a1_memop *m)
{
    const char *s = *ps;
    char w[64];
    size_t n;

    s++;
    if (s >= e || a1_is_blank(*s))
    {
        return a1_error(p, t, PLANC_D_ILL_INSTRUCTION); /* "n,", "n, X", "n , X" */
    }
    if (!a1_is_alpha(*s))
    {
        return a1_refuse(p, t, A1_NOT_MEASURED);
    }
    n = a1_word(s, e, w, sizeof w);
    s += n;
    if (strcmp(w, "X") == 0)
    {
        if (m->flag_x)
        {
            return a1_error(p, t, PLANC_D_ILL_INSTRUCTION); /* IW15 */
        }
        m->flag_x = 1;
    }
    else if (strcmp(w, "B") == 0)
    {
        if (m->flag_b)
        {
            return a1_refuse(p, t, A1_NOT_MEASURED);
        }
        m->flag_b = 1;
    }
    else
    {
        return a1_error(p, t, PLANC_D_ILL_REFERENCE); /* "n,Y", ",n" */
    }
    *ps = s;
    return 0;
}

/* A number in the operand: the displacement. Same return values as a1_mem_comma. */
static int a1_mem_number(parser *p, const planc_token *t, const char **ps, const char *e,
                         a1_memop *m)
{
    unsigned v = 0;
    size_t len = 0;
    int r;

    r = a1_number(p, t, *ps, e, &v, &len);
    if (r)
    {
        return 1;
    }
    if (m->have)
    {
        return a1_refuse(p, t, A1_NOT_MEASURED); /* a second number, an expression */
    }
    m->have = 1;
    m->disp = v & 0377u;
    *ps += len;
    return 0;
}

/* A word in the operand: "I" or the name of a variable. Same return values as a1_mem_comma. */
static int a1_mem_word(parser *p, const planc_token *t, const char **ps, const char *e,
                       a1_memop *m)
{
    const char *s = *ps;
    char w[64];
    size_t n = a1_word(s, e, w, sizeof w);
    fe_sym *z;

    s += n;
    *ps = s;
    if (strcmp(w, "I") == 0)
    {
        if (m->flag_i)
        {
            return a1_error(p, t, PLANC_D_ILL_INSTRUCTION); /* "I I n", "I n I" */
        }
        m->flag_i = 1;
        return 0;
    }
    z = n < sizeof w ? lookup(p, w) : NULL;
    if (m->have)
    {
        /* "n m" and "n+n" are ILL. INSTRUCTION/EXPRESSION, "n X" an unknown name
         * ILL. REFERENCE(S) (IA20, IO03, IO33) */
        return a1_error(p, t, z ? PLANC_D_ILL_INSTRUCTION : PLANC_D_ILL_REFERENCE);
    }
    if (!z)
    {
        return a1_error(p, t, PLANC_D_ILL_REFERENCE); /* IA22 */
    }
    if (z->kind != SY_VAR)
    {
        return a1_refuse(p, t,
                         "a routine, a constant or a label as the operand of an "
                         "inline assembly instruction (BUGS.md A1)");
    }
    m->y = z;
    m->have = 1;
    return 0;
}

/* A character that starts no part of the operand. Always returns 1 (a message or a refusal). */
static int a1_mem_other(parser *p, const planc_token *t, const char *s, const char *e,
                        const a1_memop *m)
{
    char c = *s;

    if (c == '(' || c == '^' || c == '.' || c == '\'' || c == '"')
    {
        return a1_error(p, t, PLANC_D_ILL_CHARACTER); /* IA17, IE13, IN20 to IN22 */
    }
    if ((c == '+' || c == '-') && m->y != NULL)
    {
        /* "n+n" and "m+n": two names are ILL. INSTRUCTION/EXPRESSION (IO03, IO50);
         * "n+2" is taken as n by the real compiler (the value is ignored) and is
         * refused here */
        const char *q = s + 1;
        char w2[64];
        while (q < e && a1_is_blank(*q))
        {
            q++;
        }
        if (q < e && a1_is_alpha(*q) && a1_word(q, e, w2, sizeof w2) < sizeof w2 &&
            lookup(p, w2) != NULL)
        {
            return a1_error(p, t, PLANC_D_ILL_INSTRUCTION);
        }
    }
    return a1_refuse(p, t, A1_NOT_MEASURED);
}

/* The operand of a memory reference instruction. Returns 0 when the instruction is made,
 * else the message has been given or the form refused. */
static int a1_mem(parser *p, const planc_token *t, const char *s, const char *e, unsigned base,
                  fe_node *line)
{
    a1_memop m;
    int r;

    m.flag_i = 0;
    m.flag_x = 0;
    m.flag_b = 0;
    m.star = 0;
    m.disp = 0;
    m.have = 0;
    m.y = NULL;

    for (;;)
    {
        char c;
        while (s < e && a1_is_blank(*s))
        {
            s++;
        }
        if (s >= e)
        {
            break;
        }
        c = *s;
        if (c == ',')
        {
            r = a1_mem_comma(p, t, &s, e, &m);
        }
        else if (c == '*')
        {
            s++;
            m.star = 1;
            r = 0;
        }
        else if (a1_is_digit(c) || ((c == '+' || c == '-') && s + 1 < e && a1_is_digit(s[1])))
        {
            r = a1_mem_number(p, t, &s, e, &m);
        }
        else if (a1_is_alpha(c))
        {
            r = a1_mem_word(p, t, &s, e, &m);
        }
        else
        {
            return a1_mem_other(p, t, s, e, &m);
        }
        if (r)
        {
            return r;
        }
    }
    if (m.y != NULL)
    {
        a1_emit(p, line, base, 1, m.flag_i | m.flag_x << 1 | m.flag_b << 2 | m.star << 3, m.y);
        return 0;
    }
    a1_emit(p, line,
            base | (m.flag_i ? 01000u : 0) | (m.flag_x ? 02000u : 0) | (m.flag_b ? 0400u : 0) |
                m.disp,
            0, 0, NULL);
    return 0;
}

/* An instruction of class A1_CONST: the word, and a number as operand or none. Returns 0 when
 * made, else the line is over. */
static int a1_const(parser *p, const planc_token *t, const char *s, const char *e,
                    const a1_mnemonic *m, fe_node *line)
{
    unsigned v = 0;
    size_t len = 0;
    int r;

    if (s >= e)
    {
        a1_emit(p, line, m->word, 0, 0, NULL);
        return 0;
    }
    r = a1_number(p, t, s, e, &v, &len);
    if (r)
    {
        return 1;
    }
    s += len;
    while (s < e && a1_is_blank(*s))
    {
        s++;
    }
    if (s < e)
    {
        return a1_refuse(p, t, A1_NOT_MEASURED);
    }
    a1_emit(p, line, m->word | (v & 0377u), 0, 0, NULL);
    return 0;
}

/* An instruction of class A1_PAIR: "S? D?", a source and a destination register. */
static int a1_pair(parser *p, const planc_token *t, const char *s, const char *e,
                   const a1_mnemonic *m, fe_node *line)
{
    unsigned src;
    unsigned dst;

    if (e - s != 5 || a1_upper(s[0]) != 'S' || !a1_is_blank(s[2]) || a1_upper(s[3]) != 'D')
    {
        return a1_refuse(p, t, A1_NOT_MEASURED);
    }
    if (s[1] == '0')
    {
        return a1_error(p, t, PLANC_D_ILL_REFERENCE); /* "COPY S0 DA": S0 is no name (IT04) */
    }
    src = a1_register(s[1]);
    dst = a1_register(s[4]);
    if (!src || !dst)
    {
        return a1_refuse(p, t, A1_NOT_MEASURED);
    }
    a1_emit(p, line, m->word | src << 3 | dst, 0, 0, NULL);
    return 0;
}

/* An instruction of class A1_DIV: RDIV ST, RDIV SD, RMPY ST, RMPY SD (IT26 to IT29):
 * base | source << 3 */
static int a1_div(parser *p, const planc_token *t, const char *s, const char *e,
                  const a1_mnemonic *m, fe_node *line)
{
    unsigned src;

    if (e - s != 2 || a1_upper(s[0]) != 'S' || (a1_upper(s[1]) != 'T' && a1_upper(s[1]) != 'D'))
    {
        return a1_refuse(p, t, A1_NOT_MEASURED);
    }
    src = a1_register(s[1]);
    a1_emit(p, line, m->word | src << 3, 0, 0, NULL);
    return 0;
}

/* An instruction of class A1_REF or A1_INS: the word is none of the instructions; the operand
 * must be one of the shapes that were measured behind such a word: nothing, a number, a
 * declared name (IM.., IQ.., IA18). Behind an A1_REF word also ":=", "=:" or "+", blanks,
 * and one name (declared or not) or one octal number: ILL. REFERENCE(S) all the same
 * (FASM1 to FASM5; probes ZG1 to ZG8, NOSUCH := n is ZG1 and NOSUCH =: m is ZG7).
 * Always returns 1. */
static int a1_not_an_instruction(parser *p, const planc_token *t, const char *s, const char *e,
                                 const a1_mnemonic *m)
{
    int shape_ok = s >= e;

    if (!shape_ok && m->cls == A1_REF &&
        ((e - s >= 2 && ((s[0] == ':' && s[1] == '=') || (s[0] == '=' && s[1] == ':'))) ||
         s[0] == '+'))
    {
        /* the operator, blanks, then one word or one number that ends the instruction */
        const char *q = s + (s[0] == '+' ? 1 : 2);
        size_t k = 0;
        while (q < e && a1_is_blank(*q))
        {
            q++;
        }
        if (q < e && a1_is_alpha(*q))
        {
            char w2[64];
            k = a1_word(q, e, w2, sizeof w2);
        }
        else
        {
            while (q + k < e && q[k] >= '0' && q[k] <= '7')
            {
                k++;
            }
        }
        if (k > 0 && q + k == e)
        {
            return a1_error(p, t, PLANC_D_ILL_REFERENCE);
        }
    }
    if (!shape_ok)
    {
        size_t k;
        char w2[64];
        if (a1_is_alpha(*s))
        {
            k = a1_word(s, e, w2, sizeof w2);
            shape_ok = k < sizeof w2 && s + k == e && lookup(p, w2) != NULL;
        }
        else
        {
            shape_ok = 1;
            for (k = 0; s + k < e; k++)
            {
                shape_ok = shape_ok && s[k] >= '0' && s[k] <= '7';
            }
        }
    }
    if (!shape_ok)
    {
        return a1_refuse(p, t, A1_NOT_MEASURED);
    }
    return a1_error(p, t, m->cls == A1_REF ? PLANC_D_ILL_REFERENCE : PLANC_D_ILL_INSTRUCTION);
}

/* One instruction [s, e) of a line. Returns 0 when made, else the line is over. */
static int a1_instruction(parser *p, const planc_token *t, const char *s, const char *e,
                          fe_node *line)
{
    char w[64];
    size_t n;
    size_t i;
    const a1_mnemonic *m = NULL;

    while (s < e && a1_is_blank(*s))
    {
        s++;
    }
    while (e > s && a1_is_blank(e[-1]))
    {
        e--;
    }
    if (s >= e)
    {
        return 0; /* an empty instruction is nothing (IO15 to IO20) */
    }
    if (!a1_is_alpha(*s))
    {
        return a1_refuse(p, t, A1_NOT_MEASURED); /* a number in place of the name: not measured */
    }
    n = a1_word(s, e, w, sizeof w);
    s += n;
    for (i = 0; n < sizeof w && i < sizeof a1_table / sizeof a1_table[0]; i++)
    {
        if (strcmp(a1_table[i].name, w) == 0)
        {
            m = &a1_table[i];
            break;
        }
    }
    if (m == NULL)
    {
        return a1_refuse(p, t, A1_NOT_MEASURED);
    }
    while (s < e && a1_is_blank(*s))
    {
        s++;
    }
    switch (m->cls)
    {
    case A1_MEM:
        return a1_mem(p, t, s, e, m->word, line);
    case A1_CONST:
        return a1_const(p, t, s, e, m, line);
    case A1_PAIR:
        return a1_pair(p, t, s, e, m, line);
    case A1_NONE:
        if (s < e)
        {
            return a1_refuse(p, t, A1_NOT_MEASURED);
        }
        a1_emit(p, line, m->word, 0, 0, NULL);
        return 0;
    case A1_DIV:
        return a1_div(p, t, s, e, m, line);
    case A1_REF:
    case A1_INS:
        return a1_not_an_instruction(p, t, s, e, m);
    }
    return a1_refuse(p, t, A1_NOT_MEASURED);
}

/* The whole line of a "$*" for PLANC-100 F: [s, e) is the text behind the "$*". Returns the
 * line node, or NULL when a message was given or the line was refused. */
static fe_node *parse_asm100(parser *p, const planc_token *t, fe_node *line)
{
    const char *s = t->text;
    const char *end = t->text + t->text_len;
    const char *pct = s;

    if (t->text_len == 0 && t->length <= 2)
    {
        /* "$*" with not even a blank behind it takes the NEXT line as its text: the real
         * compiler then gives ILL. CHARACTER at that line (JB04, JB06; "$* " with a blank is
         * an empty line, JB07). Not built. */
        a1_refuse(p, t,
                  "an inline assembly line with nothing behind the $*, not even a blank (the "
                  "real compiler takes the next line as its text, BUGS.md A1)");
        next(p);
        return NULL;
    }
    while (pct < end && *pct != '%')
    {
        pct++;
    }
    end = pct; /* '%' starts a comment that ends the line, also over a ';' behind it (IO22) */
    while (s <= end)
    {
        const char *semi = s;
        while (semi < end && *semi != ';')
        {
            semi++;
        }
        if (a1_instruction(p, t, s, semi, line))
        {
            next(p);
            return NULL;
        }
        s = semi + 1;
    }
    next(p);
    return line;
}
