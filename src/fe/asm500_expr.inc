/*
 * asm500_expr.inc - the expression of one operand of a "$*" instruction for PLANC-500 G
 * (BUGS.md A1), included by asm500.inc. Every rule is read from probes run on the real compiler
 * (tests/oracle/pre, docs/measurements/inline-asm500-2026-10-21.md, about 1000 lines; the
 * random expressions were compared value for value with what the program printed).
 *
 * THE NUMBER EXPRESSION - the assembler works it out itself:
 *
 *   expr   := term { ('+' | '-') term }          left to right
 *   term   := sign-term { ('*' | '/') sign-term }
 *   sign-term := [ '+' | '-' ] primary           ONE sign ("--5" and "+-5" are ILLEGAL EXPRESSION,
 *                                                "5 -- 1" is 6: the sign follows the binary '-')
 *   primary := number | '(' expr ')' | name
 *
 *   number  digits (decimal), digits with B behind (octal), digits with D behind (decimal),
 *           a digit then hex digits with H behind ("0FFH", "1EH"). Blanks between tokens are
 *           free. The value is 32 bits and wraps without a message ("4294967296" is 0, "99999999999"
 *           is 1215752191, "2147483647 + 1" is -2147483648). "8B" is BAD NUMBER.
 *   '/'     truncates toward zero ("-7 / 2" is -3, "7 / -2" is -3); -2147483648 / -1 is
 *           -2147483648; a zero divisor is ATTEMPT TO DIVIDE BY ZERO.
 *
 * NAMES. A declared INTEGER data-element alone ("n", "+n", "(n)") is the data-element. Any
 * arithmetic on it ("n+1", "2*n", "-n", "(n+1)") is OPERATION   UPON WRONG DATA TYPE; an
 * undeclared name is ILLEGAL REFERENCE(S) ("n m" is BAD OPERAND and "(n,m)" is ILLEGAL
 * EXPRESSION: ASO20, ASO21).
 *
 * TWO MISTAKES in one operand (probe ASP132, 60 lines): the first one met from the left wins.
 * An undeclared name is the mistake where it is read ("zz+n", "n+zz", "n+zz+8B", "-zz", "zz 5":
 * ILLEGAL REFERENCE(S)). Arithmetic on a name counts where its operator is worked out, after
 * its right operand is read: "n+8B" BAD NUMBER, "n+(1" and "n+" ILLEGAL EXPRESSION, "n+1/0"
 * ATTEMPT TO DIVIDE BY ZERO, but "n+m+8B", "n+m+zz", "(n+1", "n+1)", "n*2 3", "n+1x" OPERATION
 * UPON WRONG DATA TYPE. So the wrong type is kept in wrong_type when the operator is worked
 * out, and a mistake met after that gives OPERATION UPON WRONG DATA TYPE (a5_expression).
 *
 * MESSAGES for a mistake in the expression (the same on every one of 95 characters in the
 * sweep, five positions each):
 *   ILLEGAL EXPRESSION  an operand is missing: end of text, ")" or "*" "/" "," where an operand
 *                       should stand, a second sign, "()", a missing ")" ; and the characters
 *                       ! " $ ' . < = > ? [ \ ] ^ _ { } ~ in an operand place
 *   BAD OPERAND         something follows a complete operand: a number, a word after a blank,
 *                       "(", ")" and the characters ! " $ ' . < = > ? [ \ ] ^ _ { } ~ |
 * QUOTES (probes ASP130, ASP138): a quote where an operand should stand is ILLEGAL EXPRESSION
 * ("'A'", "\"A\"", "-'A'", "n + 'A'", "('A')"); behind a name, a ")" or a blank it is BAD OPERAND
 * ("n'", "n\"", "(5)'", "5 '", "n'+1"); "'" glued to a number is BAD NUMBER ("5'", "5'+1",
 * "n+5'": the number is wrong before the "+" is worked out), "\"" there BAD OPERAND ("5\"").
 * LETTERS GLUED TO A NUMBER (ASP132, ASP138): A C E F (no H behind) BAD NUMBER ("1A", "n+1A");
 * G Q Z: ILLEGAL REFERENCE(S) ("1G", "12Q", "n+1G", "1G+n"); X ends the number and stands
 * behind it, BAD OPERAND ("1X", "7Bx", "1Hx", "1x+n"; "n+1x" OPERATION UPON WRONG DATA TYPE).
 * The other letters are not measured: refused by name.
 * REGISTERS in an operand with more behind them: a5e_name.
 * Anything else (":" "&" "#" "@", a comma) is not measured completely: refused by name.
 */

typedef struct
{
    parser *p;
    const char *s;
    const char *e;
    int err;        /* 0, or one of the A5E_ codes */
    int wrong_type; /* arithmetic was done on a data-element */
    int unknown;    /* a name that is not declared */
    int nnames;     /* names met, declared or not */
    int last_name;  /* the last primary was a name */
    int ops;        /* operators met so far (binary ones and a minus sign) */
    int first;      /* no token of the operand has been read yet */
    const char *glued_x; /* an X glued behind the number before it ("1X"): its place, or NULL */
    unsigned letter;     /* the register letter the place takes (A5L_W ...), 0 when not known */
} a5_ex;

enum
{
    A5E_OK,
    A5E_ILLEGAL_EXPRESSION,
    A5E_BAD_OPERAND,
    A5E_BAD_NUMBER,
    A5E_DIVIDE_BY_ZERO,
    A5E_ILLEGAL_REFERENCE,
    A5E_GENERAL_OPERAND,
    A5E_WRONG_REGISTER,
    A5E_NOT_MEASURED
};

/* A value of the expression: a number, or a data-element / label alone. */
typedef struct
{
    uint32_t v;
    fe_sym *sym;
    int kind; /* 0 number, 1 data-element, 2 label */
} a5_val;

static int a5e_is_hex(char c)
{
    return a1_is_digit(c) || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

static uint32_t a5e_digit(char c)
{
    return a1_is_digit(c) ? (uint32_t)(c - '0') : (uint32_t)(a1_upper(c) - 'A' + 10);
}

static void a5e_blanks(a5_ex *x)
{
    x->s = a5_skip(x->s, x->e);
}

/* The characters that are ILLEGAL EXPRESSION where an operand should be, and BAD OPERAND
 * where an operator should be (the sweep of 95 characters in five places each). */
static int a5e_operand_missing_char(char c)
{
    return strchr("!\"$'.<=>?[\\]^_{}~,)*/", c) != NULL;
}

static int a5e_operator_missing_char(char c)
{
    return strchr("!\"$'.<=>?[\\]^_{}~|()", c) != NULL; /* "'": ASP130, ASP138 */
}

/* Words that are no names for the real assembler: B and R, and R with a number ("R1"). */
static int a5e_special_word(const char *w)
{
    size_t k;
    if (strcmp(w, "B") == 0 || strcmp(w, "R") == 0)
    {
        return 1;
    }
    if (w[0] != 'R' || !w[1])
    {
        return 0;
    }
    for (k = 1; w[k]; k++)
    {
        if (!a1_is_digit(w[k]))
        {
            return 0;
        }
    }
    return 1;
}

/* A word behind a complete operand and a blank ("n m", "n NEG", "5 B"): the real compiler reads it
 * as a name, so an undeclared one is ILLEGAL REFERENCE(S) and a declared one BAD OPERAND
 * (probes of the batteries: "n m", "W1 := n NEG"); a word that is a register or special is
 * not measured. */
static int a5e_word_behind(const a5_ex *x)
{
    char word[40];
    int reg = 0;
    size_t wn = a1_word(x->s, x->e, word, sizeof word);
    fe_sym *y;
    if (wn >= sizeof word || x->s == x->e || !a1_is_blank(x->s[-1]) ||
        a5_register_bit(word, &reg) || a5e_special_word(word))
    {
        return A5E_NOT_MEASURED;
    }
    y = lookup(x->p, word);
    if (!y)
    {
        return A5E_ILLEGAL_REFERENCE;
    }
    return y->kind == SY_VAR ? A5E_BAD_OPERAND : A5E_NOT_MEASURED;
}

/* A number token at x->s (a digit starts it). */
static int a5e_number(a5_ex *x, a5_val *out)
{
    const char *b = x->s;
    const char *q = b;
    size_t n;
    size_t k;
    uint32_t v = 0;
    char last;

    while (q < x->e && (a1_is_alpha(*q) || a1_is_digit(*q)))
    {
        q++;
    }
    n = (size_t)(q - b);
    last = a1_upper(b[n - 1]);
    x->s = q;
    out->kind = 0;
    out->sym = NULL;
    for (k = 0; k < n && a1_is_digit(b[k]); k++)
    {
    }
    if (k == n || (k == n - 1 && last == 'D'))
    {
        for (k = 0; k < n - (last == 'D' ? 1u : 0u); k++)
        {
            v = v * 10u + (uint32_t)(b[k] - '0');
        }
        out->v = v;
        return 0;
    }
    if (k == n - 1 && last == 'B')
    {
        for (k = 0; k + 1 < n; k++)
        {
            if (b[k] > '7')
            {
                x->err = A5E_BAD_NUMBER;
                return 1;
            }
            v = v * 8u + (uint32_t)(b[k] - '0');
        }
        out->v = v;
        return 0;
    }
    if (last == 'H')
    {
        for (k = 0; k + 1 < n && a5e_is_hex(b[k]); k++)
        {
            v = v * 16u + a5e_digit(b[k]);
        }
        if (k + 1 == n)
        {
            out->v = v;
            return 0;
        }
    }
    x->err = A5E_NOT_MEASURED; /* a letter glued to a number: by letter, a5e_number_token */
    return 1;
}

/* A number token at x->s, with what is glued behind it as PLANC-500 G reads it (ASP130,
 * ASP132, ASP138; the rules at the top of this file). */
static int a5e_number_token(a5_ex *x, a5_val *out)
{
    const char *b = x->s;
    const char *q = b;
    const char *z;
    size_t nd;
    char c;

    while (q < x->e && (a1_is_alpha(*q) || a1_is_digit(*q)))
    {
        q++;
    }
    /* an X glued behind a whole number ("1X", "7Bx", "1Hx"): the number ends there */
    for (z = b; z < q && a1_upper(*z) != 'X'; z++)
    {
    }
    if (z < q)
    {
        a5_ex y = *x;
        if (z + 1 != q)
        {
            x->err = A5E_NOT_MEASURED;
            return 1;
        }
        y.e = z;
        if (a5e_number(&y, out))
        {
            x->err = y.err;
            return 1;
        }
        x->s = z;
        x->glued_x = z;
        return 0;
    }
    for (nd = 0; b + nd < q && a1_is_digit(b[nd]); nd++)
    {
    }
    if (b + nd + 1 == q)
    {
        c = a1_upper(b[nd]);
        if (c == 'A' || c == 'C' || c == 'E' || c == 'F')
        {
            x->err = A5E_BAD_NUMBER; /* "1A", "1C", "1E", "1F", "n+1A" (ASP138) */
            return 1;
        }
        if (c == 'G' || c == 'Q' || c == 'Z')
        {
            x->err = A5E_ILLEGAL_REFERENCE; /* "1G", "1Z", "12Q", "n+1G" (ASP138) */
            return 1;
        }
    }
    if (a5e_number(x, out))
    {
        return 1;
    }
    if (x->s < x->e && *x->s == '\'')
    {
        x->err = A5E_BAD_NUMBER; /* "5'", "5'+1", "n+5'" (ASP130, ASP138) */
        return 1;
    }
    return 0;
}

static int a5e_expr(a5_ex *x, a5_val *out, int depth);

/* A name: a data-element, a label, an undeclared name (ILLEGAL REFERENCE(S) later). */
static int a5e_name(a5_ex *x, a5_val *out)
{
    char word[40];
    int reg = 0;
    size_t wn = a1_word(x->s, x->e, word, sizeof word);
    fe_sym *y;

    if (wn < sizeof word && (strcmp(word, "R") == 0 || strcmp(word, "B") == 0))
    {
        /* R or B as an operand that is not at the start of the text: ILLEGAL EXPRESSION,
         * whether a data-element of that name is declared or not, with
         * - no name before it and the end of the operand or ")" behind it (ASP98: "W1 :=
         *   1+r", "W1 := (r)", "W1 := -r" with an INTEGER r, "W1 := 1+b" with no b);
         * - no name before it and "+" behind it (ASP111: "W1 := (r+1)");
         * - a name before it and the end of the operand behind it (ASP111: "W1 := n+r",
         *   "W1 := n+b", "W1 := n*r", "W1 := n-b", "W MOVE n,n+r"; "W1 := 2/r");
         * - more text behind it, with or without a name before it (ASP119: "n+r+1",
         *   "n+b+1", "n-r*2", "n+b/2", "(n+r)+1", "2/r-1", "(r+1)+n", "n+(b)", "n+r,",
         *   "W MOVE n,n+b+4", "2*b+n", "n+r n" - every character an operand can hold
         *   behind it: + - * / ) , and a blank).
         * So R or B anywhere but at the start of the text is ILLEGAL EXPRESSION. (At the
         * start: a5_expression.) */
        x->err = A5E_ILLEGAL_EXPRESSION;
        return 1;
    }
    if (wn < sizeof word && a5_register_bit(word, &reg))
    {
        /* A register in an operand that holds more than the register (probes ASP131, ASP138):
         * - at the start of the operand: BAD OPERAND when the register has the letter the place
         *   takes, WRONG REGISTER TYPE for another letter ("W1 := W2+1", "W1 := W2 5", "W1 -
         *   W2*2", "W1 =: W2+1", "W MOVE n,W2+1", "W STZ W2+1", "W ADD3 n,n,W2+1", "H1 := H2+1",
         *   "BY1 := BY2+1", "F MOVE x,F2+1", "D1 := D2+1", "LL := W2+1", "TOS =: W2+1": BAD
         *   OPERAND; "W1 := H2+1", "W1 + H2+1", "W STZ H2+1", "H1 := W2+1", "H MOVE h,W2+1",
         *   "D1 := F2+1", "LL := H2+1": WRONG REGISTER TYPE). Where the caller does not give
         *   the letter of the place: refused by name.
         * - anywhere else ("1+W2", "(W2)", "-W2", "+H2", "2*F2", "n+D2", "(W2+1)"): ILLEGAL
         *   EXPRESSION. */
        if (!x->first)
        {
            x->err = A5E_ILLEGAL_EXPRESSION;
        }
        else if (!x->letter)
        {
            x->err = A5E_NOT_MEASURED;
        }
        else
        {
            x->err = a5_register_bit(word, &reg) == x->letter ? A5E_BAD_OPERAND
                                                              : A5E_WRONG_REGISTER;
        }
        return 1;
    }
    if (wn >= sizeof word || a5e_special_word(word))
    {
        /* "W1 := R1" is taken (a5_operand_parse); R1 inside an expression is not measured */
        x->err = A5E_NOT_MEASURED;
        return 1;
    }
    x->s += wn;
    x->nnames++;
    x->last_name = 1;
    out->v = 0;
    out->sym = NULL;
    out->kind = 1;
    y = lookup(x->p, word);
    if (x->s < x->e && *x->s == '(' && (!y || x->nnames > 1 || x->ops || x->wrong_type))
    {
        /* a name glued to "(" - an element - as the whole operand is SYNTAX ERROR IN GENERAL
         * OPERAND (ASP29, a5_expression); not declared, after an operator or beside another
         * name it is not measured */
        x->err = A5E_NOT_MEASURED;
        return 1;
    }
    if (!y)
    {
        /* not declared: the mistake is met where the name is read (ASP132: "zz+n", "n+zz",
         * "-zz", "zz 5", "zz zz", "(zz", "zz)") */
        x->unknown++;
        x->err = A5E_ILLEGAL_REFERENCE;
        return 1;
    }
    if (y->kind == SY_LABEL)
    {
        out->kind = 2;
        out->sym = y;
        return 0;
    }
    if (y->kind != SY_VAR)
    {
        x->err = A5E_NOT_MEASURED;
        return 1;
    }
    out->sym = y;
    return 0;
}

/* primary := number | '(' expr ')' | name */
static int a5e_primary(a5_ex *x, a5_val *out, int depth)
{
    int rc;
    a5e_blanks(x);
    x->last_name = 0;
    if (x->s >= x->e)
    {
        x->err = A5E_ILLEGAL_EXPRESSION;
        return 1;
    }
    if (a1_is_digit(*x->s))
    {
        x->first = 0;
        return a5e_number_token(x, out);
    }
    if (a1_is_alpha(*x->s))
    {
        rc = a5e_name(x, out);
        x->first = 0;
        return rc;
    }
    x->first = 0;
    if (*x->s == '(')
    {
        x->s++;
        if (depth > 20 || a5e_expr(x, out, depth + 1))
        {
            x->err = x->err ? x->err : A5E_NOT_MEASURED;
            return 1;
        }
        a5e_blanks(x);
        if (x->s < x->e && *x->s == ')')
        {
            x->s++;
            x->last_name = 0;
            return 0;
        }
        x->err = (x->s >= x->e || a5e_operand_missing_char(*x->s)) ? A5E_ILLEGAL_EXPRESSION
                                                                   : A5E_NOT_MEASURED;
        return 1; /* "(5" and "(5!" are ILLEGAL EXPRESSION */
    }
    x->err = a5e_operand_missing_char(*x->s) ? A5E_ILLEGAL_EXPRESSION : A5E_NOT_MEASURED;
    return 1;
}

/* sign-term := [ '+' | '-' ] primary */
static int a5e_signed(a5_ex *x, a5_val *out, int depth)
{
    int neg = 0;
    a5e_blanks(x);
    if (x->s < x->e && (*x->s == '+' || *x->s == '-'))
    {
        neg = *x->s == '-';
        x->ops += neg;
        x->first = 0;
        x->s++;
        a5e_blanks(x);
        if (x->s < x->e && (*x->s == '+' || *x->s == '-'))
        {
            x->err = A5E_ILLEGAL_EXPRESSION; /* "--5", "+-5" */
            return 1;
        }
    }
    if (a5e_primary(x, out, depth))
    {
        return 1;
    }
    if (neg)
    {
        if (out->kind != 0)
        {
            x->wrong_type = 1;
            out->kind = 0;
            out->sym = NULL;
        }
        out->v = 0u - out->v;
    }
    return 0;
}

/* The result of one binary operator. */
static int a5e_apply(a5_ex *x, char op, a5_val *l, const a5_val *r)
{
    int32_t a = (int32_t)l->v;
    int32_t b = (int32_t)r->v;
    if (l->kind != 0 || r->kind != 0)
    {
        x->wrong_type = 1;
        l->kind = 0;
        l->sym = NULL;
        l->v = 0;
        return 0;
    }
    switch (op)
    {
    case '+':
        l->v += r->v;
        break;
    case '-':
        l->v -= r->v;
        break;
    case '*':
        l->v *= r->v;
        break;
    default:
        if (b == 0)
        {
            x->err = A5E_DIVIDE_BY_ZERO;
            return 1;
        }
        l->v = (b == -1) ? 0u - l->v : (uint32_t)(a / b);
        break;
    }
    return 0;
}

static int a5e_term(a5_ex *x, a5_val *out, int depth)
{
    a5_val r;
    if (a5e_signed(x, out, depth))
    {
        return 1;
    }
    for (;;)
    {
        char op;
        a5e_blanks(x);
        if (x->s >= x->e || (*x->s != '*' && *x->s != '/'))
        {
            return 0;
        }
        op = *x->s++;
        x->ops++;
        if (a5e_signed(x, &r, depth) || a5e_apply(x, op, out, &r))
        {
            return 1;
        }
    }
}

static int a5e_expr(a5_ex *x, a5_val *out, int depth)
{
    a5_val r;
    if (a5e_term(x, out, depth))
    {
        return 1;
    }
    for (;;)
    {
        char op;
        a5e_blanks(x);
        if (x->s >= x->e || (*x->s != '+' && *x->s != '-'))
        {
            return 0;
        }
        op = *x->s++;
        x->ops++;
        if (a5e_term(x, &r, depth) || a5e_apply(x, op, out, &r))
        {
            return 1;
        }
    }
}

/* The text [s, e) of one operand as an expression; letter is the register letter the place
 * takes (A5L_W ...), 0 when the caller does not know it. Returns 0 and the value (a number, a
 * data-element or a label alone), 1 when the message has been given, 2 when refused. */
static int a5_expression(parser *p, const planc_token *t, const char *s, const char *e,
                         unsigned letter, a5_val *out)
{
    a5_ex x;
    int bad;
    int word_behind = 0;
    int comma_behind = 0;

    memset(&x, 0, sizeof x);
    x.p = p;
    x.s = s;
    x.e = e;
    x.first = 1;
    x.letter = letter;
    {
        /* the operand is the word B alone - a data-element of that name, B also being a
         * register: SYNTAX ERROR IN GENERAL OPERAND on the real compiler (ASP31: "W1 := b",
         * "W1 =: b", "W1 + b", "LL =: b"); B inside a longer operand is not measured */
        const char *a = s;
        const char *z = e;
        while (a < z && a1_is_blank(*a))
        {
            a++;
        }
        while (z > a && a1_is_blank(z[-1]))
        {
            z--;
        }
        if (z - a == 1 && (*a == 'B' || *a == 'b'))
        {
            return a5_message(p, t, PLANC_D_SYNTAX_GENERAL_OPERAND);
        }
        /* the operand is the word R alone and a data-element R is declared: PLANC-500 G
         * reads it as the register R, SYNTAX ERROR IN GENERAL OPERAND, whatever the type of
         * the data-element and whatever the word (ASP06, ASP07: a REAL and a REAL8 r after F
         * and D; ASP89, ASP90: each of := + - * / =: after F and D, "F3 := R"; ASP95: a record
         * r in every place of the string words, BLADDR, RLADDR; ASP96: "W1 := r", "W1 =: r",
         * "W1 + r", "W MOVE r,n", "W MOVE n,r", "W STZ r", "W1 LADDR r", "F1 := r", "D1 =: r",
         * "TOS =: r", "BY SMVTR r,n,5", "W PLCCN r,n,n"; docs/real-compiler-faults.md 2.45).
         * The same with no data-element R declared (ASP97: "R" and "r" in each of those places). */
        if (z - a == 1 && (*a == 'R' || *a == 'r'))
        {
            return a5_message(p, t, PLANC_D_SYNTAX_GENERAL_OPERAND);
        }
        /* R or B at the start of a longer operand, an operator glued behind it: SYNTAX ERROR
         * IN GENERAL OPERAND, whether a data-element of that name is declared or not (ASP98:
         * "W1 := r+1", "W1 + r+2", "W1 =: r+1", "W MOVE r+1,n", "W STZ r-1", "W1 := r*2" with
         * an INTEGER r; "W1 := b+1", "W MOVE n,b+1" with no b). The same with "/" or a blank
         * behind it (ASP111: "W1 := r/2", "W1 := b/2", "W1 := r +1", "W1 := b +1", "W1 :=
         * r /2"). R or B further in the operand: a5e_name. */
        if (z - a > 1 && (*a == 'R' || *a == 'r' || *a == 'B' || *a == 'b') &&
            (a[1] == '+' || a[1] == '-' || a[1] == '*' || a[1] == '/' || a1_is_blank(a[1])))
        {
            return a5_message(p, t, PLANC_D_SYNTAX_GENERAL_OPERAND);
        }
    }
    bad = a5e_expr(&x, out, 0);
    if (!bad)
    {
        a5e_blanks(&x);
        if (x.s < x.e)
        {
            char c = *x.s;
            /* something behind a complete operand: BAD OPERAND for a number, a word after a
             * blank, "(" ")" and the characters of the list; a name glued to "(" - an element -
             * is SYNTAX ERROR IN GENERAL OPERAND on the real compiler (ASP29: "W1 := a(2)",
             * "W1 := a(i)", "W1 + a(3)", "W1 =: a(4)", "BY1 := txt(1)") */
            if (x.last_name && c == '(')
            {
                bad = A5E_GENERAL_OPERAND;
            }
            else if (x.s == x.glued_x)
            {
                bad = A5E_BAD_OPERAND; /* "1X", "7Bx", "1Hx", "1x+n" (ASP132, ASP138) */
            }
            else if (a1_is_alpha(c))
            {
                bad = a5e_word_behind(&x);
                word_behind = 1;
            }
            else if (a1_is_digit(c) || a5e_operator_missing_char(c))
            {
                bad = A5E_BAD_OPERAND;
            }
            else
            {
                comma_behind = c == ',';
                bad = A5E_NOT_MEASURED;
            }
            x.err = bad;
        }
    }
    else
    {
        bad = x.err;
    }
    if (bad && (bad != A5E_NOT_MEASURED || comma_behind) && x.wrong_type)
    {
        /* arithmetic on a name was worked out before the mistake was met: OPERATION UPON
         * WRONG DATA TYPE (ASP132: "n+m+8B", "n+m+zz", "(n+1", "n+1)", "n*2 3", "n+1x";
         * ASP138 "n+m'"; a comma behind it, ASP132 "W1 := n+1,zz"). A word behind a blank there is not measured: whether the real
         * compiler looks the word up first is not known. */
        if (word_behind)
        {
            return a5_refused(p, t, A1_NOT_MEASURED);
        }
        return a5_message(p, t, PLANC_D_OPERATION_WRONG_TYPE);
    }
    switch (bad)
    {
    case A5E_OK:
        break;
    case A5E_ILLEGAL_EXPRESSION:
        return a5_message(p, t, PLANC_D_ILLEGAL_EXPRESSION);
    case A5E_BAD_OPERAND:
        return a5_message(p, t, PLANC_D_BAD_OPERAND);
    case A5E_BAD_NUMBER:
        return a5_message(p, t, PLANC_D_BAD_NUMBER);
    case A5E_ILLEGAL_REFERENCE:
        return a5_message(p, t, PLANC_D_ILLEGAL_REFERENCE);
    case A5E_DIVIDE_BY_ZERO:
        return a5_message(p, t, PLANC_D_DIVIDE_BY_ZERO);
    case A5E_GENERAL_OPERAND:
        return a5_message(p, t, PLANC_D_SYNTAX_GENERAL_OPERAND);
    case A5E_WRONG_REGISTER:
        return a5_message(p, t, PLANC_D_WRONG_REGISTER_TYPE);
    default:
        return a5_refused(p, t, A1_NOT_MEASURED);
    }
    if (x.wrong_type)
    {
        return a5_message(p, t, PLANC_D_OPERATION_WRONG_TYPE);
    }
    return 0;
}
