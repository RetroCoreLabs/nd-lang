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

/* A number at s: digits, with a B behind it octal. Returns the length (0: no digit, -1: a
 * digit the base does not have or a letter right behind). The value wraps at 32 bits. */
static int a5_number_at(const char *s, const char *e, uint32_t *v)
{
    size_t n = 0;
    int octal;
    uint32_t x = 0;
    size_t k;
    while (s + n < e && a1_is_digit(s[n]))
    {
        n++;
    }
    if (!n)
    {
        return 0;
    }
    octal = s + n < e && (s[n] == 'B' || s[n] == 'b');
    if (s + n + (octal ? 1 : 0) < e &&
        (a1_is_alpha(s[n + (octal ? 1 : 0)]) || a1_is_digit(s[n + (octal ? 1 : 0)]) ||
         s[n + (octal ? 1 : 0)] == '_'))
    {
        return -1;
    }
    if (!octal && s + n < e && a1_is_alpha(s[n]))
    {
        return -1;
    }
    for (k = 0; k < n; k++)
    {
        if (octal && s[k] > '7')
        {
            return -1;
        }
        x = x * (octal ? 8u : 10u) + (uint32_t)(s[k] - '0');
    }
    *v = x;
    return (int)(n + (octal ? 1 : 0));
}

/* An operand that starts with a number: a number, or two numbers with + or * between. */
static int a5_operand_number(parser *p, const planc_token *t, const char *s, const char *e,
                             a5_operand *op)
{
    int neg = *s == '-';
    uint32_t v1 = 0;
    uint32_t v2 = 0;
    int len = a5_number_at(s + neg, e, &v1);
    const char *r;
    if (len <= 0)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    r = a5_skip(s + neg + len, e);
    if (r < e)
    {
        /* two numbers with + or * between (ASM43, ASM44); nothing else was measured */
        int len2;
        char o = *r;
        if (neg || (o != '+' && o != '*'))
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        r = a5_skip(r + 1, e);
        len2 = a5_number_at(r, e, &v2);
        if (len2 <= 0 || a5_skip(r + len2, e) != e)
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        v1 = o == '+' ? v1 + v2 : v1 * v2;
    }
    else if (neg)
    {
        v1 = 0u - v1;
    }
    op->kind = A5_NUM;
    snprintf(op->text, sizeof op->text, "$%d", (int)(int32_t)v1);
    return 0;
}


/* An operand that is a name (word; `rest` is the text behind it): a label or a data-element. */
static int a5_operand_name(parser *p, const planc_token *t, const char *rest, const char *e,
                           const char *word, a5_operand *op)
{
    fe_sym *y = lookup(p, word);
    const char *r = a5_skip(rest, e);
    if (!y)
    {
        return a5_message(p, t, PLANC_D_ILLEGAL_REFERENCE);
    }
    if (r < e)
    {
        /* a data-element with a number added or taken away (ASM8, ASM42); an operator
         * with anything else was not measured */
        uint32_t v;
        const char *q;
        if ((*r != '+' && *r != '-') || y->kind != SY_VAR)
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        q = a5_skip(r + 1, e);
        if (a5_number_at(q, e, &v) <= 0)
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        return a5_message(p, t, PLANC_D_OPERATION_WRONG_TYPE);
    }
    if (y->kind == SY_LABEL)
    {
        op->kind = A5_LABEL;
        op->sym = y;
        return 0;
    }
    if (y->kind != SY_VAR)
    {
        return a5_refused(p, t,
                          "a routine, a constant or a type as an operand of an inline "
                          "assembly line (BUGS.md A1)");
    }
    op->kind = A5_NAME;
    op->sym = y;
    return 0;
}

/* One operand [s, e), trimmed. Returns 0 (done), 1 (a message was given: the line is over)
 * or 2 (refused by name: the line is over). */
static int a5_operand_parse(parser *p, const planc_token *t, const char *s, const char *e,
                            a5_operand *op)
{
    char word[40];
    size_t wn;
    int reg = 0;

    op->sym = NULL;
    op->text[0] = 0;
    if (s >= e)
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    if (a1_is_digit(*s) || (*s == '-' && s + 1 < e && a1_is_digit(s[1])))
    {
        return a5_operand_number(p, t, s, e, op);
    }
    wn = a1_word(s, e, word, sizeof word);
    if (!wn || wn >= sizeof word || !(a1_is_alpha(*s) || *s == '_'))
    {
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    if (s + wn == e && a5_register(word, &reg))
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
    return a5_operand_name(p, t, s + wn, e, word, op);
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
