/* MAC-C - statement dispatch, library marks, line processing
 * Split out of the former single mac.c; see mac_internal.h.
 */
#include "mac_internal.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* statement assembly                                                      */
/* ---------------------------------------------------------------------- */

/* Look up the class of the leading token (permanent instructions carry a
 * class; locals default to PLAIN data).                                   */
mac_sym_class leading_class(mac_state *st, const char *tok)
{
    mac_sym *s = sym_find(st, tok);
    if (s != NULL)
    {
        return s->cls;
    }
    return MAC_CLS_PLAIN;
}

/* Assemble one already-trimmed statement (no ';', no comment).            */
void assemble_stmt(mac_state *st, char *stmt);

/* Split leading opcode token off the statement; the rest is the operand. */
void first_token(const char *stmt, char *op, const char **rest)
{
    int i = 0;
    while (stmt[i] != '\0' && !isspace((unsigned char)stmt[i]))
    {
        op[i] = stmt[i];
        i++;
    }
    op[i] = '\0';
    while (isspace((unsigned char)stmt[i]))
    {
        i++;
    }
    *rest = stmt + i;
}

/* ---------------------------------------------------------------------- */
void cmd_interval(mac_state *st, char *stmt, char *lt)
{
    *lt = '\0';
    mac_sym *u1 = NULL, *u2 = NULL;
    bool a1 = false, a2 = false;
    uint16_t lo = eval_expr(st, stmt, &u1, &a1);
    uint16_t hi = eval_expr(st, lt + 1, &u2, &a2);
    if (u1 != NULL || u2 != NULL)
    {
        /* "If there is an undefined expression ... the command is ignored" */
        return;
    }
    st->ilow = lo;
    st->ihigh = hi;
}

/* True when the expression 'expr' has a '-' right in front of the symbol
 * whose (five-character) table name is 'name': "-X", "2-X", "2 - X". */
static bool arg8_subtracts(const char *expr, const char *name)
{
    size_t nl = strlen(name);
    for (const char *p = expr; *p != '\0'; p++)
    {
        if (*p != '-')
        {
            continue;
        }
        const char *q = p + 1;
        while (*q != '\0' && isspace((unsigned char)*q))
        {
            q++;
        }
        if (nl > 0 && strncmp(q, name, nl) == 0)
        {
            return true;
        }
    }
    return false;
}

/* The statement after a label's ','. A statement that holds only labels ("NAME," alone, or with blanks after it; the
 * comment is already taken off) puts one word 000000 at the location counter, so the labels name that word. Measured
 * on the real MAC (FMAC-1408D), ND-100 oracle 2026-12-27, tests/mac/label: XL01-XL04 alone on the line, with a comment
 * or blanks; XL06/XL07 before a mark and before )FILL; XL09 three in a row; XL10 after EXIT; XL11 before a ';'; XL12
 * a label that is already defined; XL13 after a ';'. A label line in a false region puts nothing (XL08: such a
 * statement never reaches here). */
/* The ',' that ends a label at the start of 'stmt' ("NAME," with no blank inside NAME), or NULL when 'stmt' does not
 * start with a label. The scan skips '##c' so that "SAA ##," is not taken for a label. Blanks before NAME are the
 * caller's to skip. Used for the label of a statement (assemble_stmt) and for a second label after it
 * (assemble_after_label). */
static char *label_comma(char *stmt)
{
    char *comma = NULL;
    for (char *p = stmt; *p != '\0';)
    {
        const char *nx = skip_char_const(p);
        if (nx != NULL)
        {
            p = (char *)nx;
            continue;
        }
        if (*p == ',')
        {
            comma = p;
            break;
        }
        p++;
    }
    if (comma == NULL)
    {
        return NULL;
    }
    size_t n = (size_t)(comma - stmt);
    if (n == 0 || n >= 63)
    {
        return NULL;
    }
    for (size_t i = 0; i < n; i++)
    {
        if (isspace((unsigned char)stmt[i]))
        {
            return NULL;
        }
    }
    return comma;
}

static void assemble_after_label(mac_state *st, char *rest)
{
    char *p = rest;
    while (*p != '\0' && isspace((unsigned char)*p))
    {
        p++;
    }
    if (*p == '\0')
    {
        emit(st, 0);
        return;
    }
    if (label_comma(p) != NULL)
    {
        /* A second label after the first on one line. Measured on the real MAC (FMAC-1408D), ND-100 oracle
         * 2026-12-28, tests/mac/label XL05, XL14-XL18: ILL. EXPRESSION, one diagnostic for the line, also with three
         * labels; the first label is defined (a later "A5," is ALREADY DEFINED), the second and later ones are not
         * (a later "B5," is no error); "A7,B7," with no blank is the same. The line's word is INHB and the real MAC
         * writes nothing after it (brf_write), so what the rest of the line ("C6, D6, SAA 3") assembles to, and
         * where the location counter stands after the line, cannot be seen in the object (not measured): the rest
         * is not assembled here and one word is put. */
        mac_err(st, "ILL. EXPRESSION", NULL);
        st->next_rel = MAC_REL_BAD;
        emit(st, 0);
        return;
    }
    assemble_stmt(st, rest);
}

/* ---------------------------------------------------------------------- */

void assemble_stmt(mac_state *st, char *stmt)
{
    /* trim leading/trailing whitespace */
    while (*stmt != '\0' && isspace((unsigned char)*stmt))
    {
        stmt++;
    }
    size_t len = strlen(stmt);
    while (len > 0 && isspace((unsigned char)stmt[len - 1]))
    {
        stmt[--len] = '\0';
    }
    if (len == 0)
    {
        return;
    }
    /* A '#ab' constant may legitimately END in a blank, e.g. TSS2:2507
     * "... SAT ## " where the constant is ('#',' '). The trim above would
     * eat that blank and leave a meaningless bare "##", so put it back.
     * (The original 8-bit source was checked: the trailing space is real.) */
    if (len >= 2 && stmt[len - 2] == '#')
    {
        stmt[len] = ' ';
        stmt[len + 1] = '\0';
    }

    /* ---- interval command:  LOW < HIGH  ----------------------------- */
    /* Sets the interval used by )ZERO, )PRINT, )PUNCH, )9ASCI, )BPUN and
     * )CHANGE (ND-60.096.01 sec 3.2.3.6).                                */
    {
        /* the scan skips '#ab' constants so that "SAA ##<" (TSS3:1247) is
         * not mistaken for an interval command                            */
        char *lt = NULL;
        for (char *p = stmt; *p != '\0'; )
        {
            const char *nx = skip_char_const(p);
            if (nx != NULL)
            {
                p = (char *)nx;
                continue;
            }
            if (*p == '<')
            {
                lt = p;
                break;
            }
            p++;
        }
        if (lt != NULL && stmt[0] != '\'')
        {
            cmd_interval(st, stmt, lt);
            return;
        }
    }

    /* ---- ASCII text string:  'TEXT'  ------------------------------- */
    /* Per ND-60.096.01 sec 3.2.3.7: characters between the quotes PLUS the
     * terminating quote are packed two per word, the first character in the
     * high byte (even byte = left half, sec 2.2). An odd final character
     * zero-pads the low byte. Checked before comma/label parsing so that a
     * ',' or '=' inside the string is not mistaken for a label or an        *
     * assignment.                                                          */
    if (stmt[0] == '\'')
    {
        const char *q = stmt + 1;
        char packed[2];
        int half = 0;
        while (*q != '\0' && *q != '\'')
        {
            packed[half++] = *q++;
            if (half == 2)
            {
                emit(st, (uint16_t)(((unsigned char)packed[0] << 8) |
                                    (unsigned char)packed[1]));
                half = 0;
            }
        }
        /* the terminating quote is part of the string */
        packed[half++] = '\'';
        if (half == 2)
        {
            emit(st, (uint16_t)(((unsigned char)packed[0] << 8) |
                                (unsigned char)packed[1]));
        }
        else
        {
            emit(st, (uint16_t)((unsigned char)packed[0] << 8));
        }
        return;
    }

    /* ---- location set:  EXPR/  ...rest of statement ------------------ */
    /* This MUST be tested before the label rule: TSS writes lines such as
     *     DEVTB+NTTY+1/OEV,TTY1O;TTY2O;...
     * where an expression sets the location counter and the REST of the
     * statement continues after the '/'. Checking the label (comma) rule
     * first would swallow "DEVTB+NTTY+1/OEV" as a label name and, after the
     * 5-character truncation, silently redefine DEVTB.                    */
    {
        /* Scan for the '/' that sets the location counter, skipping '##c'
         * character constants (e.g. "SAT ##/" must NOT be read as a
         * location set) and stopping at a ',' which means this is the
         * label form instead.                                             */
        char *sl = NULL;
        for (char *p = stmt; *p != '\0'; )
        {
            const char *nx = skip_char_const(p);
            if (nx != NULL)
            {
                p = (char *)nx;
                continue;
            }
            if (*p == '/')
            {
                sl = p;
                break;
            }
            if (*p == ',')
            {
                break;
            }
            p++;
        }
        if (sl != NULL)
        {
            char addr[128];
            size_t n = (size_t)(sl - stmt);
            if (n >= sizeof(addr))
            {
                n = sizeof(addr) - 1;
            }
            memcpy(addr, stmt, n);
            addr[n] = '\0';
            mac_sym *u = NULL;
            bool a = false;
            uint16_t v = eval_expr(st, addr, &u, &a);
            if (u != NULL)
            {
                mac_err(st, "undefined symbol in location set:", u->name);
            }
            st->loc = v;
            brf_origin(st, v, brf_rel_class(st, u != NULL), st->ev_off);
            assemble_stmt(st, sl + 1); /* continue with whatever follows */
            return;
        }
    }

    /* ---- label definition:  NAME,  (possibly followed by more stmt) --- */
    char *comma = label_comma(stmt);
    if (comma != NULL)
    {
        char label[64];
        size_t n = (size_t)(comma - stmt);
        memcpy(label, stmt, n);
        label[n] = '\0';
        mac_sym *s = sym_intern(st, label);
        if (s->defined)
        {
            /* A label defined a second time with no ")KILL name" between (ND-60.096.01, )KILL). Measured on the real
             * MAC (FMAC-1408D), ND-100 oracle 2026-12-28, tests/mac/label: ALREADY DEFINED NAME, one diagnostic each
             * time (XL12; XL20: three definitions give 2), and the label takes the NEW location (XL19: "JMP L19"
             * after the second L19 is 124377, a jump back to the second), as a second "NAME=" does (below). */
            mac_err(st, "ALREADY DEFINED", s->name);
        }
        if (!sym_take_local(st, s))
        {
            return;
        }
        s->value = st->loc;
        s->defined = true;
        s->address = true;
        s->brf_off = st->brf_off; /* BRF: the offset of the area the label is in */
        srcmap_label(st, s->name, s->value);
        s->def_seq = ++st->def_seq;
        mac_fixup **head = pending_chain_for(s);
        sym_resolve_fixups(st, s, head);
        /* continue with the remainder after the comma */
        assemble_after_label(st, comma + 1);
        return;
    }

    /* ---- assignment:  NAME=EXPR  ------------------------------------ */
    char *eq = strchr(stmt, '=');
    if (eq != NULL)
    {
        char name[64];
        size_t n = (size_t)(eq - stmt);
        while (n > 0 && isspace((unsigned char)stmt[n - 1]))
        {
            n--;
        }
        memcpy(name, stmt, n);
        name[n] = '\0';
        mac_sym *u = NULL;
        bool a = false;
        uint16_t v = eval_expr(st, eq + 1, &u, &a);
        if (u != NULL)
        {
            mac_err(st, "forward reference in '=' to", u->name);
        }
        mac_sym *s = sym_intern(st, name);
        if (s->permanent)
        {
            /* A permanent symbol keeps its value. Measured on the real MAC
             * (ND-100 oracle, 2026-12-20): "PON=*;0" and "PON=5" report
             * "ILL. MNEMONIC   PON" once, at this line, and a later "PON"
             * is still the instruction 150410 (IOF=*;0 the same, 150401);
             * "QQQ=*;0" is no error. Our NPL writes such a line for a
             * declared name the real NPL-1896D does not prefix with ','. */
            mac_err(st, "ILL. MNEMONIC", s->name);
            return;
        }
        if (s->defined)
        {
            /* A second "NAME=" with no ")KILL NAME" between. Measured on the
             * real MAC (ND-100 oracle, 2026-12-20): "X=*;0 ... X=*" prints
             * ALREADY DEFINED X and counts one diagnostic, and the object
             * uses the NEW value (a later "X/" goes there; BRF byte-equal).
             * ND-60.096.01: "The value of the symbol's latest definition is
             * used." A label (NAME,) is the same (above). */
            mac_err(st, "ALREADY DEFINED", s->name);
        }
        if (!sym_take_local(st, s))
        {
            return;
        }
        s->value = v;
        s->defined = true;
        s->address = a;
        s->brf_off = st->ev_off; /* BRF: NAME=* or NAME=V+2 keeps the area of its address term */
        if (a)
        {
            srcmap_label(st, s->name, v);
        }
        s->def_seq = ++st->def_seq;
        mac_fixup **head = pending_chain_for(s);
        sym_resolve_fixups(st, s, head);
        return;
    }

    /* NOTE: there is deliberately no built-in BSS here. BSS is NOT a MAC
     * permanent symbol (it is absent from the table in MAC.BPUN); TSS
     * defines it itself in TSS1 as ")MCDEF BSS $A1" with the body
     * "*+$A1 /", i.e. it only advances the location counter and emits no
     * words. Hard-coding a zero-filling BSS here would diverge from the
     * corpus, so the source's own macro governs.                          */

    /* ---- data word / instruction ------------------------------------ */
    char op[64];
    const char *rest;
    first_token(stmt, op, &rest);

    /* ---- macro call: leading token names a defined macro ------------- */
    /* The token must consist only of symbol characters. TSS2 writes
     * "PROGM&M": because '&' cannot appear in a symbol, MAC reads the
     * symbol PROGM and then '&M' as further terms, i.e. the line is an
     * EXPRESSION that emits one word, not a macro call. Without this check
     * the 5-character truncation would match the PROGM macro and swallow
     * the word (golden BCOPY=027051 proves the word is emitted).          */
    {
        bool plain_token = (op[0] != '\0');
        for (int i = 0; op[i] != '\0'; i++)
        {
            if (!isalnum((unsigned char)op[i]))
            {
                plain_token = false;
                break;
            }
        }
        if (plain_token)
        {
            int mi = macro_find(st, op);
            if (mi >= 0)
            {
                macro_expand(st, mi, rest);
                return;
            }
        }
    }

    mac_sym_class cls = leading_class(st, op);

    /* ---- undefined-instruction guard -------------------------------- */
    /* An undefined symbol in the OPCODE position of a statement that also
     * carries an operand term is almost certainly a missing/mistyped
     * instruction, not data. The motivating case is TSS1's "N10 CDC" DKADR
     * routine (src/TSS1.SYMB:3588): "SAT 14; RGDIV ST; COPY DT SA", where
     * RGDIV is the NORD-10 register-divide (= RDIV = 0141600) the source
     * spells RGDIV. RGDIV is DEFINED only as a "NN10 software-emulation
     * routine (src/TSS1.SYMB:4184, inside the "NN10 block at 4092), so in the
     * N10/drum build it is undefined. MAC's PLAIN fallback (see the sum block
     * near the end of this function) would then evaluate "RGDIV ST" as
     * (RGDIV=undefined->0) + (ST=060) = 000060 and silently emit that garbage
     * data word (a STZ 60) with a fixup that never fires - corrupting DKADR
     * and hanging the TSS boot. See the project notes and docs.
     *
     * Because this is a ONE-PASS assembler the leading symbol may be a
     * legitimate FORWARD REFERENCE (defined later in the stream), so we must
     * NOT error here. Instead we FLAG the symbol (used_as_opcode) and let the
     * end-of-assembly sweep mac_check_undefined_opcodes() promote it to a hard
     * error only if it is STILL undefined when the whole build finishes.
     *
     * Guard conditions (ALL must hold), chosen so this never fires on the
     * corpus's legitimate undefined symbols:
     *   - cls == PLAIN: real instructions (MRI/JUMP8/ARG8) were dispatched
     *     above and are by definition defined permsyms.
     *   - op is a CLEAN symbol token (all alphanumeric): excludes "&L" and
     *     "PROGM&M" (expressions by design, the project notes corpus notes) as well as
     *     "[..." floats and "(..." literals whose first token is not a symbol.
     *   - op is not a defined symbol, permsym or macro: a defined leading
     *     token is a data label legitimately summed with the rest.
     *   - there IS a further whitespace-separated operand term (rest != "")
     *     AND at least one such term is a REAL OPERAND - a number, a '#ab'
     *     character constant, or a DEFINED symbol/permsym/register. This is
     *     the key discriminator between an instruction and a MARK-DECLARATION
     *     line: the ASSYSA/ASSYSB command streams open with a bare list of
     *     library marks, e.g. "CDC MACF DIAB K14 TEL4" (src/ASSYSA.SYMB:4),
     *     which is a sum of ALL-UNDEFINED symbols (that is exactly how the
     *     marks are made). "RGDIV ST" differs because ST=060 is defined, so
     *     it looks like an instruction; the all-undefined mark list does not.
     *     A bare single token is likewise a lone mark / data word / forward
     *     label, and "SYM+5" is one token with operators (no further term).
     * The known-undefined casualties STR/STR0..2/STR1X/STR2X and REA/RKE
     * appear only as OPERANDS (e.g. "SAT STR0", "IOX REA RDR"), never as a
     * leading token, so they are unaffected (verified against the sources).  */
    if (cls == MAC_CLS_PLAIN && op[0] != '\0' && rest[0] != '\0')
    {
        /* a number in front ("5 * 10", real FMAC-1408D 2026-12-27) is a value,
         * not an instruction name */
        bool clean_sym = !mac_is_number(op);
        for (int i = 0; clean_sym && op[i] != '\0'; i++)
        {
            if (!isalnum((unsigned char)op[i]))
            {
                clean_sym = false;
                break;
            }
        }
        /* Does any further term resolve to a value (i.e. is a real operand)?
         * Walk the whitespace/sign-separated terms of 'rest'; a term counts
         * as a real operand if it starts with a digit (a number), is a '#ab'
         * character constant, or names a DEFINED symbol (permsym/register/
         * label). If every further term is itself an undefined symbol the
         * statement is a mark-declaration list, not an instruction.          */
        bool has_defined_operand = false;
        if (clean_sym && macro_find(st, op) < 0)
        {
            const char *p = rest;
            while (*p != '\0')
            {
                /* skip separators: whitespace and the sign operators +/-     */
                while (*p != '\0' &&
                       (isspace((unsigned char)*p) || *p == '+' || *p == '-'))
                {
                    p++;
                }
                if (*p == '\0')
                {
                    break;
                }
                if (isdigit((unsigned char)*p) || *p == '#')
                {
                    has_defined_operand = true; /* number or char constant    */
                    break;
                }
                /* collect one symbol term (symbol characters only)           */
                char term[64];
                int ti = 0;
                while (*p != '\0' && !isspace((unsigned char)*p) &&
                       *p != '+' && *p != '-' && ti < 63)
                {
                    term[ti++] = *p++;
                }
                term[ti] = '\0';
                if (ti > 0)
                {
                    mac_sym *ts = sym_find(st, term);
                    if (ts != NULL && ts->defined)
                    {
                        has_defined_operand = true; /* defined operand symbol */
                        break;
                    }
                }
            }
        }
        if (clean_sym && has_defined_operand && macro_find(st, op) < 0)
        {
            mac_sym *ls = sym_find(st, op);
            if (ls == NULL || !ls->defined)
            {
                /* get-or-create; a real forward ref will clear the flag by
                 * being defined before mac_check_undefined_opcodes runs.     */
                ls = sym_intern(st, op);
                ls->used_as_opcode = true;
                sym_note_use(st, ls);
            }
        }
    }

    if (cls == MAC_CLS_MRI)
    {
        /* word = opcode + mode_bits + (displacement & 0377). Mode bits and
         * displacement are evaluated separately (see eval_operand).        */
        mac_sym *ub = NULL;
        bool baseaddr = false;
        uint16_t opc = eval_term(st, op, &ub, &baseaddr);
        (void)baseaddr;

        mac_operand oper;
        eval_operand(st, rest, &oper);
        uint16_t here = st->loc;

        if (oper.literal >= 0)
        {
            /* address a literal cell P-relative; patched at )FILL time.     */
            /* emit() so the -L listing records this word too; identical
             * semantics to the former inline store (here == st->loc). */
            emit(st, (uint16_t)(opc + oper.mode));
            brf_placeholder(st, here, here);
            litref *r = (litref *)calloc(1, sizeof(litref));
            r->addr = here;
            r->pc = here;
            r->lit_index = oper.literal;
            r->next = g_litrefs;
            g_litrefs = r;
            return;
        }

        if (oper.undef != NULL)
        {
            /* forward ref: emit opcode + any mode bits now; the displacement
             * is patched P-relative (address operand) when the label is
             * defined. TSS forward references are P-relative labels.
             * oper.disp carries the expression's constant part (undefined
             * symbols evaluate as 0), e.g. the +1 of "LDA FWD+1" - it rides
             * in the fixup so the patch targets FWD+1, not FWD.             */
            /* emit() so the -L listing records this word too; identical
             * semantics to the former inline store (here == st->loc). */
            emit(st, (uint16_t)(opc + oper.mode));
            brf_placeholder(st, here, here);
            pending_add(oper.undef, here, here, MAC_FIX_PREL8, oper.disp, 1);
            /* Flag: undefined VALUE OPERAND of a defined MRI (e.g. "STT STRX,B").
             * A real forward ref clears this by being defined; if still
             * undefined at end, mac_check_undefined_opcodes() hard-errors.   */
            oper.undef->used_as_operand = true;
            sym_note_use(st, oper.undef);
            return;
        }

        uint16_t disp;
        /* An ADDRESS operand is made relative to the matching location
         * counter (ND-60.096.01 sec 2.6 and )9SET):
         *   no ,B/,X  -> P-relative, base = this instruction's address
         *   ,B        -> base = the B location counter
         *   ,X        -> base = the X location counter
         * A non-address operand is already a displacement and is used as is,
         * which is why plain "LDA 5,B" still works (both counters are 0
         * unless )9SET changed them).                                      */
        if (oper.is_addr)
        {
            if (oper.mode & 00400)
            {
                disp = (uint16_t)((int)oper.disp - (int)st->bcounter);
            }
            else if ((oper.mode & 02000) && !(oper.mode & 01000))
            {
                /* mode 4 only: "(X) + D" is the sole X-relative form. Mode 6
                 * ",I ,X" is "((P) + D) + (X)" - the manual names it INDIRECT
                 * P-RELATIVE indexed (ND-60.096.01, addressing-mode table:
                 * ((P)+D)+(X), bits X I B = 1 1 0). D locates the indirect
                 * pointer word relative to P; X is added after the fetch, so
                 * D must be P-relative. Testing the X bit alone caught mode 6
                 * too and, with xcounter 0, left the symbol's absolute low
                 * byte in the displacement field. Forward references hid it:
                 * they emit a bare opcode and are patched by MAC_FIX_PREL8,
                 * which is P-relative and correct - only backward references
                 * reached this code. That miscompiled seven sites in TSS1's
                 * swapper, where the locals block sits between SW4 (forward,
                 * fine) and SW5 (backward, broken): "LDA I J2,X" at 006732
                 * read a fixed word of code instead of PDTBL[J], so the page
                 * scan never saw a free frame, IDXA/IDXB stayed -1 and SW6
                 * fell into FTLER. Pinned by test [17].                     */
                disp = (uint16_t)((int)oper.disp - (int)st->xcounter);
            }
            else
            {
                disp = (uint16_t)((int)oper.disp - (int)here);
            }
        }
        else if (st->brf != NULL && (oper.mode & 00400) == 0 &&
                 ((oper.mode & 02000) == 0 || (oper.mode & 01000) != 0))
        {
            /* BRF output: a number after a memory reference instruction is an address, P-relative from the instruction counted from 1
             * (measured: LDA 5 at 0 is displacement 4, STA 5; LDA 6 are both 4); after an absolute location line places are the
             * addresses themselves (brf_off 0: LDA I 26200 at 026001 is displacement 177, tests/mac/range RB07). This holds for
             * every mode without ,B where D is P-relative: none, I, and I ,X ("((P)+D)+(X)"): LDX I 30,X at 026001 is RANGE
             * EXCEEDED on the real MAC (RA01..RA03, RA13..RA15, RB21, RB22). ,X alone and ,B take the number as D. */
            disp = (uint16_t)((int)oper.disp - (int)here - (int)st->brf_off);
        }
        else
        {
            disp = oper.disp;
        }
        emit(st, mac_rel8_word(st, (uint16_t)(opc + oper.mode), disp));
        return;
    }

    if (cls == MAC_CLS_JUMP8)
    {
        /* conditional jumps: always P-relative, 8-bit displacement, no modes */
        mac_sym *ub = NULL;
        bool a = false;
        uint16_t opc = eval_term(st, op, &ub, &a);
        mac_operand oper;
        eval_operand(st, rest, &oper);
        uint16_t here = st->loc;
        if (oper.undef != NULL)
        {
            /* emit() so the -L listing records this word too; identical
             * semantics to the former inline store (here == st->loc). */
            emit(st, opc);
            brf_placeholder(st, here, here);
            /* oper.disp = constant part of "JMP RFN+2" (2); without it all
             * three ROBJ error exits landed on RFN itself - see mac.h note */
            pending_add(oper.undef, here, here, MAC_FIX_PREL8, oper.disp, 1);
            oper.undef->used_as_operand = true; /* undefined JUMP8 target */
            sym_note_use(st, oper.undef);
            return;
        }
        emit(st, mac_rel8_word(st, opc, (uint16_t)((int)oper.disp - (int)here)));
        return;
    }

    if (cls == MAC_CLS_ARG8)
    {
        /* argument instructions SAA/AAA/...: operand is a literal, & 0377   */
        mac_sym *ub = NULL;
        bool a = false;
        uint16_t opc = eval_term(st, op, &ub, &a);
        mac_sym *uo = NULL;
        bool oa = false;
        uint16_t arg = eval_expr(st, rest, &uo, &oa);
        uint16_t here = st->loc;
        if (uo != NULL && arg8_subtracts(rest, uo->name))
        {
            /* An argument operand that subtracts a symbol not yet defined
             * ("SAA -X", "SAA 2-X") is ILL. EXPRESSION at this line on the
             * real MAC, also when X is defined later (ND-100 oracle lane,
             * 2026-12-21, 006-S3FS round 24 MK01 MK04 MK05; a plain forward
             * "SAA X" is no error, MK02 MK03). The second FLEAV after a
             * )KILL A is this case (MH05). The word kept after the error was
             * not measured; the constant part is written. In the BRF the
             * word is INHB, and the real MAC writes nothing after it (MK01,
             * MK04, MK05: BEG INHB only; brf_write). */
            mac_err(st, "ILL. EXPRESSION", uo->name);
            st->next_rel = MAC_REL_BAD;
            emit(st, (uint16_t)(opc + (arg & 0x00FF)));
            return;
        }
        if (uo != NULL)
        {
            /* emit() so the -L listing records this word too; identical
             * semantics to the former inline store (here == st->loc). */
            /* In the BRF the word is LR with the constant part, and the
             * definition of the name writes an AFR that adds its value, as
             * for a data word naming a later name (real MAC, MK02: "SAA X"
             * before X=3 is LR 170400, then AFR 000003 000001; MK03: a name
             * never defined leaves the LR alone). Measured with constant
             * part 0 and an absolute name only. */
            st->next_rel = MAC_REL_UNDEF;
            emit(st, opc);
            brf_fix_word(st, here, (uint16_t)(opc + (arg & 0x00FF)));
            /* arg = constant part of the expression (undef sym counted 0)  */
            pending_add(uo, here, here, MAC_FIX_ARG8, arg, 1);
            /* Flag: undefined VALUE OPERAND of a defined ARG8 instr, e.g.
             * "SAT STR1" (the STR->XTR rename casualty) -> silently SAT 0.
             * Errors at end of assembly if still undefined.                  */
            uo->used_as_operand = true;
            sym_note_use(st, uo);
            return;
        }
        emit(st, (uint16_t)(opc + (arg & 0x00FF)));
        return;
    }

    /* ---- floating point constant:  [NUMBER  -------------------------- */
    /* MAC exists in two variants (ND-60.096.01 sec 2.1.4 and Appendix E):
     *   48-bit (standard): 3 words, 32-bit mantissa, exponent bias 040000
     *   32-bit (optional): 2 words, 22+1 bit mantissa, exponent bias 0400
     *
     * WHICH ONE APPLIES HERE IS DECIDED BY EVIDENCE, NOT PREFERENCE:
     *   - MAC.BPUN is the 48-bit variant: its permanent table
     *     carries 2OR3=3, LDR=034000 (=LDF) and STR=030000 (=STF), which
     *     Appendix E lists as the 48-bit values.
     *   - The archived ASYMB:SYMB golden dump, however, was produced by a
     *     32-bit-float MAC: TBANG..RDATE spans 55 words there, and the four
     *     "[" constants K1..K4 in that span account for the difference
     *     exactly (4x2=8 words, not 4x3=12).
     * They are therefore different MAC builds. The default reproduces the
     * TSS corpus (32-bit); set st->float48 for the 48-bit variant.        */
    if (stmt[0] == '[')
    {
        const char *np = stmt + 1;
        while (*np != '\0' && isspace((unsigned char)*np))
        {
            np++;
        }
        double v = strtod(np, NULL);
        int neg = 0;
        int expo = 0;
        if (v != 0.0)
        {
            neg = (v < 0.0);
            if (neg)
            {
                v = -v;
            }
            while (v >= 1.0) { v /= 2.0; expo++; }
            while (v < 0.5)  { v *= 2.0; expo--; }
        }

        if (st->float48)
        {
            uint16_t w0 = 0, w1 = 0, w2 = 0;
            if (v != 0.0)
            {
                unsigned long long mant =
                    (unsigned long long)(v * 4294967296.0 + 0.5);
                if (mant >= 0x100000000ULL)
                {
                    mant >>= 1;
                    expo++;
                }
                w0 = (uint16_t)(((unsigned)(expo + 040000) & 077777) |
                                (neg ? 0100000u : 0u));
                w1 = (uint16_t)((mant >> 16) & 0xFFFF);
                w2 = (uint16_t)(mant & 0xFFFF);
            }
            emit(st, w0);
            emit(st, w1);
            emit(st, w2);
        }
        else
        {
            /* 32-bit: word0 = sign(15) | exponent(14..6) | mantissa hi(5..0)
             * word1 = mantissa lo(15..0). The mantissa's most significant
             * bit is implicit (Appendix E: the extra top bit is one
             * unless the exponent is all zero, and it is not stored), so 22 explicit bits are stored.                */
            uint16_t w0 = 0, w1 = 0;
            if (v != 0.0)
            {
                unsigned long mant = (unsigned long)(v * 8388608.0 + 0.5);
                if (mant >= 0x800000UL)     /* rounding carry out of 23 bits */
                {
                    mant >>= 1;
                    expo++;
                }
                unsigned long m22 = mant & 0x3FFFFFUL; /* drop implicit MSB */
                w0 = (uint16_t)((neg ? 0100000u : 0u) |
                                (((unsigned)(expo + 0400) & 0777) << 6) |
                                (unsigned)((m22 >> 16) & 077));
                w1 = (uint16_t)(m22 & 0xFFFF);
            }
            emit(st, w0);
            emit(st, w1);
        }
        return;
    }

    /* ---- literal used as a DATA word:  (EXPR  ------------------------ */
    /* e.g. TSS1's "REGTB, (0; DRGR; RBLOK; BRGR" - the word holds the
     * ADDRESS of a literal cell that )FILL will place. Handled here
     * because the MRI path only covers literals used as operands.        */
    if (stmt[0] == '(')
    {
        int li = literal_intern(st, stmt + 1);
        uint16_t here = st->loc;
        /* emit() so the -L listing records this word too; identical
         * semantics to the former inline store (here == st->loc). */
        st->next_rel = MAC_REL_UNDEF;
        emit(st, 0);
        litref *r = (litref *)calloc(1, sizeof(litref));
        r->addr = here;
        r->pc = here;
        r->lit_index = li;
        r->absolute = true;
        r->next = g_litrefs;
        g_litrefs = r;
        return;
    }

    /* PLAIN: sum of all terms into one word (COPY/IOX/MON/register ops,
     * and bare data words / labels).                                      */
    {
        mac_sym *u = NULL;
        bool a = false;
        uint16_t v = eval_expr(st, stmt, &u, &a);
        uint16_t here = st->loc;
        st->next_rel = brf_rel_class(st, u != NULL);
        st->next_off = st->ev_off;
        /* emit() so the -L listing records this word too; the constant
         * part is pre-stored and every undefined USE gets its own SIGNED
         * FULL fixup - "HSIZ, 8TBE-TBOOT" with both forward is one +8TBE
         * and one -TBOOT patch on the same word (ND-60.096.01 line 1949).
         * Registering only the first, unsigned, assembled that cell as
         * 8TBE's value and broke the CDBIN tape's HLOAD word count.       */
        emit(st, v);
        for (int k = 0; k < st->neu; k++)
        {
            pending_add(st->eu[k].sym, here, here, MAC_FIX_FULL, 0,
                        st->eu[k].sign);
        }
    }
}

/* ---------------------------------------------------------------------- */
/* library-mark condition (ND-60.096.01 3.2.3.10): a symbol is TRUE when it
 * is in the undefined symbol table (referenced but not defined) - the
 * classic MAC library mark. Operators: space = AND, '+' = OR, '-' = NOT of
 * the next term; evaluated strictly left to right, no brackets. Measured on
 * the real MAC with P1, P2 referred: "P3+P1 P2 is true, "P1+P2 P3 false,
 * "P1 P3+P2 true (left to right, not AND before OR).                      */
/* ---------------------------------------------------------------------- */
bool eval_mark(mac_state *st, const char *expr)
{
    /* Space/AND separated tokens; each true if the symbol is a library
     * mark (present-but-undefined). '-' prefix negates.                   */
    /* Terms are separated by whitespace AND by '-', where '-' negates the
     * term that follows it. TSS writes both spaced and unspaced forms:
     *   "N10 -VERSA   -> N10 AND NOT VERSA
     *   "CDC-DRUM     -> CDC AND NOT DRUM   (this one has no space, and
     *                    treating it as a single token left TRSFR
     *                    undefined; golden ASYMB has TRSFR=007672)
     *   "-OLA NN10    -> NOT OLA AND NN10                                 */
    bool result = true;
    char tok[64];
    const char *p = expr;
    bool any = false;
    bool negate_next = false;
    bool or_next = false; /* '+' seen: the next term is ORed, else ANDed */

    while (*p != '\0')
    {
        while (isspace((unsigned char)*p))
        {
            p++;
        }
        if (*p == '+')
        {
            or_next = true;
            p++;
            continue;
        }
        if (*p == '-')
        {
            negate_next = true;
            p++;
            continue;
        }
        int i = 0;
        while (*p != '\0' && !isspace((unsigned char)*p) && *p != '-' &&
               *p != '+' && i < 63)
        {
            tok[i++] = *p++;
        }
        tok[i] = '\0';
        if (i == 0)
        {
            if (*p == '\0')
            {
                break;
            }
            continue;
        }
        mac_sym *s = sym_find(st, tok);
        bool is_mark = (s != NULL && !s->defined); /* present but undefined */
        bool tval = negate_next ? !is_mark : is_mark;
        negate_next = false;
        if (!any)
        {
            result = tval; /* first term */
        }
        else if (or_next)
        {
            result = result || tval;
        }
        else
        {
            result = result && tval;
        }
        or_next = false;
        any = true;
    }
    return any ? result : true;
}

/* ---------------------------------------------------------------------- */
/* line processing                                                         */
/* ---------------------------------------------------------------------- */

/* ---------------------------------------------------------------------
 * The ')' commands, as one table.
 *
 * The table is the only list of the commands mac acts on: mac_line_inner
 * dispatches through it, and mac --grammar prints it for the editor
 * colouring, so the two cannot drift apart. A line is matched by the first
 * entry whose name is a prefix of it (strncmp over the name's length), in
 * table order, exactly as the if-chain matched.
 *
 * Every handler gets the state, the text after the command name, and the
 * LIST stream (the listing file, or stdout when none is open).
 * --------------------------------------------------------------------- */
typedef void (*rcmd_fn)(mac_state *st, const char *arg, FILE *lst);

static void rcmd_fill(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    cmd_fill(st);
}

static void rcmd_kill(mac_state *st, const char *arg, FILE *lst)
{
    (void)lst;
    cmd_kill(st, arg);
}

static void rcmd_pcl(mac_state *st, const char *arg, FILE *lst)
{
    (void)lst;
    cmd_pcl(st, arg);
}

static void rcmd_list(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    /* )LIST goes to the OBJECT stream (ND-60.096.01 sec 4.2.3.3:
     * "outputs the symbols ... to the object stream device"), which
     * is why ASSYSA writes ASYMB:SYMB with ")9ASSM TSS5,LIST5,
     * ASYMB:SYMB" followed by ")LIST".                            */
    if (st->object != NULL)
    {
        mac_list_symbols(st, st->object);
    }
}

static void rcmd_bpun(mac_state *st, const char *arg, FILE *lst)
{
    (void)lst;
    /* )BPUN SYM [SYM2]: absolute binary dump of the '<' interval to
     * the object stream, with leader + bootstrap + checksum. The
     * first symbol is the start address.                          */
    char nm[64];
    const char *ap = arg;
    uint16_t entry = 0;
    if (next_word(&ap, nm, sizeof(nm)))
    {
        mac_sym *sy = sym_find(st, nm);
        if (sy != NULL && sy->defined)
        {
            entry = sy->value;
        }
        else
        {
            mac_err(st, ")BPUN symbol is not defined:", nm);
            return;
        }
    }
    mac_write_bpun_range(st, st->object, st->ilow, st->ihigh, entry);
}

static void rcmd_9read(mac_state *st, const char *arg, FILE *lst)
{
    (void)lst;
    char nm[256];
    const char *ap = arg;
    if (next_word(&ap, nm, sizeof(nm)) && !mac_read_bpun(st, nm))
    {
        mac_err(st, ")9READ failed for:", nm);
    }
}

/* write-mode switches and the )WRITE symbol dump */
static void rcmd_wrtm(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    st->write_mode = true;
}

static void rcmd_nwrt(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    st->write_mode = false;
}

static void rcmd_write(mac_state *st, const char *arg, FILE *lst)
{
    cmd_write(st, arg, lst);
}

static void rcmd_wrus(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    cmd_wrus(st, lst);
}

static void rcmd_wloc(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    cmd_wloc(st, lst);
}

static void rcmd_wmne(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    cmd_wmne(st, lst);
}

static void rcmd_9set(mac_state *st, const char *arg, FILE *lst)
{
    (void)lst;
    cmd_9set(st, arg);
}

static void rcmd_zero(mac_state *st, const char *arg, FILE *lst)
{
    (void)lst;
    cmd_zero(st, arg);
}

static void rcmd_change(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    cmd_change(st);
}

static void rcmd_9move(mac_state *st, const char *arg, FILE *lst)
{
    (void)lst;
    /* FMAC/MACF block-copy of assembled words - drives the "MACF
     * OVERX overlay staging (see cmd_9move + TSS-ARCHITECTURE.md (overlay chapter)). */
    cmd_9move(st, arg);
}

static void rcmd_core(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    cmd_core(st, lst);
}

static void rcmd_print(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    cmd_print(st, lst);
}

static void rcmd_punch(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    /* [VERIFIED manual line 2394] )PUNCH writes what )PRINT writes,
     * but to the OBJECT stream's file, as an octal dump the NORD-10
     * can load in its automatic read mode. So it is the same octal-text dump as )PRINT, only the
     * destination differs: object stream, not list stream. (The
     * MAC-C-STUB-INVENTORY note calling for a *binary* punch is
     * incorrect - the manual specifies an octal dump.) A dummy
     * object stream (NULL) discards the output.                     */
    if (st->object != NULL)
    {
        cmd_print(st, st->object);
    }
}

static void rcmd_9asci(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    /* [VERIFIED manual line 2554] )9ASCI dumps memory "on the file
     * connected to the LIST stream" as ASCII (two chars per word)
     * over the '<' interval. So the list stream is correct here; the
     * older mac.h stream-table comment that grouped )9ASCI with the
     * object stream was wrong and has been corrected.               */
    cmd_9asci(st, lst);
}

static void rcmd_9msg(mac_state *st, const char *arg, FILE *lst)
{
    (void)st;
    const char *m = arg;
    while (*m == ' ')
    {
        m++;
    }
    fprintf(lst, "%s\n", m);
}

static void rcmd_clear(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    /* )CLEAR also zeroes the B and X location counters */
    st->bcounter = 0;
    st->xcounter = 0;
}

static void rcmd_9pari(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    /* [VERIFIED manual line 2550] )9PARI toggles odd-parity checking
     * of ASCII characters in the SOURCE INPUT stream. This is an
     * explicit, JUSTIFIED no-op here: mac-c reads source from host
     * text files that carry no 8th parity bit, so there is no parity
     * to check and nothing to reject. We still model the switch state
     * in st->parity_check (initial ON, matching the manual) and echo
     * it via MACTRACE so the flag is observable rather than a silent
     * set-but-never-read - but no host input is ever rejected on
     * parity, because host text has none.                          */
    st->parity_check = !st->parity_check;
}

static void rcmd_9litr(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    st->dup_literals = !st->dup_literals;
}

static void rcmd_setsm(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    /* [VERIFIED manual sec at line 3334-3347] )SETSM/)RESSM select
     * SYMBOLIC vs octal printout for the disassembler option: they
     * only change how )PRINT / the ':' examine command FORMAT memory
     * words (as disassembled instructions vs raw octal). They have
     * NO effect on the assembled image or the symbol table. mac-c is
     * a batch assembler that does not implement the interactive
     * symbolic-disassembly printout, so this is a JUSTIFIED no-op; we
     * record the mode in st->symbolic_out so the state is observable
     * (and a future symbolic )PRINT could honour it) rather than
     * silently dropping the command.                               */
    st->symbolic_out = true;
}

static void rcmd_ressm(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    /* [VERIFIED manual line 3334] restore octal printout mode - the
     * counterpart of )SETSM; same JUSTIFIED no-op reasoning.        */
    st->symbolic_out = false;
}

static void rcmd_9exit(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    /* )9TSS is a TSS-restoration alias of )9EXIT: in the real
     * MAC.BPUN both dispatch to the same handler (MON 0 LEAVE).   */
    st->end_of_file_seen = true;
}

static void rcmd_9assm(mac_state *st, const char *arg, FILE *lst)
{
    (void)lst;
    /* ")9ASSM source,list,object" - up to three comma separated
     * stream arguments. An omitted argument keeps the current
     * stream, "0" selects the dummy device, and a name in double
     * quotes is created (ND-60.096.01 )9ASSM).                    */
    char a[3][256];
    a[0][0] = a[1][0] = a[2][0] = '\0';
    const char *p = arg;
    for (int k = 0; k < 3; k++)
    {
        while (*p == ' ' || *p == '\t')
        {
            p++;
        }
        size_t j = 0;
        while (*p != '\0' && *p != ',' && j + 1 < sizeof(a[0]))
        {
            if (*p != '"')
            {
                a[k][j++] = *p;
            }
            p++;
        }
        while (j > 0 && isspace((unsigned char)a[k][j - 1]))
        {
            j--;
        }
        a[k][j] = '\0';
        if (*p == ',')
        {
            p++;
        }
        else
        {
            break;
        }
    }

    /* list and object streams first, so they are in place while the
     * new source stream is assembled                              */
    if (a[1][0] != '\0')
    {
        bool owned;
        st->listing = open_stream_arg(st, a[1], &owned,
                                      st->listing, st->own_listing,
                                      "SYMB");
        st->own_listing = owned;
    }
    if (a[2][0] != '\0')
    {
        bool owned;
        st->object = open_stream_arg(st, a[2], &owned,
                                     st->object, st->own_object,
                                     "BRF");
        st->own_object = owned;
    }

    const char *fname = a[0];
    if (fname[0] == '\0')
    {
        return; /* ")9ASSM" or ")9ASSM ,0" - no new source stream */
    }
    if (st->include_depth > 8)
    {
        mac_err(st, ")9ASSM nested too deeply:", fname);
        return;
    }
    /* save the caller's stream position markers */
    const char *save_file = st->cur_file;
    int save_line = st->cur_line;
    bool save_eof = st->end_of_file_seen;
    st->include_depth++;
    if (!mac_assemble_file(st, fname))
    {
        mac_err(st, ")9ASSM cannot open:", fname);
    }
    st->include_depth--;
    st->cur_file = save_file;
    st->cur_line = save_line;
    st->end_of_file_seen = save_eof;
}

static void rcmd_mcdef(mac_state *st, const char *arg, FILE *lst)
{
    (void)lst;
    macro_begin(st, arg);
}

static void rcmd_8dump(mac_state *st, const char *arg, FILE *lst)
{
    (void)arg;
    (void)lst;
    /* )8DUMP: IMPLEMENTED (cmd_8dump). MAC's )SYMBOL form executing
     * TSS's assembled 8DUMP routine, which PUNCHES the TSS-binary-
     * format distribution tape (src/TSS3.SYMB:191-231). mac reproduces
     * that routine's punch output byte for byte on the -p file and
     * touches no disc - exactly like the original, where the disc was
     * written only when the punched tape was BOOTED (TBOOT -> HDKOP,
     * src/TSS3.SYMB:126). See docs/TSS-BRINGUP.md sec 6.7.            */
    cmd_8dump(st);
}

/* NOTE: there was once a second, unreachable ")9ASSM" handler in the old
 * if-chain with a "TODO nested include" log. It was dead code - the real
 * )9ASSM handler (which fully implements nested includes) matched first
 * and returned, so control never reached it. Removed.                    */

/* )SOVER: INTENTIONAL, documented no-op, so it has no table entry.
 * [VERIFIED docs/TSS-ARCHITECTURE.md (overlay chapter) HEADLINE + sec 1.3 + sec 6]
 * )SOVER exists only inside the "NMACF variant of the OVERX macro
 * (TSS3.SYMB:78); every golden build (ASSYSA/ASSYSB/DRUM) sets the
 * MACF mark, so "NMACF is FALSE and )SOVER is never assembled at
 * all. It would run SOVER machine code to write the overlay image
 * to disc; the run-time disc contract is reproduced directly by
 * )9MOVE (image staging) + the CDC-disc image writer
 * (mac_write_cdc_disc), per TSS-ARCHITECTURE.md (overlay chapter)
 * sec 7, so on the builds mac-c targets it correctly does nothing.
 * We do NOT fake ND-100 execution.                                  */

/* The commands, in the order the old if-chain tested them (a line takes the
 * first entry whose name is a prefix of it). )LINE is not here: it is
 * handled with '@' before this table (it ends the stream).               */
static const struct
{
    const char *name;
    rcmd_fn     fn;
} RCMD[] = {
    { ")FILL", rcmd_fill },   { ")KILL", rcmd_kill },     { ")PCL", rcmd_pcl },
    { ")LIST", rcmd_list },   { ")BPUN", rcmd_bpun },     { ")9READ", rcmd_9read },
    { ")WRTM", rcmd_wrtm },   { ")NWRT", rcmd_nwrt },     { ")WRITE", rcmd_write },
    { ")WRUS", rcmd_wrus },   { ")WLOC", rcmd_wloc },     { ")WMNE", rcmd_wmne },
    { ")9SET", rcmd_9set },   { ")ZERO", rcmd_zero },     { ")CHANGE", rcmd_change },
    { ")9MOVE", rcmd_9move }, { ")CORE", rcmd_core },     { ")PRINT", rcmd_print },
    { ")PUNCH", rcmd_punch }, { ")9ASCI", rcmd_9asci },   { ")9MSG", rcmd_9msg },
    { ")CLEAR", rcmd_clear }, { ")9PARI", rcmd_9pari },   { ")9LITR", rcmd_9litr },
    { ")SETSM", rcmd_setsm }, { ")RESSM", rcmd_ressm },   { ")9EXIT", rcmd_9exit },
    { ")9TSS", rcmd_9exit },  { ")9ASSM", rcmd_9assm },   { ")MCDEF", rcmd_mcdef },
    { ")8DUMP", rcmd_8dump },
    { NULL, NULL }
};

/* The table above, for mac --grammar (mac_grammar_json in mac_api.c):
 * the number of commands and the name of command i, NULL past the end. */
size_t mac_command_count(void)
{
    size_t n = 0;
    while (RCMD[n].name != NULL)
    {
        n++;
    }
    return n;
}

const char *mac_command_name(size_t i)
{
    return i < mac_command_count() ? RCMD[i].name : NULL;
}

/* A library-mark statement (ND-60.096.01 3.2.3.10): '"EXPR' opens a region that is assembled only when EXPR is
 * true, a bare '"' turns assembly on again. The mark is a STATEMENT: its expression ends at the ';', and the
 * statements after it on the same line are under the new condition. Measured on the real MAC (FMAC-1408D),
 * ND-100 oracle 2026-12-27, tests/mac/mark: '"P1; SAA 1 ;"' assembles SAA 1 when P1 is a mark and the line's own
 * last '"' closes the region (MM01, MM03); '"P2; SAA 3' with no closing '"' leaves the region open (MM02);
 * 'SAA 1; "P2' opens it after SAA 1 (MM06); 'SAA 1; "' inside a false region skips SAA 1 and closes it (MM07).
 * Returns false when TP (blanks already skipped) is not a mark statement. */
static bool mark_stmt(mac_state *st, const char *tp)
{
    if (tp[0] != '"')
    {
        return false;
    }
    const char *expr = tp + 1;
    while (isspace((unsigned char)*expr))
    {
        expr++;
    }
    st->cond_active = (*expr == '\0') ? true : eval_mark(st, expr);
    return true;
}

/* Split a source line (comment already taken off) on ';' outside '...' strings and '#ab' constants, and run each
 * statement: a mark statement always (mark_stmt), any other only while the region is on. */
static void line_statements(mac_state *st, char *s)
{
    char *start = s;
    bool inq = false;
    for (char *p = s;; p++)
    {
        /* skip '#ab' whole so that "##'" and "## ;" do not disturb the
         * quote state or split the statement                              */
        if (p[0] == '#' && p[1] != '\0' && p[2] != '\0')
        {
            p += 2;
            continue;
        }
        if (*p == '\'')
        {
            inq = !inq;
        }
        if ((*p == ';' && !inq) || *p == '\0')
        {
            char save = *p;
            *p = '\0';
            char tmp[512];
            strncpy(tmp, start, sizeof(tmp) - 1);
            tmp[sizeof(tmp) - 1] = '\0';
            const char *tp = tmp;
            while (*tp != '\0' && isspace((unsigned char)*tp))
            {
                tp++;
            }
            /* "SAA -A; JMP I (SPOP; )KILL A": a )KILL after ';' kills, as the
             * real MAC does (real SINTRAN macro FLEAV, NPL-SOURCE-2 05-SSCOM;
             * measured 2026-12-21, 006-S3FS round 24 MH07: SDATA's A=6 after
             * FLEAV is no error). )KILL and )FILL were measured after a ';'. */
            if (mark_stmt(st, tp) || !st->cond_active)
            {
                /* a mark statement, or a statement in a false region: nothing to assemble */
            }
            else if (strncmp(tp, ")KILL", 5) == 0)
            {
                cmd_kill(st, tp + 5);
            }
            else if (strncmp(tp, ")FILL", 5) == 0)
            {
                /* "JMP ,X; )FILL": a )FILL after ';' dumps the pool there, and statements after it on the line are
                 * assembled after the pool (real FMAC-1408D, tests/mac/literal LP10, LP11; ND's MP-P2-2 line
                 * "X:=GOTAB(T); *2BANK; JMP ,X; )FILL"). Before, the text was taken as an undefined name. */
                cmd_fill(st);
            }
            else
            {
                assemble_stmt(st, tmp);
            }
            if (save == '\0')
            {
                break;
            }
            start = p + 1;
        }
    }
}

/* The real per-line worker. mac_line() below wraps it so the -L address
 * listing can bracket every return path without disturbing this control
 * flow (which has many early returns).                                    */
static void mac_line_inner(mac_state *st, const char *line)
{
    st->cur_line++;

    /* While capturing a macro definition every line is swallowed verbatim
     * (comments included) until the ']' terminator.                       */
    if (st->capturing)
    {
        char raw[1024];
        size_t r = 0;
        for (const char *p = line; *p != '\0' && r < sizeof(raw) - 1; p++)
        {
            if (*p == '\r' || *p == '\n')
            {
                break;
            }
            raw[r++] = *p;
        }
        raw[r] = '\0';
        macro_capture_line(st, raw);
        return;
    }

    /* strip trailing CR/LF */
    char buf[1024];
    size_t n = 0;
    for (const char *p = line; *p != '\0' && n < sizeof(buf) - 1; p++)
    {
        if (*p == '\r' || *p == '\n')
        {
            break;
        }
        buf[n++] = *p;
    }
    buf[n] = '\0';

    /* Strip the '%' comment (not inside a quoted string). '##c' character
     * constants are skipped whole, otherwise a construct such as
     * "AAA -##'" would toggle the quote state and swallow the rest of the
     * line (TSS2 OPIII does exactly this).                                */
    bool inq = false;
    for (size_t i = 0; i < n; i++)
    {
        if (buf[i] == '#' && i + 2 < n)
        {
            i += 2; /* skip '#' and the two literal characters after it */
            continue;
        }
        if (buf[i] == '\'')
        {
            inq = !inq;
        }
        else if (buf[i] == '%' && !inq)
        {
            buf[i] = '\0';
            n = i;
            break;
        }
    }

    /* skip empties */
    char *s = buf;
    while (*s != '\0' && isspace((unsigned char)*s))
    {
        s++;
    }
    if (*s == '\0')
    {
        return;
    }

    /* NOTE: ')LINE' is deliberately NOT handled before the library-mark
     * test below. It is an ordinary command and must be skipped inside a
     * false conditional region like any other. TSS5:1980 opens "TSBIN and
     * TSS5:1981 is a ")LINE" that belongs to the TSBIN (binary tape) build
     * only; executing it unconditionally ends TSS5 nine hundred lines
     * early AND leaves the conditional switched off, which then silently
     * swallows the ")LIST" at the end of ASSYSA. The archived ASYMB dump
     * contains the symbols defined after that point, so the original MAC
     * plainly assembled straight past it.                                */

    /* NOTE on '&L': '&' is not a MAC operator or command character, so a
     * line such as "&L" is parsed as an ordinary expression statement and
     * therefore EMITS ONE WORD. This is not a guess: golden ASYMB gives
     * LEV7=004176 while ECH02=004165 with an 8-word data line between them,
     * i.e. the original build advanced one extra word exactly where the
     * "&L" on TSS1:1796 sits. Earlier "&L" lines (TSS1:61, TSS1:177) are
     * immediately followed by "0/" and "20/", which reset the location
     * counter, which is why they leave no trace in the symbol values.
     * So: do NOT skip these lines - let them fall through to the
     * expression path below.                                              */

    /* A line that starts with a library mark, and every line inside a false region, go statement by statement: a
     * '"' statement anywhere on the line opens or closes a region, and the other statements are assembled only
     * while the region is on (line_statements). */
    if (s[0] == '"' || !st->cond_active)
    {
        line_statements(st, s);
        return;
    }

    /* '@' or ')LINE': stop assembling this stream and return control to the
     * console, reporting the diagnostic count (ND-60.096.01 )LINE).       */
    if (s[0] == '@' || strncmp(s, ")LINE", 5) == 0)
    {
        st->end_of_file_seen = true;
        if (st->listing)
        {
            fprintf(st->listing, "%06o DIAGNOSTICS\n", st->errors);
        }
        return;
    }

    /* commands starting with ')' that we handle at the line level: the
     * table RCMD above, first prefix match in table order               */
    /* ")KILL A; A=$PAR +1": the names of )KILL end at ';' and the rest of the
     * line is assembled as statements. Measured on the real MAC, ND-100
     * oracle lane, 2026-12-21 (006-S3FS round 24, MH10: the real SINTRAN
     * macro DATA of NPL-SOURCE-2 05-SSCOM called twice, 0 diagnostics, the
     * second A is the new value). Only )KILL was measured this way. */
    if (strncmp(s, ")KILL", 5) == 0)
    {
        char *semi = strchr(s, ';');
        if (semi != NULL)
        {
            *semi = '\0';
            cmd_kill(st, s + 5);
            char *rest = semi + 1;
            while (*rest != '\0' && isspace((unsigned char)*rest))
            {
                rest++;
            }
            memmove(s, rest, strlen(rest) + 1);
            if (*s == '\0')
            {
                return;
            }
        }
    }
    if (s[0] == ')')
    {
        FILE *lst = st->listing ? st->listing : stdout;
        for (size_t i = 0; RCMD[i].name != NULL; i++)
        {
            size_t n = strlen(RCMD[i].name);
            if (strncmp(s, RCMD[i].name, n) == 0)
            {
                RCMD[i].fn(st, s + n, lst);
                return;
            }
        }

        /* Any other unhandled ')' command: accepted and ignored. The TSS
         * corpus uses none besides the documented no-ops in the table
         * notes above; there is no image or symbol-table effect.            */
        return;
    }

    line_statements(st, s);
}


/* ---------------------------------------------------------------------- */
/* -L address listing                                                      */
/*                                                                         */
/* One row per source line:                                                */
/*                                                                         */
/*     file:line   address  words...   source                              */
/*                                                                         */
/* Real MAC has no such mode - this is a mac-c debugging aid. It exists    */
/* because nothing else in the project maps a source line to the address   */
/* it assembled to: the archived LIST*.SYMB streams carry diagnostics      */
/* only, and hand-derived addresses have been wrong every time they were   */
/* attempted (see docs/HANDOFF-2026-07-26.md).                             */
/* ---------------------------------------------------------------------- */

/* Trim CR/LF and trailing blanks so the source column stays aligned.      */
static void al_trim(const char *in, char *out, size_t cap)
{
    size_t n = 0;
    for (const char *p = in; *p != '\0' && n + 1 < cap; p++)
    {
        if (*p == '\r' || *p == '\n')
        {
            break;
        }
        out[n++] = *p;
    }
    while (n > 0 && (out[n - 1] == ' ' || out[n - 1] == '\t'))
    {
        n--;
    }
    out[n] = '\0';
}

/* Basename of the current source file, so rows stay narrow.               */
static const char *al_basename(const char *path)
{
    if (path == NULL)
    {
        return "<console>";
    }
    const char *b = path;
    for (const char *p = path; *p != '\0'; p++)
    {
        if (*p == '/' || *p == '\\')
        {
            b = p + 1;
        }
    }
    return b;
}

#define AL_WORDS_PER_ROW 6
/* "|" + two characters per word + "|" */
#define AL_ASCII_WIDTH (AL_WORDS_PER_ROW * 2 + 2)

/* The character of one byte in the ASCII column: printable ASCII as it is, any other byte as a dot. The high byte of a word comes first
 * (ND-100 byte order). */
static char al_printable(unsigned b)
{
    return (b >= 32u && b < 127u) ? (char)b : '.';
}

#define AL_LABEL_WIDTH 8
#define AL_MNEMONIC_WIDTH 6

/* Splits the text of a source line for the listing into the symbol it defines and the statement, so the listing shows the symbol in its
 * own column. A symbol is a name followed by a comma (LOOP, LDA V) or by an equals sign (S=*, V=*;0); the comma is dropped, the equals sign
 * stays at the start of the statement. The mnemonic and its operand are set apart by one fixed-width column instead of the blanks of the
 * source, so that the mnemonics stand under each other. A comment, a ) command and a string are kept as written. */
static void al_split_statement(const char *src, char *label, size_t label_cap, char *text, size_t text_cap)
{
    const char *p = src;
    size_t n = 0;
    label[0] = '\0';
    while (*p == ' ' || *p == '\t')
    {
        p++;
    }
    while (isalnum((unsigned char)p[n]))
    {
        n++;
    }
    if (n > 0 && (p[n] == ',' || p[n] == '='))
    {
        snprintf(label, label_cap, "%.*s", (int)n, p);
        p += n + (p[n] == ',' ? 1 : 0);
        while (*p == ' ' || *p == '\t')
        {
            p++;
        }
    }
    size_t m = 0;
    while (isalnum((unsigned char)p[m]))
    {
        m++;
    }
    if (m > 0 && (p[m] == ' ' || p[m] == '\t'))
    {
        const char *operand = p + m;
        while (*operand == ' ' || *operand == '\t')
        {
            operand++;
        }
        snprintf(text, text_cap, "%-*.*s %s", AL_MNEMONIC_WIDTH, (int)m, p, operand);
    }
    else
    {
        snprintf(text, text_cap, "%s", p);
    }
}

/* A buffered listing row. Rows are accumulated during assembly and written
 * by asm_list_flush() once every fixup has been applied, so the words
 * column shows what the image ACTUALLY contains. Printing during assembly
 * would show forward references unpatched - "STA IDXA" would read 004000
 * with a zero displacement - which is precisely the class of misreading
 * this listing exists to prevent.                                         */
typedef struct al_row
{
    char            pos[64];
    char            file[64]; /**< basename of the source file (-S)       */
    int             line;     /**< its line number (-S)                     */
    char            src[256];
    uint16_t       *addr;   /**< the address of each word (n of them)      */
    int             n;      /**< word count, or -1 when out of memory      */
    uint16_t        loc;    /**< location counter when the line started    */
    int             depth;  /**< mac_line recursion depth                  */
    struct al_row  *next;
} al_row;

static al_row *g_al_head = NULL;
static al_row *g_al_tail = NULL;

/* One row of the source map. The debugger (libsymbols) finds the file of a row by the part after the last slash, so a Windows path
 * is written with slashes. */
static void srcmap_row(FILE *out, const char *file, int line, unsigned addr)
{
    for (const char *p = file; *p != '\0'; p++)
    {
        fputc(*p == '\\' ? '/' : *p, out);
    }
    fprintf(out, ":%d -> %06o\n", line, addr);
}

/* A label is remembered for the source map: the rows FUNC:NAME -> address name the places of the program, and the debugger shows the name in
 * the stack frame (libsymbols reads them as functions). */
/* One word of the current line, for the -L listing and the -S source map. The list grows with the line (a )FILL holds the
 * whole literal pool); when memory runs out the line is marked -1 and the listing says so. */
void al_record(mac_state *st, uint16_t addr, uint16_t word)
{
    if (st->al_n < 0)
    {
        return;
    }
    if (st->al_n == st->al_cap)
    {
        int nc = st->al_cap ? st->al_cap * 2 : MAC_ASM_LIST_MAX;
        uint16_t *na = (uint16_t *)realloc(st->al_addr, (size_t)nc * sizeof *na);
        if (na == NULL)
        {
            st->al_n = -1;
            return;
        }
        st->al_addr = na;
        uint16_t *nw = (uint16_t *)realloc(st->al_word, (size_t)nc * sizeof *nw);
        if (nw == NULL)
        {
            st->al_n = -1;
            return;
        }
        st->al_word = nw;
        st->al_cap = nc;
    }
    st->al_addr[st->al_n] = addr;
    st->al_word[st->al_n] = word;
    st->al_n++;
}

void srcmap_label(mac_state *st, const char *name, uint16_t addr)
{
    if (st->src_map == NULL || name[0] == ',')      /* a name with a comma in front is one the compiler made up (,0001) */
    {
        return;
    }
    if (st->sm_nlab == st->sm_caplab)
    {
        st->sm_caplab = st->sm_caplab ? st->sm_caplab * 2 : 64;
        st->sm_lab_name = (char (*)[MAC_SYM_LEN + 1])realloc(st->sm_lab_name, (size_t)st->sm_caplab * sizeof *st->sm_lab_name);
        st->sm_lab_addr = (uint16_t *)realloc(st->sm_lab_addr, (size_t)st->sm_caplab * sizeof *st->sm_lab_addr);
    }
    memcpy(st->sm_lab_name[st->sm_nlab], name, MAC_SYM_LEN + 1);
    st->sm_lab_addr[st->sm_nlab] = addr;
    st->sm_nlab++;
}

void asm_list_flush(mac_state *st)
{
    for (al_row *r = g_al_head; r != NULL; )
    {
        al_row *next = r->next;
        /* -S: one row for every word a source line emitted, at the word's
         * address, its first word first: a )FILL, a text or a line of
         * several statements gives all its words (the debugger looks an
         * address up as the row at or below it, and a line up as its
         * lowest address). A line of the MAC text the NPL compiler wrote is
         * given as the NPL line behind it (-n), when the line map names one. */
        if (st->src_map != NULL && r->n > 0)
        {
            const char *mfile = r->file;
            int         mline = r->line;
            if (st->sm_text != NULL && strcmp(r->file, st->sm_text) == 0)
            {
                mfile = NULL;
                if (r->line >= 1 && (size_t)r->line <= st->sm_nlines
                    && st->sm_lines[r->line - 1] > 0)
                {
                    mfile = st->sm_source;
                    mline = st->sm_lines[r->line - 1];
                }
            }
            for (int w = 0; mfile != NULL && w < r->n; w++)
            {
                srcmap_row(st->src_map, mfile, mline, r->addr[w]);
            }
        }
        if (st->asm_list != NULL)
        {
            const char *ind = (r->depth > 0) ? "+ " : "";
            char label[MAC_SYM_LEN + 16];
            char text[256 + AL_MNEMONIC_WIDTH + 2];
            al_split_statement(r->src, label, sizeof label, text, sizeof text);
            /* Code or data: a statement that starts with a built-in symbol (LDA, SAA, COPY, EXIT, JMP ...) is an instruction; a number, a
             * string ('HELLO'), a literal cell or a symbol of the program is data. Only data gets the ASCII column. */
            bool is_code = false;
            {
                char first[MAC_SYM_LEN + 16];
                size_t k = 0;
                while (isalnum((unsigned char)text[k]) && k < sizeof first - 1)
                {
                    first[k] = text[k];
                    k++;
                }
                first[k] = '\0';
                if (k > 0)
                {
                    mac_sym *fs = sym_find(st, first);
                    is_code = (fs != NULL && fs->permanent);
                }
            }
            if (r->n < 0)
            {
                fprintf(st->asm_list, "%-16s %06o  %-*s %-*s %-*s %s%s\n", r->pos,
                        r->loc, AL_WORDS_PER_ROW * 7 - 1, "... (>64 words)",
                        AL_ASCII_WIDTH, "", AL_LABEL_WIDTH, label, ind, text);
            }
            else if (r->n == 0)
            {
                fprintf(st->asm_list, "%-16s %06o  %-*s %-*s %-*s %s%s\n", r->pos,
                        r->loc, AL_WORDS_PER_ROW * 7 - 1, "",
                        AL_ASCII_WIDTH, "", AL_LABEL_WIDTH, label, ind, text);
            }
            else
            {
                for (int i = 0; i < r->n; i += AL_WORDS_PER_ROW)
                {
                    char words[AL_WORDS_PER_ROW * 7 + 1];
                    char ascii[AL_WORDS_PER_ROW * 2 + 3];
                    size_t w = 0;
                    size_t a = 0;
                    ascii[a++] = '|';
                    for (int j = i; j < r->n && j < i + AL_WORDS_PER_ROW; j++)
                    {
                        w += (size_t)snprintf(words + w, sizeof(words) - w,
                                              "%06o ", st->mem[r->addr[j]]);
                        ascii[a++] = al_printable(((unsigned)st->mem[r->addr[j]] >> 8u) & 0xFFu);
                        ascii[a++] = al_printable((unsigned)st->mem[r->addr[j]] & 0xFFu);
                    }
                    ascii[a++] = '|';
                    ascii[a] = '\0';
                    /* the column is for text: a string (statement starts with a quote); not for instructions, and not for numbers */
                    bool printable = false;
                    for (size_t q = 1; q + 1 < a; q++)
                    {
                        printable = printable || ascii[q] != '.';
                    }
                    if (is_code || !printable || text[0] != '\'')
                    {
                        ascii[0] = '\0';
                    }
                    if (w > 0) { words[w - 1] = '\0'; } else { words[0] = '\0'; }

                    if (i == 0)
                    {
                        fprintf(st->asm_list, "%-16s %06o  %-*s %-*s %-*s %s%s\n",
                                r->pos, r->addr[0], AL_WORDS_PER_ROW * 7 - 1,
                                words, AL_ASCII_WIDTH, ascii, AL_LABEL_WIDTH, label, ind, text);
                    }
                    else
                    {
                        fprintf(st->asm_list, "%-16s %06o  %-*s %s\n", "",
                                r->addr[i], AL_WORDS_PER_ROW * 7 - 1, words, ascii);
                    }
                }
            }
        }
        free(r->addr);
        free(r);
        r = next;
    }
    g_al_head = NULL;
    g_al_tail = NULL;
    if (st->src_map != NULL)
    {
        for (int i = 0; i < st->sm_nlab; i++)
        {
            fprintf(st->src_map, "FUNC:%s -> %06o\n", st->sm_lab_name[i], st->sm_lab_addr[i]);
        }
    }
    free(st->sm_lab_name);
    free(st->sm_lab_addr);
    st->sm_lab_name = NULL;
    st->sm_lab_addr = NULL;
    st->sm_nlab = st->sm_caplab = 0;
}

void mac_line(mac_state *st, const char *line)
{
    if (st->table_full)
    {
        return; /* after TABLE FULL / LOCAL the real MAC assembles nothing more (tests/mac/range TJ02) */
    }
    if (st->asm_list == NULL && st->src_map == NULL)
    {
        mac_line_inner(st, line);
        return;
    }

    /* A nested mac_line (macro expansion, or a line read by )9ASSM from
     * inside another line) must not clobber the outer line's word list.
     * The outer lists are set aside and the inner line gets new ones; the
     * inner line prints its own row, indented by depth.                   */
    uint16_t *save_addr = st->al_addr;
    uint16_t *save_word = st->al_word;
    int       save_n    = st->al_n;
    int       save_cap  = st->al_cap;
    st->al_addr = NULL;
    st->al_word = NULL;
    st->al_cap  = 0;

    const char *file = al_basename(st->cur_file);
    int         lno  = st->cur_line + 1; /* mac_line_inner bumps it first  */
    int         depth = st->al_depth;
    char        src[256];
    al_trim(line, src, sizeof(src));

    uint16_t loc_before = st->loc;
    st->al_n = 0;
    st->al_depth = depth + 1;

    mac_line_inner(st, line);

    st->al_depth = depth;
    int n = st->al_n;

    /* Buffer the row; asm_list_flush() prints it after fixups are applied. */
    if (!(n == 0 && src[0] == '\0'))
    {
        al_row *r = (al_row *)malloc(sizeof(al_row));
        if (r != NULL)
        {
            snprintf(r->pos, sizeof(r->pos), "%s:%d", file, lno);
            snprintf(r->file, sizeof(r->file), "%s", file);
            r->line = lno;
            snprintf(r->src, sizeof(r->src), "%s", src);
            r->n = n;
            r->loc = loc_before;
            r->depth = depth;
            r->next = NULL;
            r->addr = st->al_addr; /* the row takes the line's list */
            st->al_addr = NULL;
            if (g_al_tail == NULL) { g_al_head = r; }
            else                   { g_al_tail->next = r; }
            g_al_tail = r;
        }
    }

    /* restore the enclosing line's accumulation */
    free(st->al_addr); /* not taken by a row */
    free(st->al_word);
    st->al_addr = save_addr;
    st->al_word = save_word;
    st->al_cap  = save_cap;
    st->al_n = save_n;
}
