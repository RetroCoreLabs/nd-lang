/*
 * asm500.inc - a "$*" line for PLANC-500 G (BUGS.md A1), included by parse.c behind
 * asm100.inc (it uses that file's small helpers: a1_error, a1_refuse, a1_word ...).
 *
 * Every rule here is read from a probe run on the real PLANC-500 G, the real ND Linker B01
 * and the program run on nd500x (tests/oracle/pre ASM1 to ASM64 and ASN, ASE, ASB, ASZ, ASW,
 * ASO; the measurements and the odd things: docs/measurements/inline-asm500-2026-10-19.md and
 * -2026-10-21.md, docs/real-compiler-faults.md 1.29, 1.47, 1.48, 2.14, 2.36, 3.14b). The real
 * compiler has the whole ND-500 assembler inside; this file takes the forms that were
 * measured and refuses every other by name (fe_refuse), never drops one.
 *
 * Files: asm500_words.inc (which words the real assembler knows after which letter or
 * register, their operand counts, OPERATION NOT RECOGNIZED), asm500_expr.inc (the number
 * expression of an operand).
 *
 * THE LINE: instructions parted by ';'. An empty instruction is nothing, and so is a blank
 * in front of ';' (ASM24, ASM25, ASM28). Upper and lower case are the same (ASM23). A "$*"
 * with nothing behind it takes the next line (lexer.c, ASM13).
 *
 * THE INSTRUCTION - the shapes (each one is written to the assembler as text; the data-
 * elements in it are put in by the back end, the numbers are written here):
 *
 *   register   Wn | Hn | BYn  OP  OPERAND         n = 1 to 4
 *              OP: := =: + - * / AND OR XOR (ASM1, ASM6, ASM7, ASM22, ASM46, ASM48)
 *              OPERAND: a word register, a number expression, or a data-element. "=:" takes
 *              a data-element, or a number as the real compiler takes it (ASM53, ASP11).
 *   typed      W | H | BY | F | D  WORD  operands: every word of a5_typed_words for the
 *              letters its row allows (ASW01 to ASW54), also glued: WSTZ n
 *   reg word   Rn WORD operands: every word of a5_register_words (ASW55 to ASW101)
 *   no operand RET NOOP SETK ... (a5_noarg_words, ASZ01 to ASZ25)
 *   jump       GO label
 *   jump       IF cond GO label, IF K RET, cond one of the twenty of the table (a5_if_conditions;
 *              ST and -ST refused)   (ASM17, ASM31, ASM33 to
 *              ASM39); the label is declared with LABEL and stands in the routine
 *
 * An operand is a data-element (an INTEGER word, up to four in an instruction), a number
 * expression (asm500_expr.inc), or a register of the letter of the instruction.
 *
 * MESSAGES, one per line, the first mistake: OPERATION   NOT RECOGNIZED (asm500_words.inc),
 * MISSING OPERAND(S) and TOO MANY OPERANDS (the counts of the word), ILLEGAL EXPRESSION, BAD
 * OPERAND, BAD NUMBER, ATTEMPT TO DIVIDE BY ZERO (asm500_expr.inc), ILLEGAL REFERENCE(S),
 * OPERATION   UPON WRONG DATA TYPE, ILLEGAL GO DESTINATION (ASM15).
 *
 * loop       W LOOPI name,name,label and W LOOPD name,name,label   (ASL01, ASL02: short and
 *            long jump back); LOOPI and LOOPD of H, BY, F and D on data-elements of that type
 *            (ASP02 to ASP05); LOOP name,name,name,label of every letter (ASP01, ASP27)
 *
 * NOT BUILT, each refused by name: the loops with other
 * operands, IF ST GO, F and D
 * registers with a number, AND OR XOR or another letter (a5_float_form), the special registers but
 * TOS L B R HL LL ST1 THA CAD OTE1 OTE2 =: name and := name,
 * blanks inside a word, a BYTES data-element alone as an operand other than a module BYTES
 * from index 0 (built, ASP30; an element is SYNTAX ERROR IN GENERAL OPERAND, ASP29) (list:
 * BUGS.md A1).
 */


typedef enum
{
    A5_REG,
    A5_NUM,
    A5_NAME,
    A5_LABEL
} a5_kind;

typedef struct
{
    a5_kind kind;
    char text[16];   /* a register: its text in lower case; a number: "$n" */
    fe_sym *sym;     /* a name or a label */
    unsigned letter; /* a register: A5L_W, A5L_H, A5L_BY, A5L_F or A5L_D */
} a5_operand;

/* The most operands of one POLY line that are built: the words of the tables take four at
 * most; PLANC-500 G takes POLY with two to forty operands, each written in order (probes
 * ASP80 to ASP82, ASP109, ASP117, ASP122; more than forty is not measured). Each may be a
 * data-element (the IR statement holds forty, ir.h IR_ASM_MORE). */
#define A5_MAX_POLY_OPS 40

/* A number outside -128 to 127 in a place that is written to: PLANC-500 G writes it as a
 * constant of three bytes to 16 bits and of five beyond, whatever the type of the
 * instruction (probe ASP57: "W1 =: 500" CE, "W1 =: 70000" CF, "BY1 =: 500" CE,
 * "BY1 =: -200" CE, "H1 =: 70000" CF, "F1 =: 70000" CF, "D1 =: 500" CE, "W STZ -5000" CE,
 * "W MOVE n,-40000" CF). nd500-as sizes an unmarked constant by the type ("by1 =: $500" is
 * CD F4), so the size is written into the text: ":h" or ":w". A number from -128 to 127
 * stays as it is (one or two bytes, ASM53, ASP11, ASP24). */
static void a5_written_number(a5_operand *op)
{
    long v;
    size_t n;
    if (op->kind != A5_NUM)
    {
        return;
    }
    v = strtol(op->text + 1, NULL, 10);
    if (v >= -128 && v <= 127)
    {
        return;
    }
    n = strlen(op->text);
    snprintf(op->text + n, sizeof op->text - n, "%s", v >= -32768 && v <= 32767 ? ":h" : ":w");
}

/* A quote or '%' in the instruction (a5_instruction), and whether the instruction has come as
 * far as one of its operands (a5_operand_parse). The messages for a quote are measured where it
 * stands in an operand (probes ASP130, ASP138); a message given before any operand was reached,
 * with a quote in the instruction, is not measured and becomes a refusal by name. */
static int a5_quote_in_insn;
static int a5_operand_seen;
/* Set while an operand is looked at only to learn whether it is good (a5_plain_form): no
 * message and no refusal is given then, only the return value. */
static int a5_quiet;

/* The line is over with a refusal by name (2) or with a message (1). */
static int a5_refused(parser *p, const planc_token *t, const char *what)
{
    if (!a5_quiet)
    {
        a1_refuse(p, t, what);
    }
    return 2;
}

static int a5_message(parser *p, const planc_token *t, planc_diag_id id)
{
    if (a5_quiet)
    {
        return 1;
    }
    if (a5_quote_in_insn && !a5_operand_seen)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    a1_error(p, t, id);
    return 1;
}

/* "W", "H" or "BY": the size in bytes (4, 2, 1), else 0. */
static int a5_size_of(const char *w)
{
    return strcmp(w, "W") == 0 ? 4 : strcmp(w, "H") == 0 ? 2 : strcmp(w, "BY") == 0 ? 1 : 0;
}

/* "W2", "H1", "BY4": the size and *reg = 1 to 4, else 0. */
static int a5_register(const char *w, int *reg)
{
    size_t n = strlen(w);
    char sort[4];
    if (n < 2 || w[n - 1] < '1' || w[n - 1] > '4' || n - 1 >= sizeof sort)
    {
        return 0;
    }
    memcpy(sort, w, n - 1);
    sort[n - 1] = 0;
    *reg = w[n - 1] - '0';
    return a5_size_of(sort);
}

static const char *a5_skip(const char *s, const char *e)
{
    while (s < e && a1_is_blank(*s))
    {
        s++;
    }
    return s;
}

static const char *a5_trim_end(const char *s, const char *e)
{
    while (e > s && a1_is_blank(e[-1]))
    {
        e--;
    }
    return e;
}

#include "asm500_words.inc"

#include "asm500_expr.inc"

/* One operand [s, e), trimmed; letter is the register letter the place takes (A5L_W ...), 0
 * when the caller does not know it (a5_expression). Returns 0 (done), 1 (a message was given:
 * the line is over) or 2 (refused by name: the line is over). */
static int a5_operand_parse(parser *p, const planc_token *t, const char *s, const char *e,
                            unsigned letter, a5_operand *op)
{
    char word[40];
    size_t wn;
    int reg = 0;
    a5_val val;
    int rc;

    op->sym = NULL;
    op->text[0] = 0;
    op->letter = 0; /* set below for a register only; every field has a value (valgrind
                     * found a5_word_form's AREMB test reading it unset for a number) */
    a5_operand_seen = 1;
    if (s >= e)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    wn = a1_word(s, e, word, sizeof word);
    if (wn && wn < sizeof word && s + wn == e && (a1_is_alpha(*s) || *s == '_') &&
        a5_register_bit(word, &reg))
    {
        /* a register as an operand is written "rN" to the assembler (ASM11, ASM45, ASM47,
         * ASM16); the callers decide which sorts they take */
        op->kind = A5_REG;
        op->letter = a5_register_bit(word, &reg);
        snprintf(op->text, sizeof op->text, "r%d", reg);
        return 0;
    }
    rc = a5_expression(p, t, s, e, letter, &val);
    if (rc)
    {
        return rc;
    }
    if (val.kind == 0)
    {
        op->kind = A5_NUM;
        snprintf(op->text, sizeof op->text, "$%d", (int)(int32_t)val.v);
        return 0;
    }
    op->kind = val.kind == 2 ? A5_LABEL : A5_NAME;
    op->sym = val.sym;
    return 0;
}


/* Builds the node of one instruction: text = the template the back end fills in (%1 and %2
 * the data-elements, %L the label), kids = the data-elements in order, sym = the label. */
static fe_node *a5_node(parser *p, const char *text, const a5_operand *ops, int nops)
{
    fe_node *ins = node(p, N_DIRECTIVE);
    size_t n = strlen(text) + 1;
    char *copy = fe_alloc(p->res, n);
    int k;
    memcpy(copy, text, n);
    ins->text = copy;
    for (k = 0; k < nops; k++)
    {
        if (ops[k].kind == A5_NAME)
        {
            fe_node *o = node(p, N_NAME);
            o->sym = ops[k].sym;
            o->type = ops[k].sym->type;
            add(p, ins, o);
        }
        else if (ops[k].kind == A5_LABEL)
        {
            ins->sym = ops[k].sym;
        }
    }
    return ins;
}

/* What the three forms of one inline instruction share: the parser, the token, the line the
 * instruction is added to and the end of the instruction text. */
typedef struct
{
    parser *p;
    const planc_token *t;
    fe_node *line;
    const char *e;
} a5_ctx;

/* The condition of "IF cond GO / RET", r after the IF: the condition in upper case into cond
 * (cap bytes) and *rest = behind it and its blanks. 1 when it is one of the twenty of the real
 * table, 0 when it is not (the caller refuses). */
static int a5_if_condition(const char *r, const char *e, char *cond, size_t cap, const char **rest)
{
    size_t cn = 0;
    size_t i;
    int found = 0;
    while (r + cn < e && !a1_is_blank(r[cn]) && cn + 1 < cap)
    {
        cond[cn] = a1_upper(r[cn]);
        cn++;
    }
    cond[cn] = 0;
    for (i = 0; i < sizeof a5_if_conditions / sizeof a5_if_conditions[0]; i++)
    {
        found |= strcmp(cond, a5_if_conditions[i]) == 0;
    }
    *rest = a5_skip(r + cn, e);
    return found;
}

/* "GO label" or "IF cond GO label" or "IF K RET"; r is after the first word. 0, 1 or 2 as for
 * a5_instruction. ST and -ST are in the real table but nd500-as does not know them. */
static int a5_branch(const a5_ctx *ctx, const char *w1, const char *r)
{
    parser *p = ctx->p;
    const planc_token *t = ctx->t;
    fe_node *line = ctx->line;
    const char *e = ctx->e;
    char w2[40];
    char buf[160];
    a5_operand op[2];
    size_t n2;
    int rc;

    const char *lab;
    int has_cond = 0;
    char cond[8];
    if (w1[0] == 'I')
    {
        has_cond = 1;
        if (!a5_if_condition(r, e, cond, sizeof cond, &r) || strcmp(cond, "ST") == 0 ||
            strcmp(cond, "-ST") == 0)
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        n2 = a1_word(r, e, w2, sizeof w2);
        if (n2 == 3 && strcmp(w2, "RET") == 0 && strcmp(cond, "K") == 0)
        {
            /* IF K RET: no label; a word or a number behind it is TOO MANY OPERANDS */
            r = a5_skip(r + 3, e);
            if (r < e)
            {
                return a1_is_alpha(*r) || a1_is_digit(*r)
                           ? a5_message(p, t, PLANC_D_TOO_MANY_OPERANDS)
                           : a5_refused(p, t, A1_NOT_MEASURED);
            }
            add(p, line, a5_node(p, "if k ret", NULL, 0));
            return 0;
        }
        if (n2 != 2 || strcmp(w2, "GO") != 0)
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        r = a5_skip(r + 2, e);
    }
    lab = r;
    if (lab >= e)
    {
        return a5_message(p, t, PLANC_D_MISSING_OPERANDS); /* "GO", "IF = GO" */
    }
    if (a1_is_digit(*lab))
    {
        return a5_message(p, t, PLANC_D_ILLEGAL_GO_DESTINATION);
    }
    rc = a5_operand_parse(p, t, lab, e, 0, &op[0]);
    a5_operand_seen = 0; /* a quote behind GO is not measured */
    if (rc)
    {
        return rc;
    }
    if (op[0].kind != A5_LABEL)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    if (has_cond)
    {
        char *q;
        for (q = cond; *q; q++)
        {
            *q = (char)(*q | 0x20);
        }
        snprintf(buf, sizeof buf, "if %s go %%L", cond);
    }
    else
    {
        snprintf(buf, sizeof buf, "go %%L");
    }
    add(p, line, a5_node(p, buf, op, 1));
    return 0;
}

/* "Wn OP operand": size is the size of the register named by the first word w1 (n1 characters);
 * r is after it. 0, 1 or 2 as for a5_instruction. */
static int a5_register_form(const a5_ctx *c, char *w1, size_t n1, int size, const char *r)
{
    parser *p = c->p;
    const planc_token *t = c->t;
    fe_node *line = c->line;
    const char *e = c->e;
    char w2[40];
    char buf[160];
    a5_operand op[2];
    size_t n2;
    int rc;
    int k;

    char opn[8];
    size_t on = 0;
    int is_store;
    int is_move;
    if (r < e && (*r == '+' || *r == '-' || *r == '*' || *r == '/'))
    {
        opn[on++] = *r++;
    }
    else if (r + 1 < e && ((r[0] == ':' && r[1] == '=') || (r[0] == '=' && r[1] == ':')))
    {
        opn[on++] = r[0];
        opn[on++] = r[1];
        r += 2;
    }
    else
    {
        n2 = a1_word(r, e, w2, sizeof w2);
        if (n2 && n2 < sizeof w2 &&
            (strcmp(w2, "AND") == 0 || strcmp(w2, "OR") == 0 || strcmp(w2, "XOR") == 0) &&
            (r + n2 >= e || a1_is_blank(r[n2])))
        {
            for (k = 0; k < (int)n2; k++)
            {
                opn[on++] = (char)(w2[k] | 0x20);
            }
            r += n2;
        }
    }
    opn[on] = 0;
    if (!on && size == 4 && r < e && (r[0] == ':' || r[0] == '='))
    {
        /* ": =" and "= :" with blanks between the two characters after a W register are
         * OPERATION NOT RECOGNIZED on the real compiler (ASP32: "W1 : = n", "W1 = : m") */
        const char *q = r + 1;
        while (q < e && a1_is_blank(*q))
        {
            q++;
        }
        if (q > r + 1 && q < e && *q == (r[0] == ':' ? '=' : ':'))
        {
            return a5_message(p, t, PLANC_D_OPERATION_NOT_RECOGNIZED);
        }
    }
    if (!on)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    is_store = strcmp(opn, "=:") == 0;
    is_move = strcmp(opn, ":=") == 0;

    rc = a5_operand_parse(p, t, a5_skip(r, e), e, a5_register_bit(w1, &k), &op[0]);
    if (rc)
    {
        return rc;
    }
    /* A number as the place of "=:" is taken as the real compiler takes it: the object has the
     * instruction with the constant where the place should be (ASM53, ASP11: "W1 =: 5" is 20 05;
     * docs/real-compiler-faults.md 1.29). nd500-as assembles "w1 =: $5" to those bytes, with a
     * warning, from pcc-nd500 commit 40aba44; an older nd500-as stops with "Operand 1 - invalid
     * type". */
    if (op[0].kind == A5_LABEL || (is_store && op[0].kind != A5_NAME && op[0].kind != A5_NUM))
    {
        return a5_refused(p, t,
                          "an operand of an inline assembly line that is not a number, "
                          "a register or a data-element (BUGS.md A1)");
    }
    if (op[0].kind == A5_REG && size == 4 && is_move &&
        (op[0].letter == A5L_F || op[0].letter == A5L_D))
    {
        /* "W1 := F2": WRONG REGISTER TYPE on the real compiler (ASP22); other operators with
         * an F or D register are not measured */
        return a5_message(p, t, PLANC_D_WRONG_REGISTER_TYPE);
    }
    if (op[0].kind == A5_REG && (size != 4 || op[0].letter != A5L_W))
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    for (k = 0; k < (int)n1; k++)
    {
        w1[k] = (char)(w1[k] | 0x20);
    }
    if (is_store)
    {
        a5_written_number(&op[0]); /* "W1 =: 500", "BY1 =: -200", "H1 =: 70000" (probe ASP57) */
    }
    snprintf(buf, sizeof buf, "%s %s %s", w1, opn, op[0].kind == A5_NAME ? "%1" : op[0].text);
    add(p, line, a5_node(p, buf, op, 1));
    return 0;
}

/*
 * "Fn OP operand" and "Dn OP operand" (probes tests/oracle/pre ASP12, ASP13)
 *
 * Rule: OP is := =: + - * /; the operand is a data-element (REAL for F, REAL8 for D: the
 *   lowering checks the type) or, with := and +, a register of the same letter (F3 := F2,
 *   D3 + D2). Written to the assembler as it stands: "f1 + %1", "d3 := r2".
 * Evidence: ASP12 lines 9 to 11, 13 to 17, 19 to 21 (F, REAL); ASP13 the same lines (D,
 *   REAL8); both run on nd500x and print 3.750 0.833 1.667 as the real build does.
 *   A number with := + - * / (probes ASP18, ASP19): the machine takes it as a whole number
 *   and turns it into the float (F1 := 3 ... prints 6.000; F1 := -3, F1 * 40, F1 + -32
 *   prints -152.000), one byte for -32 to 31 and more for others (ASP19: 40 and 100 take
 *   two), as for the W registers.
 *   A register of another letter after any OP is WRONG REGISTER TYPE (ASP22, ASP23).
 *   AND OR XOR with any operand is OPERATION NOT RECOGNIZED (ASP25).
 *   A data-element named R is SYNTAX ERROR IN GENERAL OPERAND after every OP (the real
 *   compiler reads the name as the register R; ASP06, ASP07, ASP89, ASP90;
 *   docs/real-compiler-faults.md 2.45).
 */
static int a5_float_form(const a5_ctx *c, char *w1, size_t n1, unsigned letter, const char *r)
{
    const char *e = c->e;
    char opn[4];
    char buf[160];
    a5_operand op[1];
    size_t k;
    int rc;
    if (r < e && (*r == '+' || *r == '-' || *r == '*' || *r == '/'))
    {
        opn[0] = *r++;
        opn[1] = 0;
    }
    else if (r + 1 < e && ((r[0] == ':' && r[1] == '=') || (r[0] == '=' && r[1] == ':')))
    {
        opn[0] = r[0];
        opn[1] = r[1];
        opn[2] = 0;
        r += 2;
    }
    else if ((r + 3 <= e && (r + 3 == e || r[3] == ' ' || r[3] == '\t') &&
              (strncmp(r, "AND", 3) == 0 || strncmp(r, "XOR", 3) == 0)) ||
             (r + 2 <= e && (r + 2 == e || r[2] == ' ' || r[2] == '\t') && strncmp(r, "OR", 2) == 0))
    {
        /* AND OR XOR on an F or D register, with any operand, is OPERATION NOT RECOGNIZED on
         * the real compiler (ASP25: "F1 AND q", "F1 OR q", "F1 XOR q", "D1 AND d", "F1 AND F2",
         * "F1 AND 3") */
        return a5_message(c->p, c->t, PLANC_D_OPERATION_NOT_RECOGNIZED);
    }
    else
    {
        return a5_refused(c->p, c->t, A1_NOT_MEASURED);
    }
    rc = a5_operand_parse(c->p, c->t, a5_skip(r, e), e, letter, &op[0]);
    if (rc)
    {
        return rc;
    }
    if (op[0].kind == A5_REG)
    {
        /* a register of the same letter with every OP: := + (ASP12, ASP13), * - / =: (ASP20:
         * "F1 * F2", "F1 =: F3", the same with D; one byte of operand each) */
        if (op[0].letter != letter)
        {
            /* a register of another letter is WRONG REGISTER TYPE on the real compiler after
             * every OP (ASP22: "F1 * D2", "F1 := W2", "D1 + F2"; ASP23: "F1 - D2", "F1 / W2",
             * "D1 =: F2", "F1 =: W3") */
            return a5_message(c->p, c->t, PLANC_D_WRONG_REGISTER_TYPE);
        }
    }
    else if (op[0].kind == A5_NUM)
    {
        /* "F1 =: 5", "D1 =: 6": the object has the constant where the place should be, as for
         * the W registers (ASP21; ASM53, docs/real-compiler-faults.md 1.29); one byte for -32
         * to 31, two for others (ASP24: "F1 =: 40", "D1 =: -100"), as after := */
    }
    else if (op[0].kind != A5_NAME)
    {
        return a5_refused(c->p, c->t, A1_NOT_MEASURED);
    }
    for (k = 0; k < n1; k++)
    {
        w1[k] = (char)(w1[k] | 0x20);
    }
    if (strcmp(opn, "=:") == 0)
    {
        a5_written_number(&op[0]); /* "F1 =: 70000", "D1 =: 500" (probe ASP57) */
    }
    snprintf(buf, sizeof buf, "%s %s %s", w1, opn, op[0].kind == A5_NAME ? "%1" : op[0].text);
    add(c->p, c->line, a5_node(c->p, buf, op, 1));
    return 0;
}

/* Instructions of one word that take no operand (each given with an operand is TOO MANY
 * OPERANDS on the real compiler: probes of docs/measurements/inline-asm500-2026-10-21.md). */
static const char *const a5_noarg_words[] = {
    "RET", "RETK", "RETB", "RETBK", "RETD", "RETT", "NOOP", "SETK", "CLRK", "SOLO",  "TUTTI",
    "BP",  "PCC",  "DCC",  "DMON",  "PMON", "DMOF", "PMOF", "CPGU", "CWIP", "PCTSB", "DCTSB"};

/* "NOOP": the word alone; behind it a word or a number is TOO MANY OPERANDS. */
static int a5_noarg_form(const a5_ctx *c, char *w1, size_t n1, const char *r)
{
    char buf[40];
    size_t k;
    if (r < c->e)
    {
        if (a1_is_alpha(*r) || a1_is_digit(*r))
        {
            return a5_message(c->p, c->t, PLANC_D_TOO_MANY_OPERANDS);
        }
        return a5_refused(c->p, c->t, A1_NOT_MEASURED);
    }
    for (k = 0; k < n1; k++)
    {
        buf[k] = (char)(w1[k] | 0x20);
    }
    buf[n1] = 0;
    add(c->p, c->line, a5_node(c->p, buf, NULL, 0));
    return 0;
}

/* The operands of an instruction of the word tables: r is the text behind the word. They are met
 * from the left, as the real compiler meets them (probes Pq01 to Pq17 of the measurement file): an
 * operand beyond the most the word takes is TOO MANY OPERANDS before it is looked at, an empty one
 * is ILLEGAL EXPRESSION, a bad one gives its own message, and fewer than the word needs is
 * MISSING OPERAND(S) once the list has ended. letter: the letter of a typed word whose places
 * all take that letter (a5_word_form), else 0; a register of another letter there is WRONG
 * REGISTER TYPE where it is met, before any mistake in a later operand (probes ASP132: "H MOVE
 * W1,zz", "H MOVE W1,8B", "H MOVE W1,n+1"; ASP138: "H MOVE W1,'A'", "H MOVE W1,1x", "H MOVE
 * W1,n+"; while "H MOVE zz,W1" is ILLEGAL REFERENCE(S), "H MOVE 8B,W1" BAD NUMBER). Returns 0,
 * 1 or 2 as a5_instruction; *nops is the count. */
static int a5_operand_list(const a5_ctx *c, const a5_vocab *v, const char *r, unsigned letter,
                           a5_operand *op, int *nops)
{
    parser *p = c->p;
    const planc_token *t = c->t;
    const char *e = c->e;
    int k = 0;

    r = a5_skip(r, e);
    while (r < e || (k > 0 && r == e && e[-1] == ','))
    {
        const char *q = r;
        const char *last;
        int depth = 0;
        int rc;
        while (q < e && !(*q == ',' && depth == 0))
        {
            depth += *q == '(' ? 1 : *q == ')' ? -1 : 0;
            q++;
        }
        if (k >= v->max_ops)
        {
            return a5_message(p, t, PLANC_D_TOO_MANY_OPERANDS);
        }
        if (k >= (strcmp(v->name, "POLY") == 0 ? A5_MAX_POLY_OPS : 4))
        {
            return a5_refused(p, t,
                              "an inline assembly instruction with more than four operands, or "
                              "more than forty for POLY (BUGS.md A1)");
        }
        last = a5_trim_end(a5_skip(r, q), q);
        if (a5_skip(r, q) >= last)
        {
            return a5_message(p, t, PLANC_D_ILLEGAL_EXPRESSION);
        }
        rc = a5_operand_parse(p, t, a5_skip(r, q), last, letter, &op[k]);
        if (rc)
        {
            return rc;
        }
        if (letter && op[k].kind == A5_REG && op[k].letter != letter)
        {
            return a5_message(p, t, PLANC_D_WRONG_REGISTER_TYPE);
        }
        k++;
        if (q >= e)
        {
            break;
        }
        r = q + 1;
    }
    if (k < v->min_ops)
    {
        return a5_message(p, t, PLANC_D_MISSING_OPERANDS);
    }
    *nops = k;
    return 0;
}

/* The text of an instruction of the word tables: "w stz %1", "w1 clr", "h add3 %1,r2,$5". */
static void a5_word_text(char *buf, size_t cap, const char *first, const char *word,
                         const a5_operand *op, int nops)
{
    size_t at = 0;
    int k;
    int names = 0;
    size_t i;
    at += (size_t)snprintf(buf + at, cap - at, "%s %s", first, word);
    for (i = 0; buf[i]; i++)
    {
        buf[i] = (char)((buf[i] >= 'A' && buf[i] <= 'Z') ? buf[i] | 0x20 : buf[i]);
    }
    for (k = 0; k < nops && at + 12 < cap; k++)
    {
        if (op[k].kind == A5_NAME)
        {
            names++;
            at += (size_t)snprintf(buf + at, cap - at, "%s%%%d", k ? "," : " ", names);
        }
        else
        {
            at += (size_t)snprintf(buf + at, cap - at, "%s%s", k ? "," : " ", op[k].text);
        }
    }
}

/* A register as operand k (from 0) of a 1987 word, as PLANC-500 G answers it: 1 taken,
 * 2 WRONG REGISTER TYPE, 3 not measured (refused by name), 0 not a 1987 word. Measured:
 *   W PLCCN W in every place (ASP74 "W PLCCN W1,W2,W3"); W NCPLC W in place 2 ("aa,W4,bb");
 *   BY WHOLE W in every place (ASP76 "W1,W2,W3"), BY in every place WRONG (ASP74, ASP78);
 *   BY RHOLE place 3: W taken (ASP76), BY WRONG (ASP74); BY MHOLE place 1: W taken (ASP76),
 *   BY WRONG (ASP74); BY SSMOV places 1 and 2: BY taken, W WRONG; place 3: W taken, BY
 *   WRONG (ASP78, ASP79).
 * Probe ASP126 (every letter in every place of each word, PLANC-500 G): a W register is taken
 * in every place of all six words but places 1 and 2 of SSMOV (WRONG); a BY register only in
 * places 1 and 2 of SSMOV, WRONG in every other place of every word; an H, F or D register is
 * WRONG REGISTER TYPE in every place. The W places first met there (NCPLC 1 and 3, RHOLE 1
 * and 2, MHOLE 2 and 3) are written as in the other places (probe ASP136, the real object). */
static int a5_1987_register(const char *w2, int k, unsigned letter)
{
    static const struct
    {
        const char *word;
        unsigned char w_ok;    /* bit k: a W register taken in place k */
        unsigned char by_ok;   /* bit k: a BY register taken */
        unsigned char w_bad;   /* bit k: a W register is WRONG REGISTER TYPE */
        unsigned char by_bad;  /* bit k: a BY register is WRONG REGISTER TYPE */
    } rows[] = {{"PLCCN", 7, 0, 0, 7}, {"NCPLC", 7, 0, 0, 7}, {"WHOLE", 7, 0, 0, 7},
                {"RHOLE", 7, 0, 0, 7}, {"MHOLE", 7, 0, 0, 7}, {"SSMOV", 4, 3, 3, 4}};
    size_t i;
    unsigned bit = 1u << k;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        if (strcmp(rows[i].word, w2) == 0)
        {
            if (letter == A5L_W)
            {
                return (rows[i].w_ok & bit) ? 1 : (rows[i].w_bad & bit) ? 2 : 3;
            }
            if (letter == A5L_BY)
            {
                return (rows[i].by_ok & bit) ? 1 : (rows[i].by_bad & bit) ? 2 : 3;
            }
            return 2; /* H, F, D: WRONG REGISTER TYPE in every place (ASP126) */
        }
    }
    return 0;
}

/* The string and block words, whose places take addresses and counts rather than values of the
 * letter of the instruction: a register of another letter there was not measured. */
static int a5_string_word(const char *w)
{
    static const char *const words[] = {"SMVTR", "SMVTU", "SCOTR", "SCOPT",  "SSCAN", "SSPAN",
                                        "SMOVE", "SMOVN", "BMOVE", "BLADDR", "RLADDR"};
    return a5_in_list(words, sizeof words / sizeof words[0], w);
}

/* "TYPE WORD operands" and "Rn WORD operands" for a word of the tables (a5_typed_words,
 * a5_register_words). first is the letter or the register as written (upper case), letter its bit,
 * v the entry, w2 the word, r the text behind it. A register operand must have the letter of
 * the instruction; a label, and the loops, are refused by name. 0, 1 or 2 as a5_instruction. */
static int a5_word_form(const a5_ctx *c, const char *first, unsigned letter, const a5_vocab *v,
                        const char *w2, const char *r)
{
    a5_operand op[A5_MAX_POLY_OPS];
    char buf[1024]; /* POLY of forty operands: "f1 poly %1,...,%40" (A5_MAX_POLY_OPS) */
    int nops = 0;
    int k;
    int rc;

    /* W LOOPI and W LOOPD with a label behind two data-elements: the same instruction as a
     * FOR loop, an opcode, the two operands and a jump counted from the first byte of the
     * instruction (probe tests/oracle/pre ASL01 on PLANC-500 G: "W LOOPI n,m,top" is BF,
     * the operands, -6B; "W LOOPD" is FD 25, ..., -7B). The jump pass sizes it as the
     * loops it makes itself (src/planc/be-nd500/jumps.c). LOOP of every letter with three
     * data-elements and a label: W (ASP01), H BY F D (ASP27: two bytes of opcode each, as
     * W). Other operands are not measured. */
    int is_loop = strcmp(w2, "LOOPI") == 0 || strcmp(w2, "LOOPD") == 0;
    int is_loop4 = strcmp(w2, "LOOP") == 0;
    /* The letter every place takes, for a typed word ("H MOVE", "W STZ", "F MOVE": not after a
     * register, "W1 CLR"), and not for the words whose places take other letters or were not
     * measured so: the loops, POLY, the 1987 words, the string words, the conversions. */
    size_t fl = strlen(first);
    unsigned place_letter =
        (fl && !a1_is_digit(first[fl - 1]) && !is_loop && !is_loop4 && strcmp(w2, "POLY") != 0 &&
         !a5_1987_register(w2, 0, A5L_W) && !a5_string_word(w2) && !strstr(w2, "CONV") &&
         !strstr(w2, "CONR"))
            ? letter
            : 0u;
    rc = a5_operand_list(c, v, r, place_letter, op, &nops);
    if (rc)
    {
        return rc;
    }
    if (is_loop || is_loop4)
    {
        /* LOOPI and LOOPD of every letter (H, BY, F, D as W: probes ASP02 to ASP05) and LOOP
         * with three data-elements (ASP01): the opcode, the data-elements and the jump */
        int want = is_loop4 ? 4 : 3;
        int k2;
        char lw[4];
        for (k2 = 0; first[k2] && k2 < 3; k2++)
        {
            lw[k2] = (char)(first[k2] - 'A' + 'a');
        }
        lw[k2] = 0;
        if (nops != want || op[want - 1].kind != A5_LABEL)
        {
            return a5_refused(c->p, c->t,
                              "LOOPI, LOOPD or LOOP with operands other than data-elements "
                              "and a label (not measured, BUGS.md A1)");
        }
        {
            /* A register or a number in place of a data-element, as measured on PLANC-500 G
             * (each register is one byte; a number the short constant of the place, one byte
             * from -32 to 31, two to -128 and 127). For each place, the letters each kind of
             * operand was measured with:
             * - LOOPI and LOOPD: a register as the counter or as the limit, every letter
             *   (ASP38 "W LOOPI W1,m,t3"; ASP52 to ASP55 "H LOOPI H1,m,t2" and the same for
             *   BY F D; ASP56 "W LOOPI n,W2,t1", "H LOOPI hn,H2,t1"; ASP59 "BY LOOPI q,BY2,t1",
             *   "F LOOPI x,F2,t1", "D LOOPD y,D2,t1"); a number from -32 to 31 as the
             *   counter or the limit, every letter (ASP38 "W LOOPI n,5,t1", ASP52 to ASP55
             *   "H LOOPD n,6,t3", ASP56 "W LOOPI 3,m,t1", ASP59 "H LOOPI 3,h,t1",
             *   "BY LOOPD 3,q,t1", "F LOOPI 3,x,t1", "D LOOPI 3,y,t1"); 100 as the limit for
             *   W H F D (ASP38 "W LOOPI n,100,t2", ASP68 "H LOOPI h,100,t1", "F LOOPI
             *   x,100,t1", "D LOOPD y,100,t1") and as the counter for W (ASP68 "W LOOPI
             *   100,m,t1"); any number as the limit of a W loop (ASP38);
             * - LOOP: a register as the count, the step and the limit, every letter (ASP56
             *   "W LOOP W1,k,m,t1", "W LOOP n,k,W2,t1"; ASP59 "H LOOP H1,2,H2,t1",
             *   "F LOOP F1,2,F2,t1", "W LOOP n,W3,m,t1"; ASP68 "BY LOOP BY1,2,BY2,t1",
             *   "D LOOP D1,2,D2,t1", "H LOOP h,H3,5,t1" and the same for BY F D); a number
             *   from -32 to 31 as the step and the limit, every letter (ASP56
             *   "W LOOP n,2,m,t1", "W LOOP n,k,5,t1"; ASP59 "BY LOOP q,2,5,t1",
             *   "D LOOP y,2,5,t1"; ASP68 "H LOOP h,2,5,t1", "F LOOP x,2,5,t1"); 100 as the
             *   step for W (ASP68 "W LOOP n,100,m,t1").
             * - Any number, measured 2026-12-11 (probes ASP72, ASP73, the real object byte for
             *   byte): one byte from -32 to 31, two to -128 and 127, three to 16 bits, five
             *   beyond, whatever the letter, as in the places the typed words write to
             *   (a5_written_number puts ":h" or ":w" behind a long one). LOOPI and LOOPD: the
             *   counter and the limit, every letter ("W LOOPI 500,m,t1", 70000, -200, "W LOOPD
             *   40,m,t1", "H BY F D LOOPI 500,..", "H LOOPI h,500,t1", "H LOOPD h,70000,t1",
             *   "BY LOOPI q,100,t1", "F LOOPI x,-200,t1", "D LOOPI y,70000,t1" ...). LOOP: the
             *   count for W and H (5, 500, -3, 40; "H LOOP 500,2,5,t1"), from -32 to 31 for
             *   BY F D ("BY LOOP 5,2,5,t1"); the step for W H BY F (500, 40, 70000; "H LOOP
             *   h,100,5,t1", "BY LOOP q,40,5,t1", "F LOOP x,500,5,t1"); the limit, every letter
             *   (500, 100, 70000; "D LOOP y,2,-200,t1").
             * - Measured 2026-12-12 (probe ASP86, the real object byte for byte): the count
             *   of BY F D LOOP and the step of D LOOP take any number the same way ("BY LOOP
             *   40,2,5,t1" CD 28, -100 CD 9C, 500 CE 01 F4, 70000 CF 00 01 11 70; "D LOOP
             *   y,500,5,t1"). So every place of LOOP, LOOPI and LOOPD takes any number. */
            static const unsigned all = A5L_W | A5L_H | A5L_BY | A5L_F | A5L_D;
            static const unsigned reg3[3] = {all, all, 0};
            static const unsigned reg4[3] = {all, all, all};
            char od[3][24];
            int names = 0;
            for (k2 = 0; k2 < want - 1; k2++)
            {
                int ok = 0;
                if (op[k2].kind == A5_NAME)
                {
                    snprintf(od[k2], sizeof od[0], "%%%d", ++names);
                    continue;
                }
                if (op[k2].kind == A5_REG && op[k2].letter == letter)
                {
                    ok = ((is_loop4 ? reg4 : reg3)[k2] & letter) != 0;
                }
                else if (op[k2].kind == A5_NUM)
                {
                    ok = 1; /* any number, every place and letter (ASP72, ASP73, ASP86) */
                }
                if (!ok)
                {
                    return a5_refused(c->p, c->t,
                                      "LOOPI, LOOPD or LOOP with operands other than "
                                      "data-elements and a label (not measured, BUGS.md A1)");
                }
                a5_written_number(&op[k2]); /* ":h" or ":w" behind a long number */
                snprintf(od[k2], sizeof od[0], "%.15s", op[k2].text);
            }
            if (is_loop4)
            {
                snprintf(buf, sizeof buf, "%s loop %s,%s,%s,%%L", lw, od[0], od[1], od[2]);
            }
            else
            {
                snprintf(buf, sizeof buf, "%s %s %s,%s,%%L", lw,
                         strcmp(w2, "LOOPI") == 0 ? "loopi" : "loopd", od[0], od[1]);
            }
        }
        add(c->p, c->line, a5_node(c->p, buf, op, nops));
        return 0;
    }
    /* POLY with a register as its second operand: WRONG REGISTER TYPE on PLANC-500 G (probe
     * ASP76: "F1 POLY W2,W3", "F1 POLY fa,W2", "D1 POLY W1,W2", "F1 POLY fa,F2"; ASP75 first
     * run: "F1 POLY F2,F3"). A register in another place is not measured (refused below). */
    if (strcmp(w2, "POLY") == 0 && nops >= 2 && op[1].kind == A5_REG)
    {
        return a5_message(c->p, c->t, PLANC_D_WRONG_REGISTER_TYPE);
    }
    /* POLY, "Fn POLY x,m,cm,...,c0" (ND-05.009.4 section 12.3: x, the degree m, then the
     * coefficients), as PLANC-500 G takes it (probes ASP80 to ASP82, the real object): it
     * does not check the degree against the count of coefficients, and takes for each place
     * from the left:
     * - a data-element (its type is checked in lower.c lower_asm_statement), in every place;
     * - a register of the letter of the instruction in place 1, 3, 4, 5 and 8 ("D3 POLY
     *   D2,1,db,dc", "D1 POLY da,1,D2,dc", "D2 POLY da,1,db,D3", "F2 POLY fa,1,F2,F3",
     *   "F1 POLY fa,3,fb,fc,F2,7", "D2 POLY da,6,db,dc,D3,-3,500,D1");
     * - a W register in place 3 or 4: WRONG REGISTER TYPE ("F1 POLY fa,1,W2,fc",
     *   "D1 POLY da,db,W3", "D1 POLY da,db,dc,W4"; probe ASP81);
     * - a number in places 1 to 4 and 6 to 8 ("F2 POLY 3,1,fb,fc", the degree 0 1 2 6 -1
     *   40 100, "F3 POLY fa,1,5,fc", "F2 POLY fa,1,500,70000", "F3 POLY fa,1,-200,100",
     *   "F4 POLY fa,5,fb,F1,fc,fd,40,2").
     * - (probes ASP105, ASP107) a register of the letter of the instruction in place 6 and 7
     *   ("F1 POLY fa,1,fb,fc,F3,F2,7", "F1 POLY fa,5,fb,fc,1,2,F2,7", "D2 POLY
     *   fa,1,fb,fc,-3,D1,D3"), a number in place 5 ("F1 POLY fa,1,fb,fc,5,6"): taken;
     * - a D register in place 1 or 3 of an F POLY: WRONG REGISTER TYPE ("F1 POLY D2,1,fb,fc",
     *   "F1 POLY fa,1,D2,fc"; probe ASP105).
     * - (probe ASP109, the real object) nine operands with up to eight data-elements ("F1
     *   POLY fa,1,fb,fc,fd,fa,fb,fc,fd", "D1 POLY da,7,db,dc,dd,da,db,dc,dd", "F3 POLY
     *   fa,aa,fb,fc,fd,fa"), a register of the letter or a number in place 9 ("...,fc,F2",
     *   "...,fc,5").
     * - (probe ASP110) a register of another letter in any place is WRONG REGISTER TYPE:
     *   measured W in places 1 and 3 to 9, D in places 1 and 3 to 8 of an F POLY, F in
     *   places 1 and 3 to 6 of a D POLY, H in place 1, BY in place 3 (and any register in
     *   place 2, above). The same message for every letter and place is taken as the rule.
     * Not measured, refused by name: a label, more than forty operands (a5_operand_list; ten to forty: probes ASP117, ASP122, the real object). */
    if (strcmp(w2, "POLY") == 0)
    {
        for (k = 0; k < nops; k++)
        {
            if (op[k].kind == A5_NAME)
            {
                continue;
            }
            if (op[k].kind == A5_REG && k != 1 && op[k].letter == letter)
            {
                continue;
            }
            if (op[k].kind == A5_REG)
            {
                return a5_message(c->p, c->t, PLANC_D_WRONG_REGISTER_TYPE);
            }
            if (op[k].kind == A5_NUM)
            {
                continue;
            }
            return a5_refused(c->p, c->t,
                              "an operand of POLY of a kind or in a place that was not "
                              "measured (BUGS.md A1)");
        }
        a5_word_text(buf, sizeof buf, first, w2, op, nops);
        add(c->p, c->line, a5_node(c->p, buf, op, nops));
        return 0;
    }
    /* AREMB and AMODB after an H or BY register with two W registers: WRONG REGISTER TYPE
     * (probe ASP76: "H1 AMODB W2,W3", "BY1 AREMB W2,W3") */
    if ((strcmp(w2, "AREMB") == 0 || strcmp(w2, "AMODB") == 0) && letter != A5L_W &&
        nops == 2 && op[0].kind == A5_REG && op[0].letter == A5L_W && op[1].kind == A5_REG &&
        op[1].letter == A5L_W)
    {
        return a5_message(c->p, c->t, PLANC_D_WRONG_REGISTER_TYPE);
    }
    /* The same with one W register in either place (probes ASP126 lines 96 to 103: "H1 AREMB
     * W2,n", "H1 AREMB n,W2", "H1 AMODB", "BY1 AREMB", "BY1 AMODB" each way; ASP136: "BY1 AREMB
     * W2,n", "BY3 AREMB W4,n"): WRONG REGISTER TYPE */
    if ((strcmp(w2, "AREMB") == 0 || strcmp(w2, "AMODB") == 0) && letter != A5L_W &&
        nops == 2)
    {
        for (k = 0; k < 2; k++)
        {
            if (op[k].kind == A5_REG && op[k].letter == A5L_W)
            {
                return a5_message(c->p, c->t, PLANC_D_WRONG_REGISTER_TYPE);
            }
        }
    }
    /* F and D LIND and CIND: a register of the letter of the instruction is taken in every
     * place, a register of any other letter is WRONG REGISTER TYPE (probe ASP135: F2, D2, W2,
     * H2, BY2 in each of the three places of F1 LIND, F2 CIND, D1 LIND, D2 CIND) */
    if ((strcmp(w2, "LIND") == 0 || strcmp(w2, "CIND") == 0) &&
        (letter == A5L_F || letter == A5L_D))
    {
        for (k = 0; k < nops; k++)
        {
            if (op[k].kind == A5_REG && op[k].letter != letter)
            {
                return a5_message(c->p, c->t, PLANC_D_WRONG_REGISTER_TYPE);
            }
        }
    }
    for (k = 0; k < nops; k++)
    {
        int r1987 = op[k].kind == A5_REG ? a5_1987_register(w2, k, op[k].letter) : 0;
        if (r1987 == 2)
        {
            return a5_message(c->p, c->t, PLANC_D_WRONG_REGISTER_TYPE);
        }
        if (r1987 == 1)
        {
            continue;
        }
        if (r1987 == 3 || op[k].kind == A5_LABEL ||
            (op[k].kind == A5_REG && op[k].letter != letter))
        {
            return a5_refused(c->p, c->t,
                              "an operand of an inline assembly instruction of a kind that "
                              "was not measured (BUGS.md A1)");
        }
    }
    /* a number outside -128 to 127 in a place the word writes to gets its size in the back
     * end (src/planc/be-nd500/regs.inc asm_size_written_constants, probes ASP57, ASP59, ASP65) */
    a5_word_text(buf, sizeof buf, first, w2, op, nops);
    add(c->p, c->line, a5_node(c->p, buf, op, nops));
    return 0;
}

/* "W STZ n" and "WSTZ n": w1 is the first word (upper case, n1 characters), r the text behind it.
 * 0, 1 or 2 as a5_instruction. */
static int a5_typed_form(const a5_ctx *c, const char *w1, const char *r)
{
    size_t ll;
    unsigned letter = a5_letter_at(w1, &ll);
    char w2[40];
    char first[4];
    const a5_vocab *v;
    const char *after = r;

    memcpy(first, w1, ll);
    first[ll] = 0;
    if (w1[ll])
    {
        strncpy(w2, w1 + ll, sizeof w2 - 1); /* the word is glued to the letter */
        w2[sizeof w2 - 1] = 0;
    }
    else
    {
        size_t n2 = a1_word(r, c->e, w2, sizeof w2);
        after = r + n2;
    }
    v = a5_vocab_find(a5_typed_words, sizeof a5_typed_words / sizeof a5_typed_words[0], w2);
    if (!v || !(v->letters & letter))
    {
        return a5_refused(c->p, c->t, A1_NOT_MEASURED);
    }
    return a5_word_form(c, first, letter, v, w2, after);
}

/*
 * The words of one name with operands, the counts PLANC-500 G takes (probe ASP133: each word
 * with "n", "5", "n,m" and nothing; ASP138: three and four operands, and mistakes in them).
 * min: fewer is MISSING OPERAND(S); max: the most taken, more is TOO MANY OPERANDS; seen: the
 * most operands the word was measured with (beyond that, refused by name).
 */
static const struct
{
    const char *word;
    unsigned char min, max, seen;
} a5_plain_counts[] = {
    {"RPHS", 1, 1, 2},    {"WPHS", 1, 1, 2},    {"JUMPS", 1, 1, 2},   {"SVERS", 1, 1, 2},
    {"SCPUNO", 1, 1, 2},  {"JUMPG", 1, 1, 2},   {"ENTS", 1, 1, 2},    {"ENTF", 1, 1, 2},
    {"ENTB", 1, 1, 2},    {"SETE", 1, 1, 2},    {"CLTE", 1, 1, 2},    {"ENTD", 0, 0, 2},
    {"SREGBL", 2, 2, 2},  {"LREGBL", 2, 2, 2},  {"SCNTXT", 2, 2, 2},  {"CALLG", 2, 2, 2},
    {"ENTSN", 2, 2, 2},   {"ENTFN", 2, 2, 2},   {"ENTT", 2, 2, 2},    {"FREEB", 2, 2, 2},
    {"PSHIFT", 2, 2, 2},  {"PSHIFTR", 2, 2, 2}, {"PCOMP", 2, 2, 2},   {"PPACK", 2, 2, 2},
    {"PPACKR", 2, 2, 2},  {"PUPACK", 2, 2, 2},  {"PUPACKR", 2, 2, 2}, {"CALL", 2, 3, 3},
    {"LCNTXT", 3, 3, 4},  {"INIT", 3, 3, 4},    {"ENTM", 3, 3, 4},    {"PADD", 3, 3, 4},
    {"PMPY", 3, 3, 4},    {"PADDR", 3, 3, 3},   {"PSUB", 3, 3, 3},    {"PSUBR", 3, 3, 3},
    {"PMPYR", 3, 3, 3}};

/* "RPHS n", "CALL n,m", "ENTD": a word of a5_plain_counts, r the text behind it. The operands
 * are read from the left and each is looked at before it is counted: "ENTD zz" is ILLEGAL
 * REFERENCE(S) but "ENTD n" TOO MANY OPERANDS, "RPHS 8B,n" BAD NUMBER, "CALL zz,8B,n" ILLEGAL
 * REFERENCE(S) (ASP138). Measured with data-elements of the module and numbers; a mistake in an
 * operand beyond the most the word takes (but for ENTD), a register, a label or an empty
 * operand are refused by name. Built (the back end writes the bytes, src/planc/be-nd500/emit.c
 * raw_plain_line): every word with no, one or two operands, and CALL with two, each operand an
 * INTEGER data-element or a number (probes ASP139 and ASP140, the real objects). CALL with
 * three operands and the words of three and four (LCNTXT INIT ENTM PADD ...) are refused by
 * name: their bytes are not measured (BUGS.md A1). */
static int a5_plain_form(const a5_ctx *c, size_t row, const char *r)
{
    const char *e = c->e;
    a5_operand op;
    a5_operand ops[3];
    int k = 0;
    int rc;
    unsigned max = a5_plain_counts[row].max;

    r = a5_skip(r, e);
    while (r < e)
    {
        const char *q = r;
        const char *last;
        while (q < e && *q != ',')
        {
            q++;
        }
        last = a5_trim_end(a5_skip(r, q), q);
        if (a5_skip(r, q) >= last || (unsigned)k >= a5_plain_counts[row].seen)
        {
            return a5_refused(c->p, c->t, A1_NOT_MEASURED);
        }
        if ((unsigned)k >= max && max != 0)
        {
            /* one operand too many ("RPHS n,m", "LCNTXT n,m,n,m"): TOO MANY OPERANDS when it
             * is a data-element or a number; a mistake in it is not measured. Looked at
             * without a message (a5_quiet). */
            a5_quiet = 1;
            rc = a5_operand_parse(c->p, c->t, a5_skip(r, q), last, 0, &op);
            a5_quiet = 0;
            if (rc || (op.kind != A5_NAME && op.kind != A5_NUM))
            {
                return a5_refused(c->p, c->t, A1_NOT_MEASURED);
            }
            return a5_message(c->p, c->t, PLANC_D_TOO_MANY_OPERANDS);
        }
        rc = a5_operand_parse(c->p, c->t, a5_skip(r, q), last, 0, &op);
        if (rc)
        {
            return rc;
        }
        if (op.kind != A5_NAME && op.kind != A5_NUM)
        {
            return a5_refused(c->p, c->t, A1_NOT_MEASURED);
        }
        if ((unsigned)k >= max)
        {
            return a5_message(c->p, c->t, PLANC_D_TOO_MANY_OPERANDS);
        }
        if (k < 3)
        {
            ops[k] = op;
        }
        k++;
        if (q >= e)
        {
            break;
        }
        r = q + 1;
    }
    if ((unsigned)k < a5_plain_counts[row].min)
    {
        return a5_message(c->p, c->t, PLANC_D_MISSING_OPERANDS);
    }
    /* built: the words of no, one and two operands, CALL with two (ASP139, ASP140) */
    if (k > 2 ||
        (a5_plain_counts[row].max > 2 && strcmp(a5_plain_counts[row].word, "CALL") != 0))
    {
        return a5_refused(c->p, c->t,
                          "an inline assembly word of one name with three or more operands "
                          "(CALL n,m,k, LCNTXT, INIT, ENTM, PADD ...): the bytes are not "
                          "measured (BUGS.md A1)");
    }
    {
        char buf[96];
        size_t at = 0;
        size_t i;
        int names = 0;
        int j;
        const char *w = a5_plain_counts[row].word;
        for (i = 0; w[i] && at + 1 < sizeof buf; i++)
        {
            buf[at++] = (char)(w[i] | 0x20);
        }
        buf[at] = 0;
        for (j = 0; j < k; j++)
        {
            /* an INTEGER data-element or a number: the kinds measured (ASP139, ASP140) */
            if (ops[j].kind == A5_NAME &&
                (!ops[j].sym || !ops[j].sym->type || ops[j].sym->type->kind != TY_INTEGER))
            {
                return a5_refused(c->p, c->t,
                                  "an inline assembly word of one name with an operand that is "
                                  "not an INTEGER data-element or a number: not measured "
                                  "(BUGS.md A1)");
            }
            if (ops[j].kind == A5_NAME)
            {
                names++;
                at += (size_t)snprintf(buf + at, sizeof buf - at, "%s%%%d", j ? "," : " ", names);
            }
            else
            {
                at += (size_t)snprintf(buf + at, sizeof buf - at, "%s%s", j ? "," : " ",
                                       ops[j].text);
            }
        }
        add(c->p, c->line, a5_node(c->p, buf, ops, k));
    }
    return 0;
}

/* One instruction [s, e) of the line. Returns 0 (taken), 1 (message) or 2 (refused). */
static int a5_instruction_body(parser *p, const planc_token *t, const char *s, const char *e,
                               fe_node *line);

static int a5_instruction(parser *p, const planc_token *t, const char *s, const char *e,
                          fe_node *line)
{
    const char *r;
    int rc;
    a5_quote_in_insn = 0;
    a5_operand_seen = 0;
    for (r = s; r < e; r++)
    {
        if (*r == '%' || *r == '"' || *r == '\'') /* '%': only behind a string, see parse_asm500 */
        {
            a5_quote_in_insn = 1;
        }
    }
    rc = a5_instruction_body(p, t, s, e, line);
    if (rc == 0 && a5_quote_in_insn)
    {
        rc = a5_refused(p, t, A1_NOT_MEASURED); /* taken with a quote in it: not measured */
    }
    a5_quote_in_insn = 0;
    return rc;
}

static int a5_instruction_body(parser *p, const planc_token *t, const char *s, const char *e,
                               fe_node *line)
{
    char w1[40];
    const char *r;
    size_t n1;
    int reg = 0;
    int size;
    unsigned letter;
    size_t ll;
    a5_ctx ctx;

    s = a5_skip(s, e);
    e = a5_trim_end(s, e);
    ctx.p = p;
    ctx.t = t;
    ctx.line = line;
    ctx.e = e;
    if (s >= e)
    {
        return 0;
    }
    if (a5_not_recognized(s, e))
    {
        return a5_message(p, t, PLANC_D_OPERATION_NOT_RECOGNIZED);
    }
    n1 = a1_word(s, e, w1, sizeof w1);
    if (!n1 || n1 >= sizeof w1)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    r = a5_skip(s + n1, e);
    if (((n1 == 1 && (w1[0] == 'W' || w1[0] == 'F' || w1[0] == 'D' || w1[0] == 'H')) ||
         (n1 == 2 && w1[0] == 'B' && w1[1] == 'Y')) &&
        r > s + n1 && r < e && *r >= '1' && *r <= '4' &&
        (r + 1 == e || !(a1_is_alpha(r[1]) || a1_is_digit(r[1]))))
    {
        /* "W 1 := n": blanks between the letter and the number of the register; PLANC-500 G
         * takes it as W1, the same object (probe ASP33: "W 1 := n", "W 1 + n", "W 1 =: m";
         * probe ASP49: "F 1 := x", "D 2 := y", "BY 1 := n", "H 1 := n"). A blank inside the
         * name of a special register is OPERATION NOT RECOGNIZED (probe ASP48: "L L := n",
         * "H L := n"). */
        w1[n1] = *r;
        w1[n1 + 1] = 0;
        n1++;
        r = a5_skip(r + 1, e);
    }

    /* GO label, IF cond GO label */
    if (strcmp(w1, "GO") == 0 || strcmp(w1, "IF") == 0)
    {
        return a5_branch(&ctx, w1, r);
    }

    /* an instruction without operands: RET, NOOP ... */
    if (a5_in_list(a5_noarg_words, sizeof a5_noarg_words / sizeof a5_noarg_words[0], w1))
    {
        return a5_noarg_form(&ctx, w1, n1, r);
    }

    /* TOS =: name, L =: name, B =: name, R =: name (probe ASP15), HL LL ST1 THA CAD OTE1
     * OTE2 =: name (probe ASP16): a special register stored into an INTEGER data-element; the
     * real object has the instruction and the address of the data-element, two bytes of
     * opcode each. A data-element named B is SYNTAX ERROR IN GENERAL OPERAND in the real
     * compiler ("LL =: b", probe ASP31; given in a5_expression).
     * The same eleven registers with ":=" and an INTEGER data-element (probe ASP17: each
     * read into a data-element and written back): the real object has the instruction and
     * the address, two bytes of opcode each, one for "R :=".
     * CED CES CAS PS P MTE1 MTE2 CTE1 CTE2 TEMM1 TEMM2 =: name (probe ASP26): the registers
     * that only take "=:", stored into an INTEGER data-element; two bytes of opcode each and
     * the address, no message. On nd500x the program then stops with "illegal instruction"
     * a few instructions in; whether a real ND-500 does is not known (BUGS.md A1). */
    if (r + 2 <= e &&
        ((a5_in_list(a5_special_from, sizeof a5_special_from / sizeof a5_special_from[0], w1) &&
          ((r[0] == '=' && r[1] == ':') || (r[0] == ':' && r[1] == '='))) ||
         (a5_in_list(a5_special_to_only,
                     sizeof a5_special_to_only / sizeof a5_special_to_only[0], w1) &&
          r[0] == '=' && r[1] == ':')))
    {
        const char *how = r[0] == '=' ? "=:" : ":=";
        a5_operand op[1];
        char buf[64];
        size_t k;
        int rc = a5_operand_parse(p, t, a5_skip(r + 2, e), e, A5L_W, &op[0]);
        if (rc)
        {
            return rc;
        }
        /* Other operands, as measured: a W register or a number from -32 to 31 after the
         * eleven registers that take ":=" and "=:" (TOS L B R HL LL ST1 THA CAD OTE1 OTE2),
         * with either (probe ASP34: "LL := 5", "LL =: W1", "LL := W1", "TOS =: 3"; probe
         * ASP35: each of the eleven with ":= 5", "=: 3", "=: W1", ":= W2", object only).
         * The real object has the opcode (two bytes, one for "R :=") and one byte of
         * operand. The eleven that take only "=:" (CED CES CAS PS P MTE1 MTE2 CTE1 CTE2
         * TEMM1 TEMM2) the same, two bytes of opcode (probe ASP36: each with "=: 3" and
         * "=: W1", object only). A number outside -32 to 31 is taken too, its operand longer: two
         * bytes from -128 to 127, three to 16 bits, five beyond (probe ASP37: "LL := 100",
         * "TOS =: -100", "R := 40", "CED =: 1000", "HL := 100000", "OTE2 =: -40000"). */
        int from11 = a5_in_list(a5_special_from,
                                sizeof a5_special_from / sizeof a5_special_from[0], w1) ||
                     a5_in_list(a5_special_to_only,
                                sizeof a5_special_to_only / sizeof a5_special_to_only[0], w1);
        if (op[0].kind == A5_REG && op[0].letter == A5L_W && from11)
        {
        }
        else if (op[0].kind == A5_NUM && from11)
        {
        }
        else if (op[0].kind == A5_REG && op[0].letter != A5L_W && from11)
        {
            /* a register of another letter than W: WRONG REGISTER TYPE on the real compiler,
             * for every special register with =: and with := (probes ASP60: "L := H1",
             * "CED =: H3"; ASP63: each of the 22 with "=: H1", "=: BY2", "=: F3", "=: D4";
             * ASP64: each of the eleven that take := with ":= H1" ... ":= D4") */
            return a5_message(p, t, PLANC_D_WRONG_REGISTER_TYPE);
        }
        else if (op[0].kind != A5_NAME)
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        for (k = 0; k < n1; k++)
        {
            w1[k] = (char)(w1[k] | 0x20);
        }
        snprintf(buf, sizeof buf, "%s %s %s", w1, how,
                 op[0].kind == A5_NAME ? "%1" : op[0].text);
        add(p, line, a5_node(p, buf, op, 1));
        return 0;
    }

    /* Rn WORD operands: CLR, NEG, COMP, MUL4 ... (the register words of the table) */
    letter = a5_register_bit(w1, &reg);
    if (letter)
    {
        char w2[40];
        size_t n2 = a1_word(r, e, w2, sizeof w2);
        const a5_vocab *v =
            (n2 && n2 < sizeof w2)
                ? a5_vocab_find(a5_register_words,
                                sizeof a5_register_words / sizeof a5_register_words[0], w2)
                : NULL;
        if (v && (v->letters & letter) && strcmp(w2, "AND") != 0 && strcmp(w2, "OR") != 0 &&
            strcmp(w2, "XOR") != 0)
        {
            return a5_word_form(&ctx, w1, letter, v, w2, r + n2);
        }
    }

    /* Wn OP operand */
    size = a5_register(w1, &reg);
    if (size)
    {
        return a5_register_form(&ctx, w1, n1, size, r);
    }
    if (letter == A5L_F || letter == A5L_D)
    {
        return a5_float_form(&ctx, w1, n1, letter, r);
    }
    if (letter)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }

    /* RPHS n, CALL n,m, ENTD ...: the words of one name with operands */
    {
        size_t row;
        for (row = 0; row < sizeof a5_plain_counts / sizeof a5_plain_counts[0]; row++)
        {
            if (strcmp(a5_plain_counts[row].word, w1) == 0)
            {
                return a5_plain_form(&ctx, row, r);
            }
        }
    }

    /* W | H | BY | F | D  WORD  operands, also glued: WSTZ n */
    if (a5_letter_at(w1, &ll) &&
        (w1[ll] == 0 ||
         a5_vocab_find(a5_typed_words, sizeof a5_typed_words / sizeof a5_typed_words[0], w1 + ll)))
    {
        return a5_typed_form(&ctx, w1, r);
    }
    return a5_refused(p, t, A1_NOT_MEASURED);
}

static fe_node *parse_asm500(parser *p, const planc_token *t, fe_node *line)
{
    const char *s = t->text;
    const char *end = t->text + t->text_len;

    if (t->text_len == 0 && t->length <= 2)
    {
        /* "$*" with not even a blank behind it takes the NEXT line as its text (ASM13).
         * Not built. */
        a1_refuse(p, t,
                  "an inline assembly line with nothing behind the $*, not even a blank (the "
                  "real compiler takes the next line as its text, BUGS.md A1)");
        next(p);
        return NULL;
    }
    {
        /* '%' starts a comment that ends the line: a second '%' does not end it, and a ';'
         * behind it is in the comment too (PLANC-500 G, probes tests/oracle/pre ASC01, ASC02;
         * real-compiler-faults.md 2.44). A string before the '%' is not measured: the line is
         * left whole and a5_instruction refuses the string (and the '%' in it). */
        const char *pct = s;
        while (pct < end && *pct != '%' && *pct != '"' && *pct != '\'')
        {
            pct++;
        }
        if (pct < end && *pct == '%')
        {
            end = pct;
        }
    }
    while (s <= end)
    {
        const char *semi = s;
        while (semi < end && *semi != ';')
        {
            semi++;
        }
        if (a5_instruction(p, t, s, semi, line))
        {
            next(p);
            return NULL;
        }
        s = semi + 1;
    }
    next(p);
    return line;
}
