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
 *   sum                COPY SWAP RADD ... RMPY, EXIT IOF ... SBYT, the conditional jumps, SKP,
 *                      the shifts, the bit words, IOX MON WAIT TRA ... IRW: the word plus every
 *                      operand added in - octal numbers and the symbols of a1_symbols ("COPY
 *                      SA DD" is base + 050 + 01; IV01 to IV14: all 343 pairs). Section 7 of
 *                      the measurements; a1_sum.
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
 * NOT BUILT, each refused by name: the expressions that were not measured ("*+5"), a
 * routine or a label as an operand (a CONSTANT: a1_mem_constant), a PLANC name behind a word
 * of the sum class other than a conditional jump (a1_jump_name),
 * a symbol behind a word it was not measured with, and the order of two mistakes inside one
 * instruction. ",B" behind a PLANC name is made here (flag 4) and written by the back end
 * (src/planc/be-nd100/emit100_asm.inc): behind a data-element of the module it is the "I"
 * word with 00400B added and the same displacement (IO27: 045417B; IO25, IO38 to IO40, IZ01
 * to IZ22 equal), nd100-as writes it as "lda i ,b Lp-."; behind a local or a parameter the
 * word of the frame place does not change, while I and ,X are added to it (IX01 to IX04, AXT1;
 * docs/BUGS.md B42).
 */

typedef enum
{
    A1_MEM,
    A1_CONST,
    A1_SUM,
    A1_REF,
    A1_INS
} a1_class;

/* The groups of operand symbols a word of class A1_SUM takes (a1_symbols): each symbol was
 * measured behind the words of its group only (docs/measurements/inline-asm100-2026-10-18.md
 * section 7; "COPY SA DA ZIN" is ILL. INSTRUCTION/EXPRESSION, AXSA, so a symbol is not taken
 * behind every word). A1_G_IOX: the number may be up to 3777B (AXS2, AXS4). */
#define A1_G_REG 1u   /* DD .. DX, SD .. SX */
#define A1_G_COPY 2u  /* CLD CM1 CM2 AD1 */
#define A1_G_SKP 4u   /* IF EQL GRE LST */
#define A1_G_SHIFT 8u /* ZIN, SHR n */
#define A1_G_INT 16u  /* PCR STS IIE */
#define A1_G_IOX 32u
/* the conditional jumps JAP to JXN: a PLANC name alone behind one is a memory reference
 * (a1_jump_name; IR01) */
#define A1_G_JUMP 64u

typedef struct
{
    const char *name;
    unsigned word;
    a1_class cls;
    unsigned groups; /* A1_SUM: the A1_G_ bits */
} a1_mnemonic;

static const a1_mnemonic a1_table[] = {
    {"STZ", 0000000u, A1_MEM, 0},
    {"STA", 0004000u, A1_MEM, 0},
    {"STT", 0010000u, A1_MEM, 0},
    {"STX", 0014000u, A1_MEM, 0},
    {"STD", 0020000u, A1_MEM, 0},
    {"LDD", 0024000u, A1_MEM, 0},
    {"STF", 0030000u, A1_MEM, 0},
    {"LDF", 0034000u, A1_MEM, 0},
    {"MIN", 0040000u, A1_MEM, 0},
    {"LDA", 0044000u, A1_MEM, 0},
    {"LDT", 0050000u, A1_MEM, 0},
    {"LDX", 0054000u, A1_MEM, 0},
    {"ADD", 0060000u, A1_MEM, 0},
    {"SUB", 0064000u, A1_MEM, 0},
    {"AND", 0070000u, A1_MEM, 0},
    {"ORA", 0074000u, A1_MEM, 0},
    {"FAD", 0100000u, A1_MEM, 0},
    {"FSB", 0104000u, A1_MEM, 0},
    {"FMU", 0110000u, A1_MEM, 0},
    {"FDV", 0114000u, A1_MEM, 0},
    {"MPY", 0120000u, A1_MEM, 0},
    {"JMP", 0124000u, A1_MEM, 0},
    {"JPL", 0134000u, A1_MEM, 0},
    {"SAA", 0170400u, A1_CONST, 0},
    {"SAT", 0171000u, A1_CONST, 0},
    {"SAX", 0171400u, A1_CONST, 0},
    {"SAB", 0170000u, A1_CONST, 0},
    {"AAA", 0172400u, A1_CONST, 0},
    {"AAT", 0173000u, A1_CONST, 0},
    {"AAX", 0173400u, A1_CONST, 0},
    {"AAB", 0172000u, A1_CONST, 0},
    /* A1_SUM: the word plus every operand added in (section 7 of the measurements). Every
     * word bare and with "5": IM.. and IQ..; the symbols: IS.., IT.., IV.., AXS.. */
    {"COPY", 0146100u, A1_SUM, A1_G_REG | A1_G_COPY},
    {"SWAP", 0144000u, A1_SUM, A1_G_REG},
    {"RADD", 0146000u, A1_SUM, A1_G_REG},
    {"RSUB", 0146600u, A1_SUM, A1_G_REG},
    {"RAND", 0144400u, A1_SUM, A1_G_REG},
    {"REXO", 0145000u, A1_SUM, A1_G_REG},
    {"RORA", 0145400u, A1_SUM, A1_G_REG},
    {"RCLR", 0146100u, A1_SUM, A1_G_REG},
    {"RINC", 0146400u, A1_SUM, A1_G_REG},
    {"RDCR", 0146200u, A1_SUM, A1_G_REG},
    {"RDIV", 0141600u, A1_SUM, A1_G_REG},
    {"RMPY", 0141200u, A1_SUM, A1_G_REG},
    {"EXIT", 0146142u, A1_SUM, 0},
    {"IOF", 0150401u, A1_SUM, 0},
    {"ION", 0150402u, A1_SUM, 0},
    {"POF", 0150404u, A1_SUM, 0},
    {"PON", 0150410u, A1_SUM, 0},
    {"LBYT", 0142200u, A1_SUM, 0},
    {"SBYT", 0142600u, A1_SUM, 0},
    {"EXR", 0140600u, A1_SUM, 0},
    {"JAP", 0130000u, A1_SUM, A1_G_JUMP},
    {"JAN", 0130400u, A1_SUM, A1_G_JUMP},
    {"JAZ", 0131000u, A1_SUM, A1_G_JUMP},
    {"JAF", 0131400u, A1_SUM, A1_G_JUMP},
    {"JPC", 0132000u, A1_SUM, A1_G_JUMP},
    {"JNC", 0132400u, A1_SUM, A1_G_JUMP},
    {"JXZ", 0133000u, A1_SUM, A1_G_JUMP},
    {"JXN", 0133400u, A1_SUM, A1_G_JUMP},
    {"SKP", 0140000u, A1_SUM, A1_G_REG | A1_G_SKP},
    {"SHA", 0154400u, A1_SUM, A1_G_SHIFT},
    {"SHD", 0154200u, A1_SUM, A1_G_SHIFT},
    {"SHT", 0154000u, A1_SUM, A1_G_SHIFT},
    {"SAD", 0154600u, A1_SUM, A1_G_SHIFT},
    {"BSET", 0174000u, A1_SUM, 0},
    {"BSKP", 0175000u, A1_SUM, 0},
    {"BSTC", 0176000u, A1_SUM, 0},
    {"BSTA", 0176200u, A1_SUM, 0},
    {"BLDC", 0176400u, A1_SUM, 0},
    {"BLDA", 0176600u, A1_SUM, 0},
    {"BANC", 0177000u, A1_SUM, 0},
    {"BAND", 0177200u, A1_SUM, 0},
    {"BORC", 0177400u, A1_SUM, 0},
    {"BORA", 0177600u, A1_SUM, 0},
    {"IOX", 0164000u, A1_SUM, A1_G_IOX},
    {"MON", 0153000u, A1_SUM, 0},
    {"WAIT", 0151000u, A1_SUM, 0},
    {"TRA", 0150000u, A1_SUM, A1_G_INT},
    {"TRR", 0150100u, A1_SUM, A1_G_INT},
    {"MST", 0150300u, A1_SUM, A1_G_INT},
    {"MCL", 0150200u, A1_SUM, A1_G_INT},
    {"LRB", 0152600u, A1_SUM, 0},
    {"SRB", 0152402u, A1_SUM, 0},
    {"INIT", 0140134u, A1_SUM, 0},
    {"NLZ", 0151400u, A1_SUM, 0},
    {"DNZ", 0152000u, A1_SUM, 0},
    {"IRR", 0153600u, A1_SUM, 0},
    {"IRW", 0153400u, A1_SUM, 0},
    /* measured as ILL. REFERENCE(S), bare and with "5" (IM.., IQ..); NOSUCH is CH17 */
    {"NOSUCH", 0, A1_REF, 0},
    {"BCLR", 0, A1_REF, 0},
    {"BLD", 0, A1_REF, 0},
    {"LBIT", 0, A1_REF, 0},
    {"SBIT", 0, A1_REF, 0},
    {"IDENT", 0, A1_REF, 0},
    {"OPCOM", 0, A1_REF, 0},
    {"EXAM", 0, A1_REF, 0},
    {"DEPO", 0, A1_REF, 0},
    {"REX", 0, A1_REF, 0},
    {"SEX", 0, A1_REF, 0},
    {"TSET", 0, A1_REF, 0},
    {"CLEPT", 0, A1_REF, 0},
    {"CLNREENT", 0, A1_REF, 0},
    {"SETPT", 0, A1_REF, 0},
    {"LDATX", 0, A1_REF, 0},
    {"STATX", 0, A1_REF, 0},
    {"LDXTX", 0, A1_REF, 0},
    {"STXTX", 0, A1_REF, 0},
    {"LDDTX", 0, A1_REF, 0},
    {"STDTX", 0, A1_REF, 0},
    {"LDFTX", 0, A1_REF, 0},
    {"STFTX", 0, A1_REF, 0},
    {"LDTTX", 0, A1_REF, 0},
    {"STTTX", 0, A1_REF, 0},
    {"LDBTX", 0, A1_REF, 0},
    {"STBTX", 0, A1_REF, 0},
    {"RMCL", 0, A1_REF, 0},
    {"MOVEW", 0, A1_REF, 0},
    {"BFILL", 0, A1_REF, 0},
    {"MCLR", 0, A1_REF, 0},
    {"NOP", 0, A1_REF, 0},
    {"HALT", 0, A1_REF, 0},
    {"TSB", 0, A1_REF, 0},
    {"ADDC", 0, A1_REF, 0},
    {"SUBC", 0, A1_REF, 0},
    {"ANDC", 0, A1_REF, 0},
    {"ORAC", 0, A1_REF, 0},
    {"LDAC", 0, A1_REF, 0},
    {"STZTX", 0, A1_REF, 0},
    {"MINTX", 0, A1_REF, 0},
    {"BSTCTX", 0, A1_REF, 0},
    {"LBYTP", 0, A1_REF, 0},
    {"SBYTP", 0, A1_REF, 0},
    {"ENTER", 0, A1_REF, 0},
    {"LEAVE", 0, A1_REF, 0},
    {"CALL", 0, A1_REF, 0},
    {"RET", 0, A1_REF, 0},
    /* ILL. REFERENCE(S) alone on a "$*" line, one message for each line (tests/oracle100-fe
     * QP16, BUGS.md B25). Measured bare only; with an operand behind them they take the
     * operand shapes measured for the other words of this class (a1_not_an_instruction) */
    {"MOVBF", 0, A1_REF, 0},
    {"MOVB", 0, A1_REF, 0},
    {"PAN", 0, A1_REF, 0},
    {"PANC", 0, A1_REF, 0},
    {"ACTL", 0, A1_REF, 0},
    /* ND-500 register names: ILL. REFERENCE(S) bare and with ":= n", ":= 5", ":= zz" (not
     * declared), "+ 1", "=: m" behind them (tests/oracle100-fe FASM1 to FASM5; probes ZG2 to
     * ZG6 and ZG8, docs/measurements/inline-asm100-2026-10-18.md section 4) */
    {"W1", 0, A1_REF, 0},
    {"W2", 0, A1_REF, 0},
    {"ROT", 0, A1_INS, 0},
    {"STS", 0, A1_INS, 0}};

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

/* The kid of the line for one instruction. ivalue = word | kind << 16 | flags << 20, kind 0
 * a finished word, kind 1 a word whose operand is a PLANC name (kids[0], bound; the back end
 * works the displacement out); flags (kind 1): 1 I written, 2 ,X, 4 ,B, 8 "*". */
static void a1_emit(parser *p, fe_node *line, unsigned word, unsigned kind, unsigned flags,
                    fe_sym *y)
{
    fe_node *ins = node(p, N_DIRECTIVE);
    ins->ivalue = word | kind << 16 | flags << 20;
    if (kind == 1 || kind == 2 || kind == 3)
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
    unsigned disp; /* the numbers added, 16 bits; checked and cut to 8 bits at the end */
    int have;
    int numbers;  /* how many numbers were added into disp */
    int after_op; /* a "+", "-" or "*" behind a name or a number was the last part read */
    fe_sym *y;
    fe_sym *k; /* a CONSTANT as the operand (a1_mem_constant) */
    fe_sym *r; /* a routine of this module as the operand (a1_mem_routine) */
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

    if (m->have && !m->after_op && (**ps == '+' || **ps == '-'))
    {
        return a1_refuse(p, t, A1_NOT_MEASURED); /* "5 -3", "5+1": not measured */
    }
    r = a1_number(p, t, *ps, e, &v, &len);
    if (r)
    {
        return 1;
    }
    *ps += len;
    if (m->y != NULL && m->after_op)
    {
        /* "n+2", "n-1", "n*2", "n + 1": the number behind a name and a sign is dropped, the
         * word is that of "LDA n" (IO01, IO02, IO04 to IO06; real-compiler-faults.md 1.27) */
        m->after_op = 0;
        return 0;
    }
    if (m->have && (m->y != NULL || m->after_op))
    {
        return a1_refuse(p, t, A1_NOT_MEASURED); /* "n 5", "5+1": not measured here */
    }
    /* "LDA 5 5" adds the two numbers: LDA * 12B (IW12) */
    m->have = 1;
    m->numbers++;
    m->disp = (m->disp + v) & 0xFFFFu;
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
    if (m->have && m->y == NULL && m->after_op && z != NULL && z->kind == SY_VAR)
    {
        /* "LDA 5 + n" is the word of "LDA n": the number is dropped (IO49;
         * real-compiler-faults.md 1.27) */
        m->disp = 0;
        m->numbers = 0;
        m->after_op = 0;
        m->y = z;
        return 0;
    }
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
    if (z->kind == SY_CONST && z->has_value && !z->is_bool && z->real_def == NULL && !m->flag_i &&
        !m->flag_x && !m->flag_b && !m->star)
    {
        m->k = z; /* a1_mem_constant */
        m->have = 1;
        return 0;
    }
    if (z->kind == SY_ROUTINE && !z->std)
    {
        m->r = z; /* a1_mem_routine */
        m->have = 1;
        return 0;
    }
    if (z->kind != SY_VAR)
    {
        return a1_refuse(p, t,
                         "a constant without a value or a label as the operand of an "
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

/* Behind a sign and blanks [s, e): a number. */
static int a1_mem_sign_number(const char *s, const char *e)
{
    while (s < e && a1_is_blank(*s))
    {
        s++;
    }
    return s < e && a1_is_digit(*s);
}

/* Behind a sign and blanks [s, e): the name of a data-element. */
static int a1_mem_sign_name(parser *p, const char *s, const char *e)
{
    char w[64];
    fe_sym *z;

    while (s < e && a1_is_blank(*s))
    {
        s++;
    }
    if (s >= e || !a1_is_alpha(*s) || a1_word(s, e, w, sizeof w) >= sizeof w)
    {
        return 0;
    }
    z = lookup(p, w);
    return z != NULL && z->kind == SY_VAR;
}

/* A CONSTANT k alone behind a memory reference word: the real compiler takes it as a
 * value, the way an ordinary statement loads a constant (eval_const in the back end):
 *   - LDA k and ADD k with k in -128 to 127 are SAA k and AAA k (IE10: LDA k is 170403B,
 *     AXT5: ADD k is 172403B; AXTF k = 127 170577B, AXTD k = -5 170773B, AXTJ ADD k = -128
 *     172600B);
 *   - LDA k outside that range (AXTG 128, AXT7 300, AXTK -129) and STA k (AXTE, k = 3) are
 *     the word without I and the distance to a word of the list that holds k (044021B
 *     "LDA * 21", 004020B "STA * 20"); the back end writes it (format 102).
 * Not measured, refused: ADD k outside the range, another word with k outside the range,
 * flags, numbers or "*" with the constant, a constant behind a word of another class than
 * these. Returns 0 when made, else the line is over. */
static int a1_mem_constant(parser *p, const planc_token *t, unsigned base, const a1_memop *m,
                           fe_node *line)
{
    int32_t v = m->k->value;
    int small = v >= -128 && v <= 127;

    if (m->flag_i || m->flag_x || m->flag_b || m->star || m->numbers != 0 || m->y != NULL)
    {
        return a1_refuse(p, t, A1_NOT_MEASURED);
    }
    if (small && base == 0044000u)
    {
        a1_emit(p, line, 0170400u | ((unsigned)v & 0377u), 0, 0, NULL); /* SAA k */
        return 0;
    }
    if (small && base == 0060000u)
    {
        a1_emit(p, line, 0172400u | ((unsigned)v & 0377u), 0, 0, NULL); /* AAA k */
        return 0;
    }
    if (base == 0044000u || (small && base == 0004000u))
    {
        a1_emit(p, line, base, 2, 0, m->k);
        return 0;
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
    m.numbers = 0;
    m.after_op = 0;
    m.y = NULL;
    m.k = NULL;
    m.r = NULL;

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
        if (m.after_op && !a1_is_digit(c) && !a1_is_alpha(c))
        {
            return a1_refuse(p, t, A1_NOT_MEASURED); /* "n + *", "5 + ,X": not measured */
        }
        if (c == ',')
        {
            r = a1_mem_comma(p, t, &s, e, &m);
        }
        else if (c == '*')
        {
            s++;
            m.star = 1;
            m.after_op = m.y != NULL && s < e && a1_is_digit(*s); /* "n*2" (IO04) */
            if (m.y == NULL && m.k == NULL && m.numbers == 1 && s < e && a1_is_alpha(*s) &&
                !a1_is_blank(s[-2]) && a1_mem_sign_name(p, s, e))
            {
                /* "LDA 2*n" is the word of "LDA n", as "LDA 5 + n" is (AXTN, IO49) */
                m.after_op = 1;
            }
            r = 0;
        }
        else if ((c == '+' || c == '-') && m.y != NULL && s + 1 < e && a1_is_digit(s[1]))
        {
            /* "n+2", "n-1" (IO01, IO02, IO05) */
            s++;
            m.after_op = 1;
            r = a1_mem_number(p, t, &s, e, &m);
        }
        else if ((c == '+' || c == '-') && s + 1 < e && !a1_is_digit(s[1]) &&
                 ((m.y != NULL && a1_mem_sign_number(s + 1, e)) ||
                  (c == '+' && m.y == NULL && m.numbers == 1 && a1_mem_sign_name(p, s + 1, e))))
        {
            /* "n + 1" (IO06) and "5 + n" (IO49): the sign, then the number or the name */
            s++;
            m.after_op = 1;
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
    if (m.after_op)
    {
        return a1_refuse(p, t, A1_NOT_MEASURED); /* a sign at the end: not measured */
    }
    if (m.k != NULL)
    {
        return a1_mem_constant(p, t, base, &m, line);
    }
    if (m.r != NULL)
    {
        /*
         * RULE: a routine name as the operand of LDA, STA or ADD is the word JMP I to the
         * word of the list that holds the routine's entry address - the word the calls of
         * the routine use; the instruction's own code is not kept. Behind JPL it is JPL I to
         * that word, a call. The back end writes it (format 103, label the word).
         * WHY: PLANC-100 F, 0 diagnostics each (2026-12-24, real objects in
         * tests/nd100-golden): IO24 "LDA main" 125020B with LR 470 at the word, AU03 "LDA
         * dbl" 125020B with LR 460 (dbl's entry), AU04 "STA main", AU10 "ADD dbl" 125020B;
         * AU08 "dbl(3) =: m" then "LDA dbl": JPL I and JMP I to one word; AU11 two lines,
         * one word; AU09 "JPL dbl" 135020B.
         * LIMIT: those four words; another word, I, X, B, "*" or a number with the name
         * were not measured and are refused.
         */
        if (m.flag_i || m.flag_x || m.flag_b || m.star || m.numbers != 0 || m.y != NULL ||
            (base != 0044000u && base != 0004000u && base != 0060000u && base != 0134000u))
        {
            return a1_refuse(p, t, A1_NOT_MEASURED);
        }
        a1_emit(p, line, base == 0134000u ? 0134000u : 0124000u, 3, 0, m.r);
        return 0;
    }
    if (m.y != NULL)
    {
        a1_emit(p, line, base, 1, m.flag_i | m.flag_x << 1 | m.flag_b << 2 | m.star << 3, m.y);
        return 0;
    }
    if (m.numbers > 1 && m.disp > 0177u && m.disp < 0177600u)
    {
        return a1_error(p, t, PLANC_D_ILL_INSTRUCTION); /* "LDA 100 100" (AXS8) */
    }
    m.disp &= 0377u;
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
    unsigned sum = 0;
    size_t len = 0;
    int r;
    int sign = 1;

    if (s >= e)
    {
        a1_emit(p, line, m->word, 0, 0, NULL);
        return 0;
    }
    if (a1_is_alpha(*s))
    {
        /* A CONSTANT alone: its value, as a number ("AAA k" 172403B, "SAT k" 171003B with
         * k = 3: IE10, AXT6). A value outside -128 to 127, or a name in a sum, is not
         * measured. */
        char w[64];
        size_t n = a1_word(s, e, w, sizeof w);
        fe_sym *z = n < sizeof w ? lookup(p, w) : NULL;
        const char *q = s + n;
        while (q < e && a1_is_blank(*q))
        {
            q++;
        }
        if (z == NULL || z->kind != SY_CONST || !z->has_value || z->is_bool ||
            z->real_def != NULL || z->value < -128 || z->value > 127 || q < e)
        {
            return a1_refuse(p, t, A1_NOT_MEASURED);
        }
        a1_emit(p, line, m->word | ((unsigned)z->value & 0377u), 0, 0, NULL);
        return 0;
    }
    /* Numbers parted by blanks, "+" or "-" are added or taken away: "SAA 5 6" is SAA 13B,
     * "SAA 5 + 1", "SAA 5+1" SAA 6, "SAA 5-1" SAA 4, "SAA 5 - 6" SAA 377B (IW11, IN23 to IN25,
     * AXSC). The sum must lie in -200B to 177B: "SAA 100 + 100" and "SAA 177 + 177" are
     * ILL. INSTRUCTION/EXPRESSION (AXS7, AXSB). A "*" adds as a blank does (below). */
    for (;;)
    {
        r = a1_number(p, t, s, e, &v, &len);
        if (r)
        {
            return 1;
        }
        sum = sign > 0 ? sum + v : sum - v;
        s += len;
        while (s < e && a1_is_blank(*s))
        {
            s++;
        }
        if (s >= e)
        {
            break;
        }
        sign = 1;
        if (*s == '*' && !a1_is_blank(s[-1]) && s + 1 < e && a1_is_digit(s[1]))
        {
            /* "SAA 2*3" is SAA 5, "SAA 2*4" SAA 6, "SAA 1*2*3" SAA 6: a "*" between two
             * numbers adds them, as a blank does (IN26, AXT2, AXT3; "LDA 2*4" is LDA * 6,
             * AXT4). With blanks around it: not measured. */
            s++;
        }
        else if (*s == '+' || *s == '-')
        {
            sign = *s == '-' ? -1 : 1;
            s++;
            while (s < e && a1_is_blank(*s))
            {
                s++;
            }
            if (s >= e || !a1_is_digit(*s))
            {
                return a1_refuse(p, t, A1_NOT_MEASURED);
            }
        }
        else if (!a1_is_digit(*s))
        {
            return a1_refuse(p, t, A1_NOT_MEASURED);
        }
    }
    sum &= 0xFFFFu;
    if (sum > 0177u && sum < 0177600u)
    {
        return a1_error(p, t, PLANC_D_ILL_INSTRUCTION);
    }
    a1_emit(p, line, m->word | (sum & 0377u), 0, 0, NULL);
    return 0;
}

/* The operand symbols of the A1_SUM words, with their value and the group of words they were
 * measured behind (docs/measurements/inline-asm100-2026-10-18.md section 7). SHR is not here:
 * it takes the number behind it (a1_sum). */
typedef struct
{
    const char *name;
    unsigned value;
    unsigned group;
} a1_symbol;

static const a1_symbol a1_symbols[] = {
    /* the registers, IV01 to IV14 (343 words), IS02, IS03, IT05, IT06, IT22 to IT25, IT60 */
    {"DD", 01u, A1_G_REG},
    {"DP", 02u, A1_G_REG},
    {"DB", 03u, A1_G_REG},
    {"DL", 04u, A1_G_REG},
    {"DA", 05u, A1_G_REG},
    {"DT", 06u, A1_G_REG},
    {"DX", 07u, A1_G_REG},
    {"SD", 010u, A1_G_REG},
    {"SP", 020u, A1_G_REG},
    {"SB", 030u, A1_G_REG},
    {"SL", 040u, A1_G_REG},
    {"SA", 050u, A1_G_REG},
    {"ST", 060u, A1_G_REG},
    {"SX", 070u, A1_G_REG},
    /* COPY's flag words, IT07 to IT10 */
    {"CLD", 0100u, A1_G_COPY},
    {"CM1", 0200u, A1_G_COPY},
    {"CM2", 0600u, A1_G_COPY},
    {"AD1", 0400u, A1_G_COPY},
    /* SKP, IT40 to IT44, IS05, AXSA */
    {"IF", 0u, A1_G_SKP},
    {"EQL", 0u, A1_G_SKP},
    {"GRE", 01000u, A1_G_SKP},
    {"LST", 03000u, A1_G_SKP},
    /* the shifts, IT33, AXS1 */
    {"ZIN", 02000u, A1_G_SHIFT},
    /* TRA TRR MST MCL, IT54 to IT57, AXSA */
    {"PCR", 03u, A1_G_INT},
    {"STS", 01u, A1_G_INT},
    {"IIE", 05u, A1_G_INT}};

/* An octal number of an A1_SUM operand at s: digits 0 to 7 only, the value in *v and the
 * length in *len. Returns 0, or 1 when the form is not one that was measured (a sign, 8 or 9,
 * a letter or a point behind the digits: refused, the line is over). */
static int a1_sum_number(parser *p, const planc_token *t, const char *s, const char *e,
                         unsigned *v, size_t *len)
{
    size_t k = 0;
    unsigned x = 0;

    while (s + k < e && s[k] >= '0' && s[k] <= '7' && k < 7)
    {
        x = (x << 3) | (unsigned)(s[k] - '0');
        k++;
    }
    if (k == 0 || (s + k < e && !a1_is_blank(s[k])))
    {
        return a1_refuse(p, t, A1_NOT_MEASURED);
    }
    *v = x;
    *len = k;
    return 0;
}

/* The operand of a conditional jump (JAP to JXN) when it holds a PLANC name or a ",B":
 *   - a data-element alone ("JAP n") is made like "LDA n": the word with I (01000B) put in
 *     and the distance to the word of the list that holds the address of n (IR01: JAP n is
 *     131012B, JAZ n 131010B, JPC n 133006B at 530B to 534B, all reaching 542B, the word
 *     the LDA I, STA I .. of the lines before use). The I bit is ORed into the condition
 *     bits, so JAP n is the word of JAZ I n; the back end writes it that way.
 *   - "I" or ",X" with the name ("JAZ I n", "JAP n,X": AXTM, AXTL) and ",B" behind a number
 *     ("JAP 5,B" .. "JXN 5,B": IR02) are ILL. INSTRUCTION/EXPRESSION.
 * Returns 0 when made, 1 when the line is over (a message or a refusal), -1 when the operand
 * holds neither: a1_sum reads it. */
static int a1_jump_name(parser *p, const planc_token *t, const char *s, const char *e,
                        const a1_mnemonic *m, fe_node *line)
{
    const char *q = s;
    fe_sym *y = NULL;
    int flags = 0;
    int numbers = 0;

    for (;;)
    {
        char w[64];
        size_t n;

        while (q < e && a1_is_blank(*q))
        {
            q++;
        }
        if (q >= e)
        {
            break;
        }
        if (*q == ',')
        {
            n = a1_word(q + 1, e, w, sizeof w);
            if (n == 1 && (w[0] == 'X' || w[0] == 'B'))
            {
                if (w[0] == 'B' && y == NULL && numbers == 1)
                {
                    return a1_error(p, t, PLANC_D_ILL_INSTRUCTION); /* IR02 */
                }
                flags |= w[0] == 'X' ? 2 : 4;
                q += 1 + n;
                continue;
            }
            return y != NULL ? a1_refuse(p, t, A1_NOT_MEASURED) : -1;
        }
        if (a1_is_digit(*q))
        {
            while (q < e && a1_is_digit(*q))
            {
                q++;
            }
            numbers++;
            continue;
        }
        if (!a1_is_alpha(*q))
        {
            return y != NULL ? a1_refuse(p, t, A1_NOT_MEASURED) : -1;
        }
        n = a1_word(q, e, w, sizeof w);
        q += n;
        if (n == 1 && w[0] == 'I')
        {
            flags |= 1;
            continue;
        }
        {
            fe_sym *z = n < sizeof w ? lookup(p, w) : NULL;
            if (z == NULL || z->kind != SY_VAR || y != NULL)
            {
                return y != NULL ? a1_refuse(p, t, A1_NOT_MEASURED) : -1;
            }
            y = z;
        }
    }
    if (y == NULL)
    {
        return -1;
    }
    if (numbers != 0)
    {
        return a1_refuse(p, t, A1_NOT_MEASURED); /* "JAP n 5": not measured */
    }
    if (flags != 0)
    {
        return a1_error(p, t, PLANC_D_ILL_INSTRUCTION); /* AXTL, AXTM */
    }
    a1_emit(p, line, m->word, 1, 0, y);
    return 0;
}

/* A negative number behind a word of class A1_SUM at s ('-' and octal digits): measured
 * added like a positive one behind the words that are no shift ("IOF -1" 150400B, "EXIT -5"
 * 146135B, "WAIT -1" 150777B, "WAIT -200" 150600B, "IOF -201" 150200B: AXS6, AXT8, AXT9,
 * AXTA, AXTI), and as "SHR n" behind a shift ("SHA -1" 154577B, "SHA -5" 154573B: AXTB,
 * AXTH). Returns 0 and the amount to add in *add, the length in *len; 1 when refused (more
 * than 201B, or more than 100B behind a shift: not measured). */
static int a1_sum_negative(parser *p, const planc_token *t, const char *s, const char *e,
                           const a1_mnemonic *m, unsigned *add, size_t *len)
{
    unsigned v = 0;
    size_t k = 0;

    if (a1_sum_number(p, t, s + 1, e, &v, &k))
    {
        return 1;
    }
    if ((m->groups & A1_G_SHIFT) != 0)
    {
        if (v == 0 || v > 0100u)
        {
            return a1_refuse(p, t, A1_NOT_MEASURED);
        }
        *add = 0200u - v;
    }
    else
    {
        if (v == 0 || v > 0201u)
        {
            return a1_refuse(p, t, A1_NOT_MEASURED);
        }
        *add = 0u - v;
    }
    *len = k + 1;
    return 0;
}

/* An instruction of class A1_SUM: the word plus every operand, parted by blanks (IM.., IQ..,
 * IS.., IT.., IW13, IW21 to IW24, AXS1 to AXSF):
 *   - an octal number is added: "IOF 5" is 150406B, "WAIT 1000" is 152000B (the sum runs
 *     into the opcode), "COPY SA DD 5" 146156B. Measured up to 1000B; IOX up to 3777B, and
 *     "IOX 4000" is ILL. INSTRUCTION/EXPRESSION (AXS4). A greater number is refused.
 *   - a symbol of a1_symbols of a group of the word is added; the same one twice is added
 *     twice ("COPY SA DD DD" is 146152B, IW13).
 *   - "SHR n" adds 200B - n, n 0 to 100B ("SHA SHR 3" 154575B, "SHA SHR 0" 154600B, "SHA SHR
 *     100" 154500B: IT32, IT36, IT38, AXS1, AXS5, AXS9).
 *   - a word that is no symbol and no PLANC name is ILL. REFERENCE(S) ("COPY S0 DA", IT04).
 * The word keeps its low 16 bits. Returns 0 when made, else the line is over. */
static int a1_sum(parser *p, const planc_token *t, const char *s, const char *e,
                  const a1_mnemonic *m, fe_node *line)
{
    unsigned word = m->word;

    if ((m->groups & A1_G_JUMP) != 0)
    {
        int r = a1_jump_name(p, t, s, e, m, line);
        if (r >= 0)
        {
            return r;
        }
    }
    for (;;)
    {
        unsigned v = 0;
        size_t len = 0;

        while (s < e && a1_is_blank(*s))
        {
            s++;
        }
        if (s >= e)
        {
            break;
        }
        if (*s == '-' && s + 1 < e && a1_is_digit(s[1]) && (m->groups & A1_G_IOX) == 0)
        {
            const char *rest;
            if (word != m->word)
            {
                return a1_refuse(p, t, A1_NOT_MEASURED); /* measured as the only operand */
            }
            if (a1_sum_negative(p, t, s, e, m, &v, &len))
            {
                return 1;
            }
            rest = s + len;
            while (rest < e && a1_is_blank(*rest))
            {
                rest++;
            }
            if (rest < e)
            {
                return a1_refuse(p, t, A1_NOT_MEASURED); /* measured as the only operand */
            }
            word += v;
            s += len;
        }
        else if (a1_is_digit(*s))
        {
            if (a1_sum_number(p, t, s, e, &v, &len))
            {
                return 1;
            }
            if ((m->groups & A1_G_IOX) != 0 && v >= 04000u)
            {
                if (v == 04000u)
                {
                    return a1_error(p, t, PLANC_D_ILL_INSTRUCTION); /* AXS4 */
                }
                return a1_refuse(p, t, A1_NOT_MEASURED);
            }
            if ((m->groups & A1_G_IOX) == 0 && v > 01000u)
            {
                return a1_refuse(p, t, A1_NOT_MEASURED);
            }
            word += v;
            s += len;
        }
        else if (a1_is_alpha(*s))
        {
            char w[64];
            size_t n = a1_word(s, e, w, sizeof w);
            size_t i;
            const a1_symbol *y = NULL;

            s += n;
            if (n >= sizeof w)
            {
                return a1_refuse(p, t, A1_NOT_MEASURED);
            }
            if (lookup(p, w) != NULL)
            {
                /* a PLANC name behind these words, or one spelled as a symbol: not measured
                 * (the jumps with a name are in IR01, see BUGS.md A1) */
                return a1_refuse(p, t, A1_NOT_MEASURED);
            }
            if (strcmp(w, "SHR") == 0 && (m->groups & A1_G_SHIFT) != 0)
            {
                while (s < e && a1_is_blank(*s))
                {
                    s++;
                }
                if (s >= e || !a1_is_digit(*s))
                {
                    return a1_refuse(p, t, A1_NOT_MEASURED);
                }
                if (a1_sum_number(p, t, s, e, &v, &len))
                {
                    return 1;
                }
                if (v > 0100u)
                {
                    return a1_refuse(p, t, A1_NOT_MEASURED);
                }
                word += 0200u - v;
                s += len;
                continue;
            }
            for (i = 0; i < sizeof a1_symbols / sizeof a1_symbols[0]; i++)
            {
                if (strcmp(a1_symbols[i].name, w) == 0)
                {
                    y = &a1_symbols[i];
                    break;
                }
            }
            if (y == NULL)
            {
                if (strcmp(w, "S0") == 0 && (m->groups & A1_G_REG) != 0)
                {
                    return a1_error(p, t, PLANC_D_ILL_REFERENCE); /* IT04 */
                }
                return a1_refuse(p, t, A1_NOT_MEASURED);
            }
            if ((y->group & m->groups) == 0)
            {
                return a1_refuse(p, t, A1_NOT_MEASURED); /* "COPY SA DA ZIN" is an error: AXSA */
            }
            word += y->value;
        }
        else
        {
            return a1_refuse(p, t, A1_NOT_MEASURED);
        }
    }
    a1_emit(p, line, word & 0xFFFFu, 0, 0, NULL);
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
    case A1_SUM:
        return a1_sum(p, t, s, e, m, line);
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
