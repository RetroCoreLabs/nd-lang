/*
 * asm500.inc - a "$*" line for PLANC-500 G (BUGS.md A1), included by parse.c behind
 * asm100.inc (it uses that file's small helpers: a1_error, a1_refuse, a1_word ...).
 *
 * Every rule here is read from a probe run on the real PLANC-500 G, the real ND Linker B01
 * and the program run on nd500x (tests/oracle/pre ASM1 to ASM64; the measurements and the
 * odd things: docs/measurements/inline-asm500-2026-10-19.md, docs/real-compiler-faults.md
 * 1.29, 2.14, 3.14b). The real compiler has the whole ND-500 assembler inside; this file takes
 * the forms that were measured and refuses every other by name (fe_refuse), never drops
 * one.
 *
 * THE LINE: instructions parted by ';'. An empty instruction is nothing, and so is a blank
 * in front of ';' (ASM24, ASM25, ASM28). Upper and lower case are the same (ASM23).
 *
 * THE INSTRUCTION - four shapes (each one is written to the assembler as text; the data-
 * elements in it are put in by the back end, the numbers are written here):
 *
 *   register   Wn | Hn | BYn  OP  OPERAND         n = 1 to 4
 *              OP: := =: + - * / AND OR XOR (ASM1, ASM6, ASM7, ASM22, ASM46, ASM48)
 *              OPERAND: a register of the same sort (ASM11, ASM45, ASM47), a number, or a
 *              data-element. "=:" takes a data-element only.
 *   typed      W  MNEMONIC (only W was measured)  operands, the MNEMONIC one of: STZ INCR TEST (one
 *              data-element), MOVE ADD2 COMP2 (two data-elements), SHA (a register and a
 *              number) - ASM10, ASM12, ASM19, ASM20, ASM16, ASM18, ASM41, ASM17
 *   jump       GO label
 *   jump       IF cond GO label, cond one of = >< > < >= <= >>   (ASM17, ASM31, ASM33 to
 *              ASM39); the label is declared with LABEL and stands in the routine
 *
 * A NUMBER is DECIMAL; with a B behind it, octal (ASM9: "W1 := 20" is 24B). A minus sign in
 * front is taken (ASM26). It wraps at 32 bits without a message (ASM64). Two numbers with
 * + or * between are worked out by the assembler (ASM43, ASM44).
 *
 * MESSAGES, one per line, the first mistake: a name that is not declared is
 * ILLEGAL REFERENCE(S) (ASM17, ASM52); a data-element with + or - and a number is
 * OPERATION   UPON WRONG DATA TYPE (ASM8, ASM42); a number after GO is ILLEGAL GO
 * DESTINATION (ASM15).
 *
 * NOT BUILT, each refused by name: every other mnemonic (the real message for a word that
 * is no instruction is OPERATION   NOT RECOGNIZED, ASM4, ASM21, ASM49 to ASM51, ASM57,
 * ASM60: ours cannot tell such a word from an instruction that was not measured), a number
 * as the destination of "=:" (ASM53: the real compiler takes it), "%" comments, an
 * expression other than two numbers with + or *, a bare "$*" (the real compiler takes the
 * next line as its text, ASM13).
 */

typedef struct
{
    const char *name;
    int nops;  /* operands */
    int shift; /* 1: a register and a number (SHA) */
} a5_typed;

static const a5_typed a5_typed_table[] = {{"STZ", 1, 0},  {"INCR", 1, 0}, {"TEST", 1, 0},
                                          {"MOVE", 2, 0}, {"ADD2", 2, 0}, {"COMP2", 2, 0},
                                          {"SHA", 2, 1}};

static const char *const a5_conds[] = {"=", "><", ">", "<", ">=", "<=", ">>"};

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
    char text[16]; /* a register: its text in lower case; a number: "$n" */
    fe_sym *sym;   /* a name or a label */
} a5_operand;

/* The line is over with a refusal by name (2) or with a message (1). */
static int a5_refused(parser *p, const planc_token *t, const char *what)
{
    a1_refuse(p, t, what);
    return 2;
}

static int a5_message(parser *p, const planc_token *t, planc_diag_id id)
{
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

/* One operand [s, e), trimmed. Returns 0 (done), 1 (a message was given: the line is over)
 * or 2 (refused by name: the line is over). */
static int a5_operand_parse(parser *p, const planc_token *t, const char *s, const char *e,
                            a5_operand *op)
{
    char word[40];
    size_t wn;
    int reg = 0;
    a5_val val;
    int rc;

    op->sym = NULL;
    op->text[0] = 0;
    if (s >= e)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    wn = a1_word(s, e, word, sizeof word);
    if (wn && wn < sizeof word && s + wn == e && (a1_is_alpha(*s) || *s == '_') &&
        a5_register(word, &reg))
    {
        /* a register as an operand is written "rN" to the assembler; only a word register
         * was measured (ASM11, ASM45, ASM47, ASM16) */
        if (a5_register(word, &reg) != 4)
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        op->kind = A5_REG;
        snprintf(op->text, sizeof op->text, "r%d", reg);
        return 0;
    }
    rc = a5_expression(p, t, s, e, &val);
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

/* "GO label" or "IF cond GO label"; r is after the first word. 0, 1 or 2 as for
 * a5_instruction. */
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
    const char *c = NULL;
    size_t cn = 0;
    char cond[4];
    if (w1[0] == 'I')
    {
        size_t i;
        int found = 0;
        c = r;
        while (r + cn < e && !a1_is_blank(r[cn]) && cn < sizeof cond - 1)
        {
            cond[cn] = r[cn];
            cn++;
        }
        cond[cn] = 0;
        for (i = 0; i < sizeof a5_conds / sizeof a5_conds[0]; i++)
        {
            found |= strcmp(cond, a5_conds[i]) == 0;
        }
        r = a5_skip(r + cn, e);
        n2 = a1_word(r, e, w2, sizeof w2);
        if (!found || n2 != 2 || strcmp(w2, "GO") != 0)
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        r = a5_skip(r + 2, e);
    }
    lab = r;
    if (a1_is_digit(*lab))
    {
        return a5_message(p, t, PLANC_D_ILLEGAL_GO_DESTINATION);
    }
    rc = a5_operand_parse(p, t, lab, e, &op[0]);
    if (rc)
    {
        return rc;
    }
    if (op[0].kind != A5_LABEL)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    snprintf(buf, sizeof buf, c ? "if %s go %%L" : "go %%L", c ? cond : "");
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
    if (!on)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    is_store = strcmp(opn, "=:") == 0;
    is_move = strcmp(opn, ":=") == 0;
    (void)is_move;
    rc = a5_operand_parse(p, t, a5_skip(r, e), e, &op[0]);
    if (rc)
    {
        return rc;
    }
    if (is_store && op[0].kind == A5_NUM)
    {
        /* the real object has the instruction with the constant as the place (ASM53: 20 05); the
         * assembler nd500-as ends with a fault on "w1 =: $5" (BUGS.md A1) */
        return a5_refused(p, t,
                          "a store into a number in an inline assembly line (nd500-as ends "
                          "with a fault on it, BUGS.md A1)");
    }
    if (op[0].kind == A5_LABEL || (is_store && op[0].kind != A5_NAME))
    {
        return a5_refused(p, t,
                          "an operand of an inline assembly line that is not a number, "
                          "a register or a data-element (BUGS.md A1)");
    }
    if (op[0].kind == A5_REG && size != 4)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    for (k = 0; k < (int)n1; k++)
    {
        w1[k] = (char)(w1[k] | 0x20);
    }
    snprintf(buf, sizeof buf, "%s %s %s", w1, opn, op[0].kind == A5_NAME ? "%1" : op[0].text);
    add(p, line, a5_node(p, buf, op, 1));
    return 0;
}

/* Instructions of one word that take no operand (each given with an operand is TOO MANY
 * OPERANDS on the real compiler: probes of docs/measurements/inline-asm500-2026-10-21.md). */
static const char *const a5_noarg_words[] = {
    "RET",  "RETK", "RETB", "RETBK", "RETD", "RETT", "NOOP", "SETK",  "CLRK",  "SOLO", "TUTTI",
    "BP",   "PCC",  "DCC",  "DMON",  "PMON", "DMOF", "PMOF", "CPGU",  "CWIP",  "PCTSB", "DCTSB"};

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

/* "W | H | BY  MNEMONIC  operands": size is the size of the first word w1 (n1 characters); r is
 * after it. 0, 1 or 2 as for a5_instruction. */
static int a5_typed_form(const a5_ctx *c, char *w1, size_t n1, int size, const char *r)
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

    const a5_typed *m = NULL;
    size_t i;
    const char *comma;
    n2 = a1_word(r, e, w2, sizeof w2);
    for (i = 0; n2 && i < sizeof a5_typed_table / sizeof a5_typed_table[0]; i++)
    {
        if (strcmp(w2, a5_typed_table[i].name) == 0)
        {
            m = &a5_typed_table[i];
        }
    }
    if (!m || size != 4)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    r = a5_skip(r + n2, e);
    for (k = 0; k < m->nops; k++)
    {
        comma = r;
        while (comma < e && *comma != ',')
        {
            comma++;
        }
        if ((k + 1 < m->nops) != (comma < e))
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        rc = a5_operand_parse(p, t, a5_skip(r, comma), a5_trim_end(a5_skip(r, comma), comma),
                              &op[k]);
        if (rc)
        {
            return rc;
        }
        if (m->shift ? (k == 0 ? op[k].kind != A5_REG : op[k].kind != A5_NUM)
                     : op[k].kind != A5_NAME)
        {
            return a5_refused(p, t,
                              "an operand of an inline assembly instruction of a kind that "
                              "was not measured (BUGS.md A1)");
        }
        r = comma < e ? comma + 1 : comma;
    }
    for (k = 0; k < (int)n1; k++)
    {
        w1[k] = (char)(w1[k] | 0x20);
    }
    for (k = 0; k < (int)n2; k++)
    {
        w2[k] = (char)(w2[k] | 0x20);
    }
    if (m->shift)
    {
        snprintf(buf, sizeof buf, "%s %s %s,%s", w1, w2, op[0].text, op[1].text);
    }
    else if (m->nops == 1)
    {
        snprintf(buf, sizeof buf, "%s %s %%1", w1, w2);
    }
    else
    {
        snprintf(buf, sizeof buf, "%s %s %%1,%%2", w1, w2);
    }
    add(p, line, a5_node(p, buf, op, m->nops));
    return 0;
}

/* One instruction [s, e) of the line. Returns 0 (taken), 1 (message) or 2 (refused). */
static int a5_instruction(parser *p, const planc_token *t, const char *s, const char *e,
                          fe_node *line)
{
    char w1[40];
    const char *r;
    size_t n1;
    int reg = 0;
    int size;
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
    for (r = s; r < e; r++)
    {
        if (*r == '%' || *r == '"' || *r == '\'')
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
    }
    n1 = a1_word(s, e, w1, sizeof w1);
    if (!n1 || n1 >= sizeof w1)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    r = a5_skip(s + n1, e);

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

    /* Wn OP operand */
    size = a5_register(w1, &reg);
    if (size)
    {
        return a5_register_form(&ctx, w1, n1, size, r);
    }

    /* W | H | BY  MNEMONIC  operands */
    size = a5_size_of(w1);
    if (size)
    {
        return a5_typed_form(&ctx, w1, n1, size, r);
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
