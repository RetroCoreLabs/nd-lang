/*
 * types.inc - the type rules of stores, operands, parameters and conditions.
 * Part of parse.c.
 *
 * Every rule here was measured on the real PLANC-500 G compiler with the probes
 * tests/oracle/exp/TYP01-TYP19 and tests/oracle/dcl/DCL41, DCL43; the table of what was
 * written and what the compiler said is docs/measurements/types-2026-10-12.md. The manual's
 * rules are T-1 to T-12 of docs/spec/expressions-statements.md (RM 6099-6580); where the
 * compiler was seen to take more than the manual allows, the measurement is followed and
 * the place says so.
 *
 * The rule of this file: a message is given only for a case that was measured, or that the
 * manual forbids in so many words. A mix of types that is neither is passed without a
 * message - a check must never make a program fail that the real compiler takes.
 *
 * What is passed without a message for that reason is listed in section 8 of the
 * measurement file, so that nobody takes the silence for a measurement: REAL beside
 * INTEGER (no probe can be run, BUGS.md B3), relations between other kinds than integer,
 * BOOLEAN, enumeration and pointer, NOT / ABS / "-" on records and arrays, variants of
 * records, routine names that stand for several routines. Before a check is added here,
 * a probe goes into tests/oracle and its row into that file.
 *
 * Several rules here follow the measurement AGAINST the manual and must not be made
 * "right": any two pointers and any two sets may be compared with "=" (section 5), one
 * integer stored into BYTES or an array fills it (section 4), a number that does not fit
 * its target is taken without a message ("300 =: b1").
 */

/* What kind of value a type holds, as far as the checks tell kinds apart. */
typedef enum
{
    C_UNKNOWN, /* not known (an earlier error, the result of a standard routine): no check */
    C_INT,     /* INTEGER of every size and range, and BYTE: they mix freely (probe TYP02,
                   "by =: i", "i =: by", "by =: b1" are taken) */
    C_BOOL,
    C_ENUM,
    C_PTR,
    C_REC,
    C_SET,
    C_REAL,
    C_ARR, /* an array as a whole, BYTES too */
    C_STR, /* a string literal */
    C_VOID /* the "value" of a routine without an out-value */
} ty_class;

static ty_class class_of(const fe_type *t)
{
    if (!t)
    {
        return C_UNKNOWN;
    }
    switch (t->kind)
    {
    case TY_INTEGER:
    case TY_BYTE:
        return C_INT;
    case TY_BOOLEAN:
        return C_BOOL;
    case TY_ENUM:
        return C_ENUM;
    case TY_POINTER:
        return C_PTR;
    case TY_RECORD:
        return C_REC;
    case TY_SET:
        return C_SET;
    case TY_REAL:
        return C_REAL;
    case TY_ARRAY:
        return C_ARR;
    case TY_STRING:
        return C_STR;
    case TY_VOID:
        return C_VOID;
    default:
        return C_UNKNOWN;
    }
}

/* Is `n` a list that a "," made behind NOT, AND, OR or XOR (parse_expr, probes XN03-XN44), or
 * a NOT of one? The real compiler takes such a list as ONE value that fits no parameter and no
 * operator: "r2(NOT i, j)" has one parameter, "i + NOT j, k" is ILLEGAL DATA TYPE "+". */
static int swallowed_list(const fe_node *n)
{
    while (n && n->kind == N_CALL && n->sym && n->sym->std && n->nkids == 1 && n->kids[0] &&
           strcmp(n->sym->key, "NOT") == 0)
    {
        n = n->kids[0];
    }
    return n && n->kind == N_LIST && n->ivalue == 1;
}

/* Are two types the same type, as far as the real compiler was seen to tell them apart?
 * A type that is not known is the same as anything: nothing is reported about it. Two
 * integers are the same when they take the same number of bytes (probe DCL41: an INTEGER
 * POINTER and an INTEGER2 POINTER are not the same). Records and enumerations are the same
 * when they are one declaration: every copy of a named type shares the list of its
 * components or literals. A variant of a record (RM 5272) is not told apart from any
 * other record: not measured.
 * `L` is the size table of the machine compiled for (layout.inc): two integer types are
 * the same when they have the same size THERE. The rule was measured on PLANC-500 G only;
 * for the ND-100 sizes (INTEGER and INTEGER2 are both one word) what PLANC-100 F says is
 * not measured (BUGS.md nd100 D4). */
static int same_type(const target_layout *L, const fe_type *a, const fe_type *b)
{
    uint32_t sa;
    uint32_t sb;
    uint32_t al;
    if (!a || !b || a == b || a->kind == TY_ERROR || b->kind == TY_ERROR)
    {
        return 1;
    }
    if (a->kind != b->kind)
    {
        return 0;
    }
    switch (a->kind)
    {
    case TY_INTEGER:
        if (!type_size(L, a, &sa, &al) || !type_size(L, b, &sb, &al))
        {
            return 1;
        }
        return sa == sb;
    case TY_RECORD:
        return a->fields == b->fields || a->base || b->base;
    case TY_ENUM:
        return a->fields == b->fields;
    case TY_POINTER:
    case TY_ARRAY:
    case TY_SET:
        return same_type(L, a->base, b->base);
    default:
        return 1;
    }
}

/* Does the declaration of a data-element predeclared with ? have the type of the
 * predeclaration (declare_how; PLANC-500 G compares the two types at 08006621)? Measured on
 * PLANC-500 G 2026-12-11 (`T : x?` then `U : x`, no message when the same):
 *   INTEGER, INTEGER4                         same      (A1)
 *   INTEGER, INTEGER2                         other     (QD40)
 *   INTEGER, REAL / BOOLEAN, INTEGER          other     (A4, B3)
 *   REAL, REAL8                               other     (B9)
 *   INTEGER RANGE(0:5), INTEGER RANGE(0:6)    same      (B4: the bounds do not count)
 *   INTEGER RANGE(0:5), INTEGER               other     (B5)
 *   INTEGER ARRAY, INTEGER2 ARRAY             other     (A6)
 *   INTEGER POINTER twice / INTEGER2 POINTER  same / other (A8, B7)
 *   TYPE t = INTEGER; INTEGER, t              same      (A9)
 *   two RECORD types with the same body       other     (B6)
 * Everything else is left to same_type. A RANGE inside an array or a pointer is not
 * measured, so only the outer type is looked at for RANGE and REAL. */
static int predeclared_same_type(const target_layout *L, const fe_type *a, const fe_type *b)
{
    if (a && b && a != b && a->kind == b->kind)
    {
        if (a->kind == TY_INTEGER && (a->has_range != 0) != (b->has_range != 0))
        {
            return 0;
        }
        if (a->kind == TY_REAL && a->bits != b->bits)
        {
            return 0;
        }
    }
    return same_type(L, a, b);
}

/* The token the real compiler names an expression by in a message about it: the operator
 * that is worked out last, or for a single operand its name - for a component the name of
 * the component, for an array element the name of the array, for IND the name of the
 * pointer (probe TYP06: "IF i + j" is named "+", "IF ia(2)" "IA", "IF v1.ra" "RA", "IF - i"
 * "-", "IF i =: j" "=:", "IF 1" has an empty name; probe TYP10: a store into "v1.ra",
 * "ia(2)", "IND ip", "m2(1,2)" names "RA", "IA", "IP", "M2"). */
static const planc_token *expr_token(parser *p, const fe_node *n)
{
    for (;;)
    {
        if (n->kind == N_INDEX && n->nkids && n->kids[0])
        {
            n = n->kids[0];
        }
        else if (n->kind == N_FIELD && n->ivalue)
        {
            return &p->t[n->ivalue]; /* the component's name */
        }
        else if (n->kind == N_CALL && n->sym && n->sym->std && n->nkids == 1 && n->kids[0] &&
                 strcmp(n->sym->key, "IND") == 0)
        {
            n = n->kids[0];
        }
        else
        {
            return &p->t[n->tok];
        }
    }
}

/* How the real compiler names the type of a value in a message. Only the names that were
 * seen are given; NULL for every other type.
 *   BOOLEAN               "BOOLEAN"    (probes TYP10, TYP11, TYP12, TYP14, TYP19)
 *   INTEGER               "INTEGER"    (probe TYP12, "IND i")
 *   the number 1          "INTEGER1"   (probes TYP11, TYP16: a small number has the
 *                                       smallest integer type that holds it; seen for 1)
 *   a named enumeration   its name     (probe TYP17, "COL")
 *   a named record        its name     (probe IP1 of tests/oracle100: IND(r) with r a record
 *                                       is ILLEGAL DATA TYPE "ONE", PLANC-100 F and
 *                                       PLANC-500 G alike)
 *   a pointer             ""           (probes TYP10, TYP11: no name at all)
 *   an array declared     ""           (probe QK37 of tests/oracle/exp and oracle100-fe:
 *   without a TYPE name                 IND ap(2) with ap a pointer array, both compilers)
 * For every other type the caller gives a message of our own that says the name is not
 * measured (type_named_message; docs/measurements/types-2026-10-12.md section 8). */
static const char *type_name(const fe_node *n, const fe_type *t)
{
    /* A number, also one with a minus before it. Measured on PLANC-500 G with INCASE <number>
     * on an enumeration (probes LKN05, LKN08; TYP11, TYP16 for 1):
     *   0                       "INTEGER"
     *   -128 to -1, 1 to 127    "INTEGER1"   (-128, -1, 1, 2, 127 tried)
     *   128 to 255              "BYTE"       (128, 255 tried)
     *   -129, 256 to 65535      "INTEGER2"   (-129, 256, 32767, 32768, 32769, 65535 tried)
     *   65536                   "INTEGER4"
     * Below -129 and above 65536 nothing was tried: our own message there. */
    if (n && (n->kind == N_INT || (n->kind == N_UNARY && n->op == PLANC_OP_MINUS &&
                                   n->nkids == 1 && n->kids[0] && n->kids[0]->kind == N_INT)))
    {
        long long v = n->kind == N_INT ? (long long)n->ivalue : -(long long)n->kids[0]->ivalue;
        if (v == 0)
        {
            return "INTEGER";
        }
        if (v >= -128 && v <= 127)
        {
            return "INTEGER1";
        }
        if (v >= 128 && v <= 255)
        {
            return "BYTE";
        }
        if (v == -129 || (v >= 256 && v <= 65535))
        {
            return "INTEGER2";
        }
        return v == 65536 ? "INTEGER4" : NULL;
    }
    /* A text, one character or more: PLANC-500 G names its type "*ELSTR", an entry of the
     * compiler's own table of predeclared types (the string "*ELSTR" in the domain file,
     * beside *ELZER, *ELONE, *ELART). Measured: dcl/K4P398 INCASE 'A' on an integer range,
     * ILLEGAL DATA TYPE "*ELSTR" (0800D30B; equal on PLANC-100 F), and the warning of the
     * index list of a name that is no array (STP01-STP10: 'A', 'I4'). */
    if (n && (n->kind == N_STRING || n->kind == N_CHAR))
    {
        return "*ELSTR";
    }
    if (!t)
    {
        return NULL;
    }
    switch (t->kind)
    {
    case TY_BOOLEAN:
        return "BOOLEAN";
    case TY_INTEGER:
        return (t->bits == 0 && !t->has_range) ? "INTEGER" : NULL;
    case TY_REAL:
        /* plain REAL: "REAL" (probes FB26, K4P300, K4P314); REAL8 is not measured */
        return t->bits == 0 ? "REAL" : NULL;
    case TY_POINTER:
        return "";
    case TY_ARRAY:
        return t->name ? NULL : ""; /* an array TYPE: not measured */
    case TY_ENUM:
        return t->name;
    case TY_RECORD:
        return t->name;
    default:
        return NULL;
    }
}

/* ILLEGAL DATA TYPE "<name of the type>". When the name of the type was never seen in a
 * message of the real compiler, the message is our own and says so: it is still an error
 * (or still a warning), on the same line. */
static void type_named_message(parser *p, const planc_token *at, planc_severity sev,
                               const fe_node *n, const fe_type *t)
{
    const char *name = type_name(n, t);
    char buf[160];
    if (sev == PLANC_SEV_ERROR)
    {
        if (p->failed)
        {
            return;
        }
        p->failed = 1;
    }
    if (name)
    {
        planc_message_put(PLANC_D_ILLEGAL_DATA_TYPE, buf, sizeof buf, 0, name, NULL);
        diag_at(p, at, sev, PLANC_D_ILLEGAL_DATA_TYPE, buf);
    }
    else
    {
        fe_diag(p->res, sev, PLANC_D_ILLEGAL_DATA_TYPE, 0, at,
                "ILLEGAL DATA TYPE (a type that does not fit here; how PLANC-500 names "
                "this type in the message is not measured)");
        p->res->diags[p->res->ndiags - 1].routine = p->res->routine;
    }
}

/* May the value `v` go into a data-element of type `t`? 0: yes. 1: no, an error. 2: no,
 * and the real compiler gives a warning ILLEGAL DATA TYPE without a name before the error.
 * `param`: the data-element is a formal parameter.
 *
 * Measured (probes TYP01, TYP02, TYP03, TYP07, TYP12):
 *   into an integer or a BYTE      any integer, BYTE, #c, a number of any size (300 into
 *                                  an INTEGER1 too); nothing else
 *   into a BOOLEAN                 a BOOLEAN only
 *   into an enumeration            the same enumeration type only
 *   into a pointer                 a pointer to the same type, or NIL; not 0
 *   into a record                  the same record type only
 *   into a set                     the same set type only
 *   into a REAL                    a REAL only (not an integer, not a number without ".")
 *   into an array or BYTES         an array of the same element type, of any length; a
 *                                  string; one integer value, which fills it (probe BE33)
 *                                  - but as a parameter one integer is an error
 * An INTEGER ARRAY into BYTES is the warning and the error (probe TYP03 line 44); as a
 * parameter the error alone (probe TYP07 line 86).
 *
 * "One integer value fills it" is not a slip: "value =: bytes" puts the low byte of the
 * value into EVERY element (docs/measurements/backend-2026-10-11.md 1.20, probe BE33),
 * and "7 =: a" with an INTEGER ARRAY puts 7 into every element (program ch08/T0806,
 * docs/tutorial/new-findings.md C). So the store must be taken here.
 *
 * Returns 0 ("fits") for every pair that is in none of the tables: a target whose kind
 * is not known, a string as the target, a value that is the result of a standard routine.
 * NIL is an error only into an integer (probe TYP02); NIL into a BOOLEAN, a record or a
 * set was not measured and is passed. */
static int value_fits(const target_layout *L, const fe_node *v, const fe_type *t, int param)
{
    ty_class tc = class_of(t);
    ty_class vc;

    if (!v || tc == C_UNKNOWN || tc == C_VOID || tc == C_STR)
    {
        return 0;
    }
    if (v->kind == N_NIL)
    {
        return tc == C_INT; /* "NIL =: i": probe TYP02 */
    }
    if (swallowed_list(v))
    {
        return 1; /* "r1(NOT i, j)": ILLEGAL DATA TYPE "R1" (probe XN35) */
    }
    if (v->kind == N_LIST && !(v->type && v->type->kind == TY_SET))
    {
        return tc == C_INT; /* "pi(1,2)": probe TYP08 */
    }
    if (v->kind == N_ERROR)
    {
        return 0;
    }
    vc = class_of(v->type);
    if (vc == C_UNKNOWN || vc == C_VOID)
    {
        return 0;
    }
    /* PLANC-100 F: a REAL goes into an INTEGER (probes FMIX06, FTYP03 line 51), and a pointer to
     * one record type into a pointer to another (probe FTYP02 line 43). */
    if (L->machine == 100 && tc == C_INT && vc == C_REAL)
    {
        return 0;
    }
    if (L->machine == 100 && tc == C_PTR && vc == C_PTR && t->base && v->type->base &&
        t->base->kind == TY_RECORD && v->type->base->kind == TY_RECORD)
    {
        return 0;
    }
    switch (tc)
    {
    case C_INT:
        return vc != C_INT;
    case C_BOOL:
        return vc != C_BOOL;
    case C_REAL:
        return vc != C_REAL;
    case C_ENUM:
    case C_PTR:
    case C_REC:
    case C_SET:
        if (tc == C_PTR && vc == C_PTR && v->type->of_error)
        {
            return 1;
        }
        return vc != tc || !same_type(L, v->type, t);
    case C_ARR:
        if (vc == C_INT)
        {
            return param ? 1 : 0;
        }
        if (vc != C_ARR || same_type(L, v->type->base, t->base))
        {
            return 0;
        }
        return (!param && class_of(v->type->base) == C_INT && class_of(t->base) == C_INT) ? 2 : 1;
    default:
        return 0;
    }
}

/* The message of a value that does not fit: ILLEGAL DATA TYPE "<name>", with the warning
 * in front when value_fits said 2. */
static void misfit(parser *p, int how, const planc_token *named)
{
    if (!how || p->failed)
    {
        return;
    }
    if (how == 2)
    {
        diag_at(p, named, PLANC_SEV_WARNING, PLANC_D_ILLEGAL_DATA_TYPE,
                planc_message_head_str(PLANC_D_ILLEGAL_DATA_TYPE));
    }
    error_named(p, named, PLANC_D_ILLEGAL_DATA_TYPE);
}

/* A condition - after IF, ELSIF, WHILE and ASSERT - must be a BOOLEAN (probe TYP06). */
static void check_condition(parser *p, const fe_node *e)
{
    ty_class c;
    if (!e || p->failed || e->kind == N_ERROR)
    {
        return;
    }
    c = class_of(e->type);
    if (c != C_UNKNOWN && c != C_BOOL)
    {
        error_named(p, expr_token(p, e), PLANC_D_INVALID_CONDITION);
        /* nothing is skipped after it: "... WHILE c ENDFOR" still has its ENDFOR */
        p->failed = 0;
    }
}

/* The operands of an operator written with special characters. The message names the
 * operator (probes TYP04, TYP05). Returns the type of the result.
 *   + - * / **      no BOOLEAN, enumeration, pointer, record or array on either side
 *                   (RM 6258: both integer or both real)
 *   = ><            both sides of one kind; two enumerations of one type, two records of
 *                   one type. Any two pointers and any two sets are taken ("ip = hp",
 *                   "ds = ns"), and NIL beside anything
 *   < > <= >=       as = and, besides, no record (RM 6561) and no BOOLEAN on either side */
/* The operands of ":" that PLANC-500 G refuses (binary_step; 0800AA14 for operation code 2FH).
 * Returns RANGE_OK, or which message:
 *   RANGE_COLON  ILLEGAL DATA TYPE ":" (site 0800ABF3): a left operand of class integer or
 *                enumeration (0800ABB8-0800ABC0) and a right operand of another class
 *                (0800ABC2-0800ABCA: a REAL, K4P301; a pointer, K4P319), the other one of
 *                integer and enumeration (0800ABCC, K4P298), or an enumeration of another
 *                type (0800ABD6-0800ABEF through 0800AE7A, K4P297).
 *   RANGE_LEFT   ILLEGAL DATA TYPE "<type of the left operand>": a left operand of any other
 *                class goes to 0800AC28, which asks 0800B455 for class 8 (a pointer) on the
 *                left operand's type (0800AC2F); 0800B455 names the type it was given
 *                (descriptor 0800A21C, 0800B46B). "x IN (1.0:2.0)" "REAL" (K4P300, traced on G:
 *                0800AC28, 0800B455, 0800B469), "b : TRUE" "BOOLEAN" (K4P313), "x : 1" "REAL"
 *                (K4P314), "r : r" "REC" (K4P315), "f IN (x:x)" "REAL" (K4P318). The error ends
 *                the check: 0800B455 is not asked again for the right operand.
 *   RANGE_RIGHT  ILLEGAL DATA TYPE "<type of the right operand>": a pointer on the left and
 *                no pointer on the right (0800AC36-0800AC3D, 0800B455 again): "ip : 1"
 *                "INTEGER1" (K4P316).
 * Two pointers, a pointer implied range "first : link" (RM 3332, 4281): 0800AC44-0800AC87
 * calls 0800B32E twice with the name of the right operand (b.24): first with the type the left
 * pointer points at (the left operand's +18), then with the type the right one points at
 * (+18 of the right operand). 0800B32E (read 2026-12-13, nd500x traces of K4P317, K4P326,
 * K4P329, K4P330, K4P336, K4P341):
 *   RANGE_DOT_RECORD     the type is not of class 3 or 0AH (a record; what class 3 is was
 *                        not read) (0800B355-0800B362): IDENTIFIER USED IN DOT NOTATION IS NOT
 *                        A RECORD "<right operand>" (descriptor 0800A204, 0800B369).
 *   RANGE_DOT_COMPONENT  the record has no component of that name (the loop 0800B3EE-
 *                        0800B41F compares 10 characters, scopa at 0800B40F):
 *                        IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD COMPONENT "<right
 *                        operand>" (descriptor 0800A210, 0800B440).
 *   Each error goes up at once (ifkret), so the second call is made only after the first
 *   passed. "ip : ip2" "IP2" (K4P324), "rp : rp" COMPONENT "RP" (K4P326), "rp : ip"
 *   COMPONENT "IP" (K4P329), "ip : rp" "RP" (K4P330), "pp : q", q a pointer to INTEGER,
 *   "Q" (K4P336, second call), "op : q", q a pointer to a record with no q, COMPONENT "Q"
 *   (K4P341, second call). Not read: the kind test of the name at 0800B33B (COMPONENT at
 *   0800B341, never hit in the probes), the branch at 0800B37D (b.1C and 08008E00, which
 *   0800AC44 sets to 1; 0800B3A1 never hit) and the walk of 0800B3B2-0800B3DB (a chain at
 *   +14 of the record, base records of a variant record?); 0800B5AB, called after two
 *   passing checks (K4P347, K4P350-K4P353 compile), not read.
 *   RANGE_DOT_UNREAD     a right operand that is not a plain name: not measured, refused.
 * An operand of no known class (an earlier error, a string) is not checked. All the probes
 * above give the same message on PLANC-100 F. */
enum
{
    RANGE_OK,
    RANGE_COLON,
    RANGE_LEFT,
    RANGE_RIGHT,
    RANGE_DOT_RECORD,
    RANGE_DOT_COMPONENT,
    RANGE_DOT_UNREAD
};
/* One call of 0800B32E (above): the type a pointer points at, and the name of the link. */
static int range_dot_check(const fe_type *ptr, const fe_sym *link)
{
    const fe_type *rec = ptr ? ptr->base : NULL;
    const fe_sym *f;
    if (!rec || rec->kind != TY_RECORD)
    {
        return RANGE_DOT_RECORD;
    }
    for (f = rec->fields; f; f = f->next)
    {
        if (strcmp(f->key, link->key) == 0)
        {
            return RANGE_OK;
        }
    }
    return RANGE_DOT_COMPONENT;
}
static int range_types_refused(parser *p, const fe_node *bin)
{
    const fe_node *l = bin->kids[0];
    const fe_node *r = bin->kids[1];
    ty_class lc;
    ty_class rc;
    if (!l || !r)
    {
        return RANGE_OK;
    }
    lc = class_of(l->type);
    rc = class_of(r->type);
    if (lc == C_UNKNOWN || lc == C_VOID || lc == C_STR || rc == C_UNKNOWN || rc == C_VOID ||
        rc == C_STR)
    {
        return RANGE_OK;
    }
    if (lc == C_INT || lc == C_ENUM)
    {
        if (lc != rc || (lc == C_ENUM && !same_type(p->lay, l->type, r->type)))
        {
            return RANGE_COLON;
        }
        return RANGE_OK;
    }
    if (lc != C_PTR)
    {
        return RANGE_LEFT;
    }
    if (rc != C_PTR)
    {
        return RANGE_RIGHT;
    }
    if (r->kind != N_NAME || !r->sym)
    {
        return RANGE_DOT_UNREAD;
    }
    {
        int how = range_dot_check(l->type, r->sym);
        return how != RANGE_OK ? how : range_dot_check(r->type, r->sym);
    }
}

static fe_type *check_binary(parser *p, fe_node *bin, const planc_token *op)
{
    const fe_node *l = bin->nkids > 0 ? bin->kids[0] : NULL;
    const fe_node *r = bin->nkids > 1 ? bin->kids[1] : NULL;
    ty_class lc;
    ty_class rc;
    int bad = 0;
    int relation = binary_strength(bin->op) == 6;

    if (!l || !r || p->failed || bin->kind != N_BINARY)
    {
        return relation ? &p->ty_bool : (l ? l->type : NULL);
    }
    lc = class_of(l->type);
    rc = class_of(r->type);
    if (relation)
    {
        if (l->kind == N_NIL || r->kind == N_NIL || lc == C_UNKNOWN || rc == C_UNKNOWN)
        {
            bad = 0;
        }
        else if (lc != rc)
        {
            /* measured for an integer beside a BOOLEAN, an enumeration and a pointer;
             * a string beside BYTES is taken (probe GEN28), other mixes are not
             * measured */
            bad = (lc == C_INT || lc == C_BOOL || lc == C_ENUM || lc == C_PTR) &&
                  (rc == C_INT || rc == C_BOOL || rc == C_ENUM || rc == C_PTR);
        }
        else if ((lc == C_ENUM || lc == C_REC) && !same_type(p->lay, l->type, r->type))
        {
            bad = 1;
        }
        else if ((bin->op != PLANC_OP_EQ && bin->op != PLANC_OP_NE &&
                  (lc == C_REC || lc == C_BOOL)) ||
                 (p->lay->machine == 100 && lc == C_REC)) /* F: no relation on records (FTYP05) */
        {
            bad = 1;
        }
    }
    else
    {
        bad = lc == C_BOOL || lc == C_ENUM || lc == C_PTR || lc == C_REC || lc == C_ARR ||
              rc == C_BOOL || rc == C_ENUM || rc == C_PTR || rc == C_REC || rc == C_ARR;
    }
    /* a REAL beside an INTEGER, in either order, in arithmetic and in a relation: ILLEGAL
     * DATA TYPE "<operator>" (probes MIX01-MIX04, MIX07; REAL beside REAL is taken, MIX05,
     * MIX08; "r ** 2" is taken: probe GEN25) */
    if (bin->op != PLANC_OP_POWER &&
        ((lc == C_REAL && rc == C_INT) || (lc == C_INT && rc == C_REAL)))
    {
        bad = 1;
    }
    /* ** with a REAL exponent, whatever the base: ILLEGAL DATA TYPE "**" (probe RX07: REAL **
     * REAL and INTEGER ** REAL; the exponent of a REAL base is an INTEGER, F AXI, probe RX01) */
    if (bin->op == PLANC_OP_POWER && rc == C_REAL && p->lay->machine != 100)
    {
        bad = 1;
    }
    /* the "value" of a routine without an out-value is no operand: "2 + 3 twice show" is
     * 2 + (3 twice show), and show has no value (tutorial T1013) */
    if (lc == C_VOID || rc == C_VOID || swallowed_list(l) || swallowed_list(r))
    {
        bad = 1; /* "i + NOT j, k": ILLEGAL DATA TYPE "+" (probes XN06, XN15) */
    }
    if (bad)
    {
        error_named(p, op, PLANC_D_ILLEGAL_DATA_TYPE);
    }
    return relation ? &p->ty_bool : l->type;
}

/* The operand of a prefix operator: - ++ -- (probes TYP04, TYP12: no BOOLEAN and no
 * enumeration; a pointer and a BYTE are taken by ++ and --). */
static void check_unary(parser *p, const fe_node *un, const planc_token *op)
{
    ty_class c;
    if (!un->nkids || !un->kids[0] || p->failed)
    {
        return;
    }
    c = class_of(un->kids[0]->type);
    if (c == C_BOOL || c == C_ENUM)
    {
        error_named(p, op, PLANC_D_ILLEGAL_DATA_TYPE);
    }
}

/* The operands of a standard operator written as a word, and the type of its result.
 * `call` has the operands as its kids. The message names the operator (probes TYP04,
 * TYP05, TYP12).
 *   AND OR XOR   both sides of one kind: integers, BOOLEANs, sets, enumerations. Two
 *                sets of different types are taken, and the result then does not fit a
 *                set of the left type ("ds AND ns =: ds" is ILLEGAL DATA TYPE "DS"): the
 *                result is given the type of the right side. Two enumerations are taken
 *                and the result does not fit the enumeration ("c AND c2 =: c" is ILLEGAL
 *                DATA TYPE "C"): the result is given the type INTEGER - what it really
 *                is was not measured further.
 *   NOT          no enumeration and no pointer
 *   ABS          no BOOLEAN and no enumeration; of a set it is an integer (RM 6442)
 *   MOD SHIFT    integers only (RM 6302; measured with a BOOLEAN on the right)
 *   SUCC PRED    an enumeration: no integer and no BOOLEAN (measured for SUCC; PRED on an
 *                integer was not measured and gets the message of SUCC here - a message
 *                without a probe, named as such in
 *                docs/measurements/types-2026-10-12.md section 8)
 *   IN           with a set on the right, the left side must be of the kind the set's
 *                members are; a list of values on the right is not checked ("c IN (red,
 *                apple)" and "i IN (1, red)" are taken) */
/* The leftmost token of an operand (its first name or number). */
static uint32_t leftmost_tok(const fe_node *n)
{
    while ((n->kind == N_RANGE || n->kind == N_BINARY) && n->nkids && n->kids[0])
    {
        n = n->kids[0];
    }
    return n->tok;
}

/* The member type of the set that a list of values or a range on the right of IN stands for,
 * as PLANC-500 G works it out (0800AA14, operation code 2EH ","; 0800AC08 for ":"):
 *   - a range a:b is a set (class 0CH, made by 0800B79A with 3, 0CH) of the type of a;
 *   - "x , y" (left to right): when x is such a set its type is kept (0800AB6E), else when y
 *     is one the type of y (0800AB7B), else a new set of the type of x (0800AB88);
 *   - before that the classes are compared, a set by its member's class (0800AB08-0800AB34);
 *     two classes that differ are taken when both operands are integers or enumerations
 *     (and class 9, not read), else ILLEGAL DATA TYPE "," (0800AB39-0800AB59, site 0800AB59).
 * So "(1, red)" stands for a set of integers, "(apple, red)" for a set of fru, "(red:green,
 * apple)" for a set of col, and "(1:2, red)" is ILLEGAL DATA TYPE "," (probes dcl/K4P309-
 * K4P312, TYP05 lines 63 and 64; G and F alike). Only integers, enumerations and ranges of
 * them were measured; a list with another class in it gives no base (no check).
 * Returns 1 when the "," message was given; the error goes to the expression's catcher. */
static int in_list_base(parser *p, const fe_node *b, const fe_type **base)
{
    const fe_type *acc;
    int acc_set;
    uint32_t k;
    if (b->kind == N_RANGE)
    {
        *base = b->nkids ? b->kids[0]->type : NULL;
        return 0;
    }
    if (!b->nkids || !b->kids[0])
    {
        return 0;
    }
    acc_set = b->kids[0]->kind == N_RANGE;
    acc = acc_set ? (b->kids[0]->nkids ? b->kids[0]->kids[0]->type : NULL) : b->kids[0]->type;
    for (k = 1; k < b->nkids; k++)
    {
        const fe_node *x = b->kids[k];
        int x_set;
        const fe_type *xt;
        ty_class lc;
        ty_class rc;
        if (!x)
        {
            return 0;
        }
        x_set = x->kind == N_RANGE;
        xt = x_set ? (x->nkids ? x->kids[0]->type : NULL) : x->type;
        lc = class_of(acc);
        rc = class_of(xt);
        if ((lc != C_INT && lc != C_ENUM) || (rc != C_INT && rc != C_ENUM))
        {
            *base = NULL; /* not measured */
            return 0;
        }
        if (lc != rc && (acc_set || x_set))
        {
            uint32_t at = leftmost_tok(x);
            const planc_token *comma = &p->t[at > 0 ? at - 1 : at];
            error_named(p, comma, PLANC_D_ILLEGAL_DATA_TYPE);
            while (tk(p)->kind != PLANC_TOK_EOS && tk(p)->kind != PLANC_TOK_EOF &&
                   !stops_catcher(tk(p)))
            {
                next(p);
            }
            p->failed = 1;
            return 1;
        }
        if (!acc_set && x_set)
        {
            acc = xt;
        }
        acc_set = 1;
    }
    *base = acc;
    return 0;
}

static void check_std(parser *p, fe_node *call, const planc_token *op)
{
    const char *k = call->sym->key;
    const fe_node *a = call->nkids > 0 ? call->kids[0] : NULL;
    const fe_node *b = call->nkids > 1 ? call->kids[1] : NULL;
    ty_class ac;
    ty_class bc;
    int bad = 0;

    if (!a || p->failed)
    {
        return;
    }
    if (strcmp(k, "NOT") != 0 && (swallowed_list(a) || swallowed_list(b)))
    {
        /* "i AND j, 3" is i AND (j, 3): ILLEGAL DATA TYPE "AND" (probes XN30-XN32, XN43) */
        error_named(p, op, PLANC_D_ILLEGAL_DATA_TYPE);
        return;
    }
    ac = class_of(a->type);
    bc = b ? class_of(b->type) : C_UNKNOWN;
    if (strcmp(k, "AND") == 0 || strcmp(k, "OR") == 0 || strcmp(k, "XOR") == 0)
    {
        if (!b || ac == C_UNKNOWN || bc == C_UNKNOWN)
        {
            return;
        }
        bad = ac != bc;
        call->type = ac == C_SET ? b->type : ac == C_ENUM ? &p->ty_int : a->type;
    }
    else if (strcmp(k, "NOT") == 0)
    {
        bad = ac == C_ENUM || ac == C_PTR;
        if (ac != C_UNKNOWN)
        {
            call->type = a->type;
        }
    }
    else if (strcmp(k, "ABS") == 0)
    {
        bad = ac == C_BOOL || ac == C_ENUM;
        if (ac == C_SET)
        {
            call->type = &p->ty_int;
        }
        else if (ac == C_INT || ac == C_REAL)
        {
            call->type = a->type;
        }
    }
    else if (strcmp(k, "MOD") == 0 || strcmp(k, "SHIFT") == 0)
    {
        bad = (ac != C_UNKNOWN && ac != C_INT) || (bc != C_UNKNOWN && bc != C_INT);
        if (ac == C_INT)
        {
            call->type = a->type;
        }
    }
    else if (strcmp(k, "SUCC") == 0 || strcmp(k, "PRED") == 0)
    {
        bad = ac == C_INT || ac == C_BOOL;
        if (ac == C_ENUM)
        {
            call->type = a->type;
        }
    }
    else if (strcmp(k, "BIT_POSITI") == 0)
    {
        /* a plain INTEGER data-element is no record component: INVALID PARAMETER LIST with
         * the word cut to ten letters (probe STL19; BIT_SIZE and SIZE take it, STL17,
         * STL18) */
        if (a->kind == N_NAME && a->sym && a->sym->kind == SY_VAR && ac == C_INT)
        {
            char buf[300];
            planc_message_put(PLANC_D_INVALID_PARAMETER_LIST, buf, sizeof buf, 100, k, NULL);
            error_text(p, op, PLANC_D_INVALID_PARAMETER_LIST, buf);
        }
        return;
    }
    else if (strcmp(k, "IN") == 0)
    {
        const fe_type *base = NULL;
        if (b && bc == C_SET && b->type->base)
        {
            base = b->type->base;
        }
        else if (b && (b->kind == N_LIST || b->kind == N_RANGE))
        {
            if (in_list_base(p, b, &base))
            {
                return; /* ILLEGAL DATA TYPE "," given, the statement given up */
            }
        }
        if (base && ac != C_UNKNOWN && class_of(base) != C_UNKNOWN &&
            (bc == C_SET || ((ac == C_INT || ac == C_ENUM) &&
                             (class_of(base) == C_INT || class_of(base) == C_ENUM))))
        {
            /* a list or range: only integers and enumerations were measured; other members
             * are not checked */
            /* PLANC-500 G 0800AA14 for operation code 17H (IN), site 0800AAE0: an integer on
             * the left wants members of class integer (0800AA6B-0800AA7D); an enumeration on
             * the left wants members of its own type (0800AA8F, 0800AA99-0800AAAF through
             * 0800AE7A). Probes dcl/K4P302-K4P305, K4P308-K4P310 (G and F alike); TYP05
             * lines 59 and 62. */
            bad = ac != class_of(base) || (ac == C_ENUM && !same_type(p->lay, a->type, base));
        }
    }
    else
    {
        return;
    }
    if (bad)
    {
        error_named(p, op, PLANC_D_ILLEGAL_DATA_TYPE);
    }
}

/* The types whose parameters get the READ / WRITE check of a formal parameter passed on as
 * an argument (check_user_call; probes RWA1 to RWA4, RWB1 to RWB11, the same on PLANC-100 F
 * and PLANC-500 G). BYTES, a record and a whole array are not checked by the real compilers
 * (RWB6, RWB7, RWB10); a set, a routine and a label were not measured and are not checked. */
static int access_checked_type(const fe_type *t)
{
    switch (t->kind)
    {
    case TY_INTEGER:
    case TY_BOOLEAN:
    case TY_REAL:
    case TY_POINTER:
    case TY_ENUM:
        return 1;
    default:
        return 0;
    }
}

/* A call of a routine of the program: its in-value and its parameters against what the
 * routine was declared with. `first` is the kid the parameters start at (1 when kid 0 is
 * the in-value). The messages name the routine (probes TYP07, TYP08):
 *   - an in-value or a parameter that does not fit              ILLEGAL DATA TYPE "<R>"
 *   - another number of parameters than declared, for a
 *     routine with two or more                                  INVALID PARAMETER LIST "<R>"
 *   - a number or an expression for a WRITE parameter           INVALID ACTUAL PARAMETER,
 *                                                               FORMAL PARAMETER DECLARED AS WRITE
 * A routine name that stands for several routines (a family, R-014) is not checked: which
 * of them a call means is not worked out here.
 *
 * Limits of what is checked, each as far as the probes go:
 *   - the WRITE rule looks only at a number and at an expression with an operator
 *     written in special characters ("pw(1)", "pw(i + 1)", probe TYP07). A call, a word
 *     operator (i MOD 2) or a unary minus for a WRITE parameter was not measured and is
 *     passed.
 *   - INVALID PARAMETER LIST is given only for a routine with two or more parameters.
 *     With one parameter, "pi(1,2)" is one operand, a list, and so ILLEGAL DATA TYPE
 *     "PI" (value_fits; probe TYP08); with none, "pv(1)" is ILLEGAL DATA TYPE "PV"
 *     (parse_prefix_call).
 *   - another integer size than the formal parameter's is taken (T-10; "p1(300)" for an
 *     INTEGER1). */
static void check_user_call(parser *p, const fe_node *call, const planc_token *name, uint32_t first)
{
    const fe_type *rt = call->sym ? call->sym->type : NULL;
    uint32_t i;
    uint32_t nargs;

    if (!rt || rt->kind != TY_ROUTINE || call->sym->std || call->sym->family || p->failed)
    {
        return;
    }
    if (first == 1 && call->nkids && value_fits(p->lay, call->kids[0], rt->in, 0))
    {
        error_named(p, name, PLANC_D_ILLEGAL_DATA_TYPE);
        return;
    }
    nargs = call->nkids - first;
    if (rt->nparams >= 2 && nargs != (uint32_t)rt->nparams)
    {
        error_named(p, name, PLANC_D_INVALID_PARAMETER_LIST);
        return;
    }
    for (i = 0; i < nargs && (int)i < rt->nparams; i++)
    {
        const fe_node *a = call->kids[first + i];
        const fe_type *ft = rt->params[i];
        if (!a || !ft)
        {
            continue;
        }
        if (value_fits(p->lay, a, ft, 1))
        {
            error_named(p, name, PLANC_D_ILLEGAL_DATA_TYPE);
            return;
        }
        /* A formal parameter of the calling routine (also of a routine around it) as the
         * argument: its access must hold the access of the parameter it is given for. A
         * value parameter counts as READ. Else ILLEGAL DATA TYPE "<R>". Measured the same on
         * PLANC-100 F and PLANC-500 G (probes RWA1 to RWA4 for INTEGER, RWB1 to RWB11 for
         * the other types): a value, READ or WRITE parameter for a READ WRITE one; a value or
         * READ parameter for a WRITE one; a WRITE parameter for a READ one. Checked for
         * INTEGER, INTEGER1, INTEGER2, INTEGER4, BOOLEAN, REAL, a pointer and an enumeration.
         * Not checked, as the real compilers: BYTES, a record and a whole array get no
         * message for any of the twelve pairs (RWB6, RWB7, RWB10). Other types (a set, a
         * routine, a label): not measured, passed. */
        if (a->kind == N_NAME && a->sym && a->sym->kind == SY_VAR && a->sym->formal &&
            a->sym->type && access_checked_type(a->sym->type) && access_checked_type(ft))
        {
            unsigned have = a->sym->type->access ? a->sym->type->access : ACC_READ;
            if (ft->access & ~have)
            {
                error_named(p, name, PLANC_D_ILLEGAL_DATA_TYPE);
                return;
            }
        }
        /* a named constant for a WRITE parameter: as a number (probes RWA1, RWA2 line 15) */
        if ((ft->access & ACC_WRITE) &&
            (a->kind == N_INT || a->kind == N_BINARY ||
             (a->kind == N_NAME && a->sym && a->sym->kind == SY_CONST)))
        {
            error_text(p, &p->t[a->tok], PLANC_D_ACTUAL_NOT_WRITE,
                       planc_message_text(PLANC_D_ACTUAL_NOT_WRITE));
            return;
        }
    }
}

/* Does a statement end the routine on every way through it? Only the shapes that were
 * measured are judged (probe TYP09): RETURN and ERRETURN do; an IF does when it has an
 * ELSE and every group ends so; a CASE does when every group ends so; a store, a call, an
 * IF without ELSE, a loop and a GO do not (probe RRQ1). Returns 1
 * (it does), 0 (it does not), -1 (another kind of statement: not measured). */
static int ends_routine(const fe_node *st)
{
    uint32_t i;
    if (!st)
    {
        return -1;
    }
    switch (st->kind)
    {
    case N_RETURN:
    case N_ERRETURN:
        return 1;
    case N_EXPR:
        return 0;
    case N_IF:
        if (st->nkids % 2 == 0)
        {
            return 0; /* no ELSE */
        }
        for (i = 1; i < st->nkids; i += (i + 2 < st->nkids) ? 2 : 1)
        {
            const fe_node *b = st->kids[i];
            int r;
            if (!b || b->kind != N_BLOCK || !b->nkids)
            {
                return -1;
            }
            r = ends_routine(b->kids[b->nkids - 1]);
            if (r != 1)
            {
                return r;
            }
        }
        return 1;
    case N_CASE:
        /* every INCASE group, and the ELSE group when there is one, must end so; a CASE
         * without ELSE whose groups all end with a RETURN gets no warning (probe RRQ1,
         * r7 to r9, both real compilers) */
        if (st->nkids < 2)
        {
            return -1;
        }
        for (i = 1; i < st->nkids; i++)
        {
            const fe_node *b = st->kids[i];
            int r;
            if (b && b->kind == N_INCASE)
            {
                b = b->nkids ? b->kids[b->nkids - 1] : NULL;
            }
            if (!b || b->kind != N_BLOCK || !b->nkids)
            {
                return -1;
            }
            r = ends_routine(b->kids[b->nkids - 1]);
            if (r != 1)
            {
                return r;
            }
        }
        return 1;
    case N_FOR:
    case N_DO:
    case N_WHILE:
    case N_GO:
        /* a loop, even DO ... ENDDO with only a RETURN in it, and a GO do not end the
         * routine for the real compilers (probe RRQ1, r4 to r6 and r11) */
        return 0;
    default:
        return -1;
    }
}

/* FOR variable IN list (probes TYP06, TYP13, TYP14, TYP15). Returns 1 when an error was
 * given.
 *   - an implied range that starts with a BOOLEAN and ends with something else:
 *     ILLEGAL DATA TYPE "BOOLEAN" (seen for "f:3"; the name is the type of the first end)
 *   - a control variable that is a BOOLEAN, or values of another kind than the variable
 *     (an enumeration range for an integer, numbers for an enumeration or a pointer):
 *     ILLEGAL DATA TYPE "IN"
 * A set or an array in the list is not looked at. This line used to say "FOR over a set
 * is not measured". Since then program ch13/T1306 showed that "FOR d IN set" runs d
 * through the members in rising order and ch12/T1206 that "FOR ip IN ia" gives the
 * address of each element (docs/tutorial/new-findings.md C). What is still not measured
 * is which TYPES of control variable the real compiler refuses for a set or an array, so
 * no message is given for them.
 *
 * After the error the caller (parse_statement) skips the rest of the line: the ENDFOR
 * on it is lost, as in the real compiler (probes TYP13-TYP15). */
static int check_for(parser *p, const fe_node *n, const planc_token *in)
{
    ty_class vc;
    uint32_t i;

    if (n->nkids < 2 || !n->kids[0])
    {
        return 0;
    }
    vc = class_of(n->kids[0]->type);
    for (i = 1; i < n->nkids; i++)
    {
        const fe_node *it = n->kids[i];
        const fe_node *first = it;
        ty_class ic;
        if (!it)
        {
            continue;
        }
        if (it->kind == N_RANGE && it->nkids == 2 && it->kids[0] && it->kids[1])
        {
            ty_class ec = class_of(it->kids[1]->type);
            first = it->kids[0];
            if (class_of(first->type) == C_BOOL && ec != C_UNKNOWN && ec != C_BOOL)
            {
                type_named_message(p, &p->t[first->tok], PLANC_SEV_ERROR, first, first->type);
                return 1;
            }
        }
        ic = class_of(first->type);
        if (vc == C_UNKNOWN || ic == C_SET || ic == C_ARR)
        {
            continue;
        }
        if (vc == C_BOOL || (ic != C_UNKNOWN && ic != vc))
        {
            error_named(p, in, PLANC_D_ILLEGAL_DATA_TYPE);
            return 1;
        }
    }
    return 0;
}

/* The values of one INCASE list against the selector, whose kind is `sc` (probes TYP11,
 * TYP16-TYP19). The message names the TYPE of the value:
 *   - a number where the selector is an enumeration, a BOOLEAN or a pointer
 *     (ILLEGAL DATA TYPE "INTEGER1" for 1)
 *   - an enumeration literal or a BOOLEAN where the selector is an integer
 *     (ILLEGAL DATA TYPE "COL", "BOOLEAN")
 * A literal of another enumeration than the selector's is taken. A value of the right
 * kind that is not known at compile time - a data-element - is ILLEGAL SYNTAX "<name>".
 * After any of these the CASE goes on as if nothing had happened. */
static void check_incase(parser *p, const fe_node *arm, ty_class sc, const planc_token *in,
                         uint32_t *walked)
{
    uint32_t i;
    uint32_t k;
    *walked = 0; /* the values before the one that gave ILLEGAL SYNTAX in the member walk */
    for (i = 0; i < arm->nkids; i++)
    {
        const fe_node *item = arm->kids[i];
        for (k = 0; item && k < (item->kind == N_RANGE ? item->nkids : 1u); k++)
        {
            fe_node *v = item->kind == N_RANGE ? item->kids[k] : arm->kids[i];
            ty_class vc;
            int32_t dummy;
            if (!v || v->kind == N_ERROR)
            {
                continue;
            }
            vc = class_of(v->type);
            if (((sc == C_BOOL || sc == C_PTR || sc == C_ENUM) && vc == C_INT) ||
                (sc == C_INT && (vc == C_ENUM || vc == C_BOOL)))
            {
                type_named_message(p, in, PLANC_SEV_ERROR, v, v->type);
                return;
            }
            if (vc != C_UNKNOWN && vc != C_INT && vc != C_ENUM)
            {
                /* PLANC-500 G, the INCASE list reader (0800D2D8-0800D30B): a value whose type
                 * is of a class other than 4 (integer) and 7 (enumeration) is ILLEGAL DATA
                 * TYPE named by that type (descriptor 0800A40C), before the member walk:
                 * dcl/K4P398 'A' ("*ELSTR", traced: 0800D30B reached, 0800D12E not), K4P399
                 * 1.0 ("REAL"), K4P400 TRUE ("BOOLEAN"); equal on PLANC-100 F */
                type_named_message(p, in, PLANC_SEV_ERROR, v, v->type);
                return;
            }
            if (member_value(p->lay, v, &dummy))
            {
                continue;
            }
            if (v->kind == N_NAME && item->kind != N_RANGE)
            {
                /* the walk takes the list from the left, each value into the CASE's member
                 * set as it is met (0800D0EB), so the values before this one are in the set:
                 * dcl/K4P396 "INCASE 1, x" on PLANC-100 F gives one REQUIRE ELSE fewer than
                 * K4P393 "INCASE x" (7 against 8) */
                *walked = i;
                error_named(p, &p->t[v->tok], PLANC_D_ILLEGAL_SYNTAX);
                return;
            }
            if (item->kind == N_RANGE)
            {
                /* PLANC-500 G's member walk 0800D12E takes a ":" node's two ends by their word
                 * +18 (0800D190-0800D1A3) whatever they are, and sets the members from one to
                 * the other (0800D1AF); for "1 : x" that word of the data-element gave no
                 * member and no message (dcl/K4P397, traced: 0800D190 reached, 0800D1AF not;
                 * equal on PLANC-100 F). What the word holds for a data-element was not read.
                 * On the ND-500 the range is taken as no member (lower.c, case_unknown_end;
                 * G's object for K4P397 has a table of one entry); PLANC-100 F's code was
                 * not measured, so the ND-100 refuses it. */
                if (p->lay->machine != 100)
                {
                    continue;
                }
                fe_refuse(p->res, &p->t[v->tok],
                          "an INCASE range with an end that is not known at compile time "
                          "(PLANC-500 G 0800D190 takes the word +18 of the end, not read)");
                p->failed = 1;
                return;
            }
            if (v->kind == N_BINARY || v->kind == N_UNARY)
            {
                /* the member walk 0800D12E, a node of class 1 whose operator entry (+6) has
                 * an operation code other than "," (2EH) and ":" (2FH): ILLEGAL SYNTAX named
                 * by that entry (descriptor 0800A3F4 at 0800D1BE, raiser 0800500A); traced
                 * on dcl/K4P394 "INCASE 1 + x" (ILLEGAL SYNTAX "+"), equal on PLANC-100 F. A
                 * value worked out at compile time is a constant leaf (0800D1F4, K4P395). */
                *walked = i;
                error_named(p, &p->t[v->tok], PLANC_D_ILLEGAL_SYNTAX);
                return;
            }
        }
    }
}

/* Has every literal of the enumeration `t` its bit in `all`? */
static int covers(const fe_type *t, const uint8_t *all)
{
    const fe_sym *f;
    int at = 0;
    if (!t || t->kind != TY_ENUM)
    {
        return 1;
    }
    for (f = t->fields; f; f = f->next, at++)
    {
        if (at > 255 || !(all[at >> 3] & (1u << (at & 7))))
        {
            return 0;
        }
    }
    return 1;
}
