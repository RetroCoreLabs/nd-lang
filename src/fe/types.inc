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
 */

/* What kind of value a type holds, as far as the checks tell kinds apart. */
typedef enum {
    C_UNKNOWN,  /* not known (an earlier error, the result of a standard routine): no check */
    C_INT,      /* INTEGER of every size and range, and BYTE: they mix freely (probe TYP02,
                   "by =: i", "i =: by", "by =: b1" are taken) */
    C_BOOL, C_ENUM, C_PTR, C_REC, C_SET, C_REAL,
    C_ARR,      /* an array as a whole, BYTES too */
    C_STR,      /* a string literal */
    C_VOID      /* the "value" of a routine without an out-value */
} ty_class;

static ty_class class_of(const fe_type *t)
{
    if (!t)
        return C_UNKNOWN;
    switch (t->kind) {
    case TY_INTEGER: case TY_BYTE: return C_INT;
    case TY_BOOLEAN: return C_BOOL;
    case TY_ENUM:    return C_ENUM;
    case TY_POINTER: return C_PTR;
    case TY_RECORD:  return C_REC;
    case TY_SET:     return C_SET;
    case TY_REAL:    return C_REAL;
    case TY_ARRAY:   return C_ARR;
    case TY_STRING:  return C_STR;
    case TY_VOID:    return C_VOID;
    default:         return C_UNKNOWN;
    }
}

/* Are two types the same type, as far as the real compiler was seen to tell them apart?
 * A type that is not known is the same as anything: nothing is reported about it. Two
 * integers are the same when they take the same number of bytes (probe DCL41: an INTEGER
 * POINTER and an INTEGER2 POINTER are not the same). Records and enumerations are the same
 * when they are one declaration: every copy of a named type shares the list of its
 * components or literals. A variant of a record (RM 5272) is not told apart from any
 * other record: not measured. */
static int same_type(const fe_type *a, const fe_type *b)
{
    uint32_t sa, sb, al;
    if (!a || !b || a == b || a->kind == TY_ERROR || b->kind == TY_ERROR)
        return 1;
    if (a->kind != b->kind)
        return 0;
    switch (a->kind) {
    case TY_INTEGER:
        if (!type_size(a, &sa, &al) || !type_size(b, &sb, &al))
            return 1;
        return sa == sb;
    case TY_RECORD:
        return a->fields == b->fields || a->base || b->base;
    case TY_ENUM:
        return a->fields == b->fields;
    case TY_POINTER: case TY_ARRAY: case TY_SET:
        return same_type(a->base, b->base);
    default:
        return 1;
    }
}

/* The token the real compiler names an expression by in a message about it: the operator
 * that is worked out last, or for a single operand its name - for a component the name of
 * the component, for an array element the name of the array, for IND the name of the
 * pointer (probe TYP06: "IF i + j" is named "+", "IF ia(2)" "IA", "IF v1.ra" "RA", "IF - i"
 * "-", "IF i =: j" "=:", "IF 1" has an empty name; probe TYP10: a store into "v1.ra",
 * "ia(2)", "IND ip", "m2(1,2)" names "RA", "IA", "IP", "M2"). */
static const planc_token *expr_token(parser *p, const fe_node *n)
{
    for (;;) {
        if (n->kind == N_INDEX && n->nkids && n->kids[0])
            n = n->kids[0];
        else if (n->kind == N_FIELD && n->ivalue)
            return &p->t[n->ivalue];                 /* the component's name */
        else if (n->kind == N_CALL && n->sym && n->sym->std && n->nkids == 1 && n->kids[0] &&
                 strcmp(n->sym->key, "IND") == 0)
            n = n->kids[0];
        else
            return &p->t[n->tok];
    }
}

/* How the real compiler names the type of a value in a message. Only the names that were
 * seen are given; NULL for every other type.
 *   BOOLEAN               "BOOLEAN"    (probes TYP10, TYP11, TYP12, TYP14, TYP19)
 *   INTEGER               "INTEGER"    (probe TYP12, "IND i")
 *   the number 1          "INTEGER1"   (probes TYP11, TYP16: a small number has the
 *                                       smallest integer type that holds it; seen for 1)
 *   a named enumeration   its name     (probe TYP17, "COL")
 *   a pointer             ""           (probes TYP10, TYP11: no name at all) */
static const char *type_name(const fe_node *n, const fe_type *t)
{
    if (n && n->kind == N_INT)
        return n->ivalue <= 127 ? "INTEGER1" : NULL;
    if (!t)
        return NULL;
    switch (t->kind) {
    case TY_BOOLEAN: return "BOOLEAN";
    case TY_INTEGER: return (t->bits == 0 && !t->has_range) ? "INTEGER" : NULL;
    case TY_POINTER: return "";
    case TY_ENUM:    return t->name;
    default:         return NULL;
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
    if (sev == PLANC_SEV_ERROR) {
        if (p->failed)
            return;
        p->failed = 1;
    }
    if (name) {
        snprintf(buf, sizeof buf, "ILLEGAL DATA TYPE \"%s\"", name);
        diag_at(p, at, sev, PLANC_D_ILLEGAL_DATA_TYPE, buf);
    } else {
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
 * parameter the error alone (probe TYP07 line 86). */
static int value_fits(const fe_node *v, const fe_type *t, int param)
{
    ty_class tc = class_of(t), vc;

    if (!v || tc == C_UNKNOWN || tc == C_VOID || tc == C_STR)
        return 0;
    if (v->kind == N_NIL)
        return tc == C_INT;                          /* "NIL =: i": probe TYP02 */
    if (v->kind == N_LIST && !(v->type && v->type->kind == TY_SET))
        return tc == C_INT;                          /* "pi(1,2)": probe TYP08 */
    if (v->kind == N_ERROR)
        return 0;
    vc = class_of(v->type);
    if (vc == C_UNKNOWN || vc == C_VOID)
        return 0;
    switch (tc) {
    case C_INT:  return vc != C_INT;
    case C_BOOL: return vc != C_BOOL;
    case C_REAL: return vc != C_REAL;
    case C_ENUM: case C_PTR: case C_REC: case C_SET:
        return vc != tc || !same_type(v->type, t);
    case C_ARR:
        if (vc == C_INT)
            return param ? 1 : 0;
        if (vc != C_ARR || same_type(v->type->base, t->base))
            return 0;
        return (!param && class_of(v->type->base) == C_INT && class_of(t->base) == C_INT)
               ? 2 : 1;
    default:
        return 0;
    }
}

/* The message of a value that does not fit: ILLEGAL DATA TYPE "<name>", with the warning
 * in front when value_fits said 2. */
static void misfit(parser *p, int how, const planc_token *named)
{
    if (!how || p->failed)
        return;
    if (how == 2)
        diag_at(p, named, PLANC_SEV_WARNING, PLANC_D_ILLEGAL_DATA_TYPE, "ILLEGAL DATA TYPE");
    error_named(p, named, PLANC_D_ILLEGAL_DATA_TYPE, "ILLEGAL DATA TYPE");
}

/* A condition - after IF, ELSIF, WHILE and ASSERT - must be a BOOLEAN (probe TYP06). */
static void check_condition(parser *p, const fe_node *e)
{
    ty_class c;
    if (!e || p->failed || e->kind == N_ERROR)
        return;
    c = class_of(e->type);
    if (c != C_UNKNOWN && c != C_BOOL) {
        error_named(p, expr_token(p, e), PLANC_D_TYPE_CHECK, "INVALID CONDITIONAL EXPRESSION");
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
static fe_type *check_binary(parser *p, fe_node *bin, const planc_token *op)
{
    const fe_node *l = bin->nkids > 0 ? bin->kids[0] : NULL;
    const fe_node *r = bin->nkids > 1 ? bin->kids[1] : NULL;
    ty_class lc, rc;
    int bad = 0, relation = binary_strength(bin->op) == 6;

    if (!l || !r || p->failed || bin->kind != N_BINARY)
        return relation ? &p->ty_bool : (l ? l->type : NULL);
    lc = class_of(l->type);
    rc = class_of(r->type);
    if (relation) {
        if (l->kind == N_NIL || r->kind == N_NIL || lc == C_UNKNOWN || rc == C_UNKNOWN)
            bad = 0;
        else if (lc != rc)
            /* measured for an integer beside a BOOLEAN, an enumeration and a pointer;
             * a string beside BYTES is taken (probe GEN28), other mixes are not
             * measured */
            bad = (lc == C_INT || lc == C_BOOL || lc == C_ENUM || lc == C_PTR) &&
                  (rc == C_INT || rc == C_BOOL || rc == C_ENUM || rc == C_PTR);
        else if ((lc == C_ENUM || lc == C_REC) && !same_type(l->type, r->type))
            bad = 1;
        else if (bin->op != PLANC_OP_EQ && bin->op != PLANC_OP_NE &&
                 (lc == C_REC || lc == C_BOOL))
            bad = 1;
    } else
        bad = lc == C_BOOL || lc == C_ENUM || lc == C_PTR || lc == C_REC || lc == C_ARR ||
              rc == C_BOOL || rc == C_ENUM || rc == C_PTR || rc == C_REC || rc == C_ARR;
    if (bad)
        error_named(p, op, PLANC_D_ILLEGAL_DATA_TYPE, "ILLEGAL DATA TYPE");
    return relation ? &p->ty_bool : l->type;
}

/* The operand of a prefix operator: - ++ -- (probes TYP04, TYP12: no BOOLEAN and no
 * enumeration; a pointer and a BYTE are taken by ++ and --). */
static void check_unary(parser *p, const fe_node *un, const planc_token *op)
{
    ty_class c;
    if (!un->nkids || !un->kids[0] || p->failed)
        return;
    c = class_of(un->kids[0]->type);
    if (c == C_BOOL || c == C_ENUM)
        error_named(p, op, PLANC_D_ILLEGAL_DATA_TYPE, "ILLEGAL DATA TYPE");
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
 *   SUCC PRED    an enumeration: no integer and no BOOLEAN (measured for SUCC)
 *   IN           with a set on the right, the left side must be of the kind the set's
 *                members are; a list of values on the right is not checked ("c IN (red,
 *                apple)" and "i IN (1, red)" are taken) */
static void check_std(parser *p, fe_node *call, const planc_token *op)
{
    const char *k = call->sym->key;
    const fe_node *a = call->nkids > 0 ? call->kids[0] : NULL;
    const fe_node *b = call->nkids > 1 ? call->kids[1] : NULL;
    ty_class ac, bc;
    int bad = 0;

    if (!a || p->failed)
        return;
    ac = class_of(a->type);
    bc = b ? class_of(b->type) : C_UNKNOWN;
    if (strcmp(k, "AND") == 0 || strcmp(k, "OR") == 0 || strcmp(k, "XOR") == 0) {
        if (!b || ac == C_UNKNOWN || bc == C_UNKNOWN)
            return;
        bad = ac != bc;
        call->type = ac == C_SET ? b->type : ac == C_ENUM ? &p->ty_int : a->type;
    } else if (strcmp(k, "NOT") == 0) {
        bad = ac == C_ENUM || ac == C_PTR;
        if (ac != C_UNKNOWN)
            call->type = a->type;
    } else if (strcmp(k, "ABS") == 0) {
        bad = ac == C_BOOL || ac == C_ENUM;
        if (ac == C_SET)
            call->type = &p->ty_int;
        else if (ac == C_INT || ac == C_REAL)
            call->type = a->type;
    } else if (strcmp(k, "MOD") == 0 || strcmp(k, "SHIFT") == 0) {
        bad = (ac != C_UNKNOWN && ac != C_INT) || (bc != C_UNKNOWN && bc != C_INT);
        if (ac == C_INT)
            call->type = a->type;
    } else if (strcmp(k, "SUCC") == 0 || strcmp(k, "PRED") == 0) {
        bad = ac == C_INT || ac == C_BOOL;
        if (ac == C_ENUM)
            call->type = a->type;
    } else if (strcmp(k, "IN") == 0) {
        if (b && bc == C_SET && ac != C_UNKNOWN && b->type->base &&
            class_of(b->type->base) != C_UNKNOWN)
            bad = ac != class_of(b->type->base);
    } else
        return;
    if (bad)
        error_named(p, op, PLANC_D_ILLEGAL_DATA_TYPE, "ILLEGAL DATA TYPE");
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
 * of them a call means is not worked out here. */
static void check_user_call(parser *p, const fe_node *call, const planc_token *name,
                            uint32_t first)
{
    const fe_type *rt = call->sym ? call->sym->type : NULL;
    uint32_t i, nargs;

    if (!rt || rt->kind != TY_ROUTINE || call->sym->std || call->sym->family || p->failed)
        return;
    if (first == 1 && call->nkids && value_fits(call->kids[0], rt->in, 0)) {
        error_named(p, name, PLANC_D_ILLEGAL_DATA_TYPE, "ILLEGAL DATA TYPE");
        return;
    }
    nargs = call->nkids - first;
    if (rt->nparams >= 2 && nargs != (uint32_t)rt->nparams) {
        error_named(p, name, PLANC_D_INVALID_PARAMETER_LIST, "INVALID PARAMETER LIST");
        return;
    }
    for (i = 0; i < nargs && (int)i < rt->nparams; i++) {
        const fe_node *a = call->kids[first + i];
        const fe_type *ft = rt->params[i];
        if (!a || !ft)
            continue;
        if (value_fits(a, ft, 1)) {
            error_named(p, name, PLANC_D_ILLEGAL_DATA_TYPE, "ILLEGAL DATA TYPE");
            return;
        }
        if ((ft->access & ACC_WRITE) && (a->kind == N_INT || a->kind == N_BINARY)) {
            error_text(p, &p->t[a->tok], PLANC_D_TYPE_CHECK,
                       "INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE");
            return;
        }
    }
}

/* Does a statement end the routine on every way through it? Only the shapes that were
 * measured are judged (probe TYP09): RETURN and ERRETURN do; an IF does when it has an
 * ELSE and every group ends so; a store, a call and an IF without ELSE do not. Returns 1
 * (it does), 0 (it does not), -1 (another kind of statement: not measured). */
static int ends_routine(const fe_node *st)
{
    uint32_t i;
    if (!st)
        return -1;
    switch (st->kind) {
    case N_RETURN: case N_ERRETURN:
        return 1;
    case N_EXPR:
        return 0;
    case N_IF:
        if (st->nkids % 2 == 0)
            return 0;                                /* no ELSE */
        for (i = 1; i < st->nkids; i += (i + 2 < st->nkids) ? 2 : 1) {
            const fe_node *b = st->kids[i];
            int r;
            if (!b || b->kind != N_BLOCK || !b->nkids)
                return -1;
            r = ends_routine(b->kids[b->nkids - 1]);
            if (r != 1)
                return r;
        }
        return 1;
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
 * A set or an array in the list is not looked at: FOR over a set is not measured. */
static int check_for(parser *p, const fe_node *n, const planc_token *in)
{
    ty_class vc;
    uint32_t i;

    if (n->nkids < 2 || !n->kids[0])
        return 0;
    vc = class_of(n->kids[0]->type);
    for (i = 1; i < n->nkids; i++) {
        const fe_node *it = n->kids[i], *first = it;
        ty_class ic;
        if (!it)
            continue;
        if (it->kind == N_RANGE && it->nkids == 2 && it->kids[0] && it->kids[1]) {
            ty_class ec = class_of(it->kids[1]->type);
            first = it->kids[0];
            if (class_of(first->type) == C_BOOL && ec != C_UNKNOWN && ec != C_BOOL) {
                type_named_message(p, &p->t[first->tok], PLANC_SEV_ERROR, first, first->type);
                return 1;
            }
        }
        ic = class_of(first->type);
        if (vc == C_UNKNOWN || ic == C_SET || ic == C_ARR)
            continue;
        if (vc == C_BOOL || (ic != C_UNKNOWN && ic != vc)) {
            error_named(p, in, PLANC_D_ILLEGAL_DATA_TYPE, "ILLEGAL DATA TYPE");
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
static void check_incase(parser *p, const fe_node *arm, ty_class sc, const planc_token *in)
{
    uint32_t i, k;
    for (i = 0; i < arm->nkids; i++) {
        const fe_node *item = arm->kids[i];
        for (k = 0; item && k < (item->kind == N_RANGE ? item->nkids : 1u); k++) {
            fe_node *v = item->kind == N_RANGE ? item->kids[k] : arm->kids[i];
            ty_class vc;
            int32_t dummy;
            if (!v || v->kind == N_ERROR)
                continue;
            vc = class_of(v->type);
            if (((sc == C_BOOL || sc == C_PTR || sc == C_ENUM) && vc == C_INT) ||
                (sc == C_INT && (vc == C_ENUM || vc == C_BOOL))) {
                type_named_message(p, in, PLANC_SEV_ERROR, v, v->type);
                return;
            }
            if (v->kind == N_NAME && !member_value(v, &dummy)) {
                error_named(p, &p->t[v->tok], PLANC_D_ILLEGAL_SYNTAX, "ILLEGAL SYNTAX");
                return;
            }
        }
    }
}

/* Has every literal of the enumeration `t` its bit in `all`? */
static int covers(const fe_type *t, const unsigned char *all)
{
    const fe_sym *f;
    int at = 0;
    if (!t || t->kind != TY_ENUM)
        return 1;
    for (f = t->fields; f; f = f->next, at++)
        if (at > 255 || !(all[at >> 3] & (1u << (at & 7))))
            return 0;
    return 1;
}
