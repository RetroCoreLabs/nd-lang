/*
 * parse.c - parser and binder of the PLANC front end, in one pass.
 *
 * They cannot be two passes: a name written after a value is a routine call with that
 * value as in-value, or the next statement, depending on what the name was declared as
 * (RM 7953). PLANC is declare-before-use, so one pass with a symbol table decides it - the
 * real compiler works the same way.
 *
 * Sources of the rules:
 *   docs/spec/                      rule tables from the reference manual ("D-", "E-", "S-",
 *                                   "R-", "M-" ids), each with its manual line
 *   docs/measurements/              what the real PLANC-500 G compiler did ("probe XXXnn")
 *
 * Expressions are parsed by precedence climbing. Every infix thing has a strength on its
 * left and a strength at which its right operand is parsed; higher binds tighter
 * (priority table RM 6119 ff., measured in probes EXP01-EXP10):
 *
 *    1  =:  :=:   (left side)        8  +  -  SHIFT
 *    2  OR XOR                       9  *  /
 *    3  AND                         10  unary -  ++  --
 *    4  NOT                         11  **  ABS  MOD  routine calls
 *    5  IN INSERT APPEND REMOVE     12  =:  :=:  (right side: one operand)
 *    6  =  ><  >  <  >=  <=         14  ADDR IND INISTACK
 *    7  :  (implied range)
 *
 * The table is a measurement, not the manual's wording, and some rows look wrong and are
 * right (docs/measurements/expressions-2026-10-11.md; do not "repair" them):
 *   - MOD binds tighter than "*":            7 MOD 4 * 2 is 6           (probe EXP02)
 *   - SHIFT is as strong as "+", left first: 1 SHIFT 2 + 1 is 5         (probe EXP02)
 *   - "**" goes from the left:               2**3**2 is 64              (probe EXP02)
 *   - unary minus is weaker than MOD and "**": -27 MOD 5 is -2, -2**2 is -4
 *                                                                (probes EXP02, EXP03)
 *   - a store takes ONE operand on its right and its value then goes on to the left of
 *     what follows: "a =: b + 1 =: c" gives b = a and c = a + 1        (probe EXP01)
 *   - a call with an in-value (strength 11) binds before "+": "2 + 3 twice =: n" is 8,
 *     and "2 + 3 twice show" is ILLEGAL DATA TYPE "+" (program ch10/T1013 of
 *     docs/tutorial/new-findings.md B.11)
 * The numbers stand in three places that must stay in step: this table, `std[]` in
 * predeclare (the word operators) and binary_strength (the operators written with
 * special characters); the operand strengths 10 and 12 are written out in parse_operand
 * and parse_expr.
 *
 * The compiler commands that change what is compiled - $INCLUDE, $IF, $MACRO and the
 * calls of macros - are carried out here too, on the token list, at the moment the parser
 * reaches them (directives.inc, macros.inc). They cannot be a phase of their own in front
 * of the parser: $IF tests names the program declares, a macro shares its name space with
 * the declarations and lives as long as the routine or module it is defined in.
 *
 * The checks of names and types are done here too, while the tree is built: the rules for
 * names are in declare_how, the type rules in types.inc. Only what was measured on the
 * real compiler or is forbidden by the manual in so many words is reported
 * (docs/measurements/types-2026-10-12.md; its section 8 lists what is passed unchecked).
 */
#include "fe_internal.h"
#include "order.h"
#include "stmt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- parser state ------------------------------------------------------------------ */

typedef enum
{
    SC_OUTER,
    SC_MODULE,
    SC_ROUTINE,
    SC_RECORD
} scope_kind;

typedef struct scope
{
    struct scope *up;
    fe_sym *syms;
    scope_kind kind;
    uint32_t data_size; /* SC_MODULE: bytes of the data area used so far */
    int data_seen;      /* SC_MODULE: a data-element, a routine or the main
                                   program has been declared: from here on IMPORT and
                                   EXPORT are misplaced (parse_module_items) */
    const fe_type *rec_base; /* SC_RECORD of a variant: its base record type, else NULL */
} scope;

/* A module being read (parse_module), so that its end can also run where PLANC-500 G runs
 * it: at an ENDMODULE inside a record body (record_list). */
struct module_ctx
{
    struct module_ctx *up; /* the module around, or NULL */
    int32_t sym_index;     /* the module's entry for the tools */
    int32_t saved_parent;
    int32_t saved_module;
    int saved_broken;
    scope *sc;             /* the module's own scope */
    int ended;             /* 1: its end has run (module_tail) */
};

typedef struct
{
    planc_result *res;
    const planc_token *t;
    size_t n;
    size_t i;
    scope *sc;
    fe_type *in_type;                       /* in-value type of the routine being parsed, or NULL */
    int failed;                             /* the statement being parsed already has an error */
    int32_t next_const;                     /* value of the next CONSTANT written without one */
    uint8_t op_overwritten[PLANC_OP_COUNT]; /* an operator word that was read as the declared
                                   name of an unknown declaration: its symbol entry now holds the
                                   error-marker type, so its next use is ILLEGAL DATA TYPE
                                   (probe UNK05; unknown-name-2026-10-15.md section 3.4) */
    int ranges;                             /* > 0: "a : b" is an implied range here (index lists,
                                        FOR and INCASE lists, IN, bounds, start values).
                                        Elsewhere ':' cannot go on an expression: a
                                        declaration after the first statement of a routine
                                        gives ILLEGAL SYNTAX ":" (probes DCL20, DCL26) */
    int comma_list;                         /* 1: inside the parameters of a call. A "," then
                                        goes on an operand of NOT, AND, OR or XOR (the words
                                        of strength 4 and below): "r2(NOT i, j)" is
                                        NOT (i, j), one parameter (probes XN03-XN44,
                                        PLANC-100 F and PLANC-500 G alike) */
    fe_type ty_int;
    fe_type ty_bool;
    fe_type ty_void;
    fe_type ty_err;
    fe_type ty_byte;
    fe_type ty_real;
    fe_type ty_real8; /* the type of a REAL literal after a $REAL-PRECISION of 8 or more */
    int real_double;  /* a $REAL-PRECISION of 8 or more has been read (it is never taken back:
                         probes RD68, RD72); the ND-500 only (directives.inc) */
    int debug_mode;   /* the last $DEBUG-MODE said ON (G keeps it in 080070E0, written at
                         08002C13 only; directives.inc) */
    fe_type ty_label;
    fe_type ty_string;
    fe_type ty_bytes;
    fe_type ty_any;
    const char *mon_names; /* the text of the MON-CALL-NAMES file, bit 7 of every
                                        character cleared; NULL until it is asked for */
    size_t mon_names_len;
    int mon_names_state; /* 0: not asked for yet, 1: read, 2: not there */
    /* macros (macros.inc) */
    int nmacros;         /* macros defined so far; 0: no name is looked up */
    int no_expand;       /* > 0: text that is skipped, not compiled ($IF): a
                                        name in it is not a macro call */
    int peeking;         /* > 0: peek1 looks one token ahead; a command error is not
                                        raised there (command_error_raises) */
    size_t not_macro;    /* index + 1 of the name token last looked up and found
                                        to be no macro, so that it is looked up once */
    uint8_t *file_depth; /* for every file of res->files: 0 = a file; n = the
                                        text of a macro call, n calls deep */
    size_t nfile_depth;
    int using_depth;            /* USING blocks open around the statement being parsed */
    int main_pending;           /* 1: the statement list read next is the body of a
                                        main program (set by parse_routine, taken and
                                        cleared by parse_statements) */
    size_t endroutine_next;     /* 1 + the token index just behind the last ENDROUTINE
                                   read (routine_body_and_end), for module_item_tail */
    int body_pending;           /* 1: the statement list read next is the body of a
                                        routine or of the main program - the one statement
                                        list with a declaration part in which "type name
                                        (" starts a declaration (set by parse_routine,
                                        taken and cleared by parse_statements) */
    int type_of_typedef;        /* 1: the type read next is the whole type of a
                                        TYPE statement (set by parse_typedef, taken and
                                        cleared by parse_type) */
    fe_type *typedef_entry;     /* the type of the name a TYPE statement declares, while
                                        its type is read: PLANC-500 G 08008E3C, set by the
                                        TYPE statement (08005F9C), put back at 08006057 */
    const planc_token *typedef_at; /* the first word of that type */
    fe_type *record_self_next;  /* the TYPE's entry handed to the record body read next
                                        (parse_keyword_type) */
    fe_type *open_self;         /* the entry of the TYPE whose record body is open (G: the
                                        name's entry is the record, 0800874C) */
    struct scope *open_self_scope; /* that record's component scope */
    int modules_open;           /* MODULE statements read whose ENDMODULE is not read yet
                                        (end_command_on_f) */
    fe_node *outer_module;      /* the open MODULE of the outer level, or NULL */
    int squeeze;                /* $OPTION SQUEEZE (not OFF) was read before the first
                                        MODULE; the ND-500 only (directives.inc) */
    int library_mode;           /* the last $LIBRARY-MODE said ON; the ND-500 only
                                        (directives.inc) */
    int module_read;            /* 1: a MODULE statement has been read (08008E34 set to 1
                                        by the module handler, 08005177) */
    int rec_list;               /* 1: the module's statement list is reading the body of a
                                        record (parse_record_body, record_list) */
    int ended_in_record;        /* 1: the input ended inside a record body read by the
                                        module's statement list: the byte reader 08000013
                                        gives code 3 at the end of the file (0800007A, retk),
                                        every catcher passes it up (08000E33, 08004632,
                                        08002237), so every list returns and nothing more is
                                        said (record_list; docs/measurements/
                                        k4-statement-codes-2026-12-13.md) */
    struct module_ctx *mod;     /* the module being read (parse_module): an ENDMODULE in
                                        a record body ends it there (record_list) */
    int module_broken;          /* 1: the ENDMODULE of the module being read is
                                        MISPLACED STATEMENT "ENDMODULE" in the real
                                        compiler - its name was taken, or its main
                                        program ended without INISTACK (parse_module) */
    int if_depth;               /* $IF groups open whose text is being compiled: a
                                        $ELSE, $ELSIF or $ENDIF met with none open is an
                                        error (directives.inc, command) */
    unsigned char if_else_on[64]; /* [if_depth]: 1 when the $ELSE of that group is compiled
                                        too - a $IF whose test failed (directives.inc,
                                        conditional, BUGS.md B22) */
    fe_type *out_type;         /* out-value type of the routine being parsed */
    int routine_mods;           /* MOD_ bits of the routine being parsed, 0 outside one */
    int resume;                 /* 1: CONSTANT or TYPE gave up at a name that is taken.
                                        At the outer level of a module the real compiler
                                        reads on from the token after the name (probes
                                        DCL42, DCL62); inside a routine that is not
                                        measured and the statement is skipped.
                                        2: an enumeration literal that is taken: the word
                                        also gets ILLEGAL SYNTAX and is not consumed
                                        (probes DCL64, ENM01) */
    int decl_left;              /* a declaration or CONSTANT at the outer level of a module
                                      ended at a ":" or ":=" it did not read (module_item_tail) */
    int decl_done;              /* a declaration at the outer level of a module ended with no
                                   error (module_item_other, module_item_tail) */
    int dropped_line;          /* set when a failed command put its name back: the scanner then
                                      hands the statement a pseudo-token for the dropped line end */
    int put_back_touches;       /* the word behind the put-back name touched it (constant_command) */
    size_t put_back;            /* 1 + the index of the name a failed $CONSTANT read last: the
                                      real compiler puts it back (0800C618) and reads on from it;
                                      0 = nothing to put back */
    const planc_token *go_lost; /* the GO of "GO name" with a name that is not declared:
                                        every statement list around it ends, and each one
                                        reads the GO again (go_lost_end; probes GOP01-GOP10) */
    const planc_token
        *errtype_stmt;            /* the statement that has had ILLEGAL DATA TYPE for a data-element
                                        of the error type */
    const planc_token *qual_first; /* the first component of an open record used as an operand
                                      in the expression being read: its QUALIFIER REQUIRED
                                      comes when the expression is checked (qualifiers_said) */
    size_t qual_ndiags;            /* the number of messages when qual_first was kept */
    const planc_token *ring_comma; /* the end of the statement behind which a record value put
                                      a "," in the symbol ring (record_value_without_paren) */
    int in_addr;                  /* the operand of ADDR is being read */
    const planc_token *call_name; /* the standard routine whose argument list is being read */
    int list_nest;                /* statement lists open that are not a routine body */
    int using_list_pending;       /* the next parse_statements is the body of a USING: not a
                                     list of the real compiler (USING, 08009D5C, reads its head
                                     only), so not read with the inner table 080094E4 */
    int record_list_pending;      /* the next parse_statements reads the components of a
                                     record inside a routine (parse_record_body): the list
                                     08004620 called by the record body 08008701 at 080087CE */
    /* Routines PLANC-500 G has entered that have no statement list of their own: a routine
     * heading inside a record inside a routine is entered (08007219: 08008E68 = the routine,
     * 08008E38 one deeper) before the order check 0800728E refuses it, and the error leaves
     * the declaration with nothing put back (orphan_heading). G's routine end 08007863 runs
     * for every ENDROUTINE a statement list meets while 08008E38 > 0 (080047F2-08004808) and
     * acts on 08008E68, so the ENDROUTINEs end G's routines one level at a time while our
     * lists end by their own call structure (docs/measurements/k4-routine-levels-2026-12-13.md). */
    struct
    {
        const planc_token *name; /* the routine's name in the heading */
        int depth;               /* G's 08008E38 when it was declared */
        int marked;              /* a routine end ran with 08008E68 at it: bit 3 of its byte
                                    +9 set (080133DE in 08013202, from 08007863) */
        int has_out;             /* its out-value type is not VOID: the routine end compares
                                    the word +18 of its type with VOID 08011464 (080078B5) */
    } orphans[8];               /* our own limit; a ninth is refused by name */
    int norphans;
    int orphan_open;       /* how many of them G has not ended yet (08008E38 minus ours) */
    int orphan_ptr;        /* 1 + the index of the orphan 08008E68 points at; 0: ours */
    size_t orphan_end_tok; /* 1 + the token index of the ENDROUTINE at which the list that
                              ended last ran an orphan's routine end; 0: none */
    const planc_token *orphan_stmt; /* the first word of the last such heading */
    fe_sym *body_sym;      /* the routine whose body routine_body_and_end reads */
    int body_lost;         /* that body is read on after an orphan's routine end took its
                              ENDROUTINE (routine_body_and_end) */
    size_t lost_return;    /* 1 + the token index of a RETURN read in such a body directly
                              before an ENDROUTINE (parse_return_statement); 0: none */
    size_t expr_misplaced; /* 1 + the index of the MISPLACED STATEMENT that RETURN gave there:
                              not the order check's message (shadow_end); 0: none */
    int leave_list; /* the CASE was given up inside such a list: it ends there (NIC01) */
    int inner_endroutine; /* a list inside a construct met ENDROUTINE and gave MISSING KEYWORD
                             (080049B5): the construct does not look for its end word */
    int go_extra;   /* REQUIRE ELSE errors of a CASE left by a lost GO (FGOP08) */
    const planc_token *go_label; /* the name behind that GO */
    int no_postfix;              /* 1: the operand read next takes no index list and
                                        no component after it (the operand of ADDR) */
    /* The error catchers of PLANC-500 G after a malformed token
     * (docs/measurements/recovery-2026-10-15.md; catcher_skip) */
    int escape;                  /* 1: the error of a malformed token is going out of
                                        the catcher that met it while it skipped */
    const planc_token *eos_back; /* the end of statement an inner statement list put
                                        back when it ended on a malformed token (read
                                        next by tk), or NULL */
    planc_token eos_back_tok;
    /* the real order check beside the parser (opt.order_shadow, plan K3) */
    fe_order shadow;
    const planc_token *shadow_tok; /* the first word of the statement being compared, or NULL */
    size_t shadow_ndiags;          /* messages there were when it started */
    int shadow_refused;            /* what the real check said about it */
    int shadow_state;              /* the state it was checked in */
    int shadow_kind;               /* the symbol kind it was classified as */
    int shadow_inistack;           /* the check asked for the INISTACK test */
    int shadow_class;              /* the class nibble it was classified with */
    unsigned shadow_entered;       /* routines whose body parse_routine has entered so far */
    unsigned shadow_entered_at;    /* the count when the statement started */
    /* symbols for the tools (planc.h, planc_symbol_*) */
    int32_t sym_parent;            /* index of the module, routine or TYPE whose
                                        declarations are being read, or -1 */
    int32_t sym_module;            /* index of the module being read, or -1 */
    int importing;                 /* > 0: inside IMPORT */
    int index_check;               /* 1: $OPTION ARRAY-INDEX-CHECK ON was read (G: bit 5 of
                                      0800710C, set at 08002AEB); postfix_index */
    size_t import_ndiags;          /* PLANC-100 F: messages before the IMPORT began
                                        (import_reads_definition) */
    fe_node *import_parent;        /* the node the IMPORT statement stands in */
    int import_left;               /* a routine of the IMPORT was read as a definition:
                                        the IMPORT is over (parse_import) */
    const planc_token *stmt;       /* the first token of the statement being read */
    const planc_token *decl_first; /* the first word of the declaration being read
                                        (parse_decl_statement), or NULL: BUGS.md T14 */
    int decl_type_words;           /* how many tokens the type of that declaration took
                                        (parse_decl_statement): 1 = the type is one name,
                                        a type entry of its own (BYTES, a TYPE name) */
    int loops;                     /* how many DO and FOR bodies the statement being
                                        read stands in (parse_statement, WHILE) */
    int set_decl_warned;           /* the declaration being read got OUT OF RANGE for
                                        its set type (parse_decl_statement): its start
                                        values get none of their own */
    int name_warned;               /* name_token gave IDENTIFIER ALREADY SPECIFIED/DECLARED
                                        for the name being declared (parse_declarator) */
    const target_layout *lay;     /* sizes of data on the machine compiled for
                                        (layout.inc); set once, from the options */
    int local_next_set;            /* PLANC-500 G: the next local address 08008E48 is no longer
                                        0 - a routine body was entered after MODULE (080072DF
                                        sets it to 14H); local_space_check */
    int bool_place;                /* PLANC-500 G: a BOOLEAN work place was made and given room
                                        (in a record at the outer level of the module), so the
                                        next comparison takes it again (0800B6D1, list
                                        08008F38); local_space_check */
    int inline_depth;              /* > 0: the body of an INLINE routine is being read for its
                                      expansion (G: source kind 1 on top, 080073C4;
                                      inline_expand) */
    int inline_skip;               /* 1: the body of an INLINE routine at its declaration, which
                                      is not read there (parse_routine) */
} parser;

/* ---- tokens ------------------------------------------------------------------------ */

static int expand_macro(parser *p); /* macros.inc */
static void stop_included_file(parser *p); /* directives.inc */
static const planc_token *command_error_raises(parser *p); /* directives.inc */
static const planc_token *end_command_on_f(parser *p);     /* directives.inc */
static const planc_token *load_in_module_on_f(parser *p);  /* directives.inc */

/* The token the parser is at. A name that is a macro is replaced here by the tokens of
 * its text, so that no other part of the parser ever sees a macro call: the real compiler
 * does it where it reads the source, whatever the statement around it is (probes MAC01,
 * MAC13, MAC16). */
static const planc_token *tk(parser *p)
{
    if (p->eos_back)
    {
        return p->eos_back;
    }
    for (;;)
    {
        while (p->t[p->i].kind == PLANC_TOK_COMMENT)
        {
            p->i++;
        }
        if (p->t[p->i].kind != PLANC_TOK_IDENT || !p->nmacros || p->no_expand || !expand_macro(p))
        {
            /* An ILLEGAL CHARACTER of an included file, read as source (not skipped by a
             * $IF: no_expand is 0): the rest of that file goes now (probes PRE04, LKN20;
             * include_file marks the token) */
            const planc_token *r = &p->t[p->i];
            if (r->kind == PLANC_TOK_ERROR && r->sub == PLANC_D_ILLEGAL_CHARACTER && r->file &&
                r->ivalue && !p->no_expand)
            {
                stop_included_file(p);
            }
            /* A command word that is no command raises an error where the word was asked
             * for, on PLANC-500 G and PLANC-100 F (command_error_raises) */
            if (r->kind == PLANC_TOK_DIRECTIVE &&
                (r->sub == PLANC_CMD_UNKNOWN || r->sub == PLANC_CMD_AMBIGUOUS) &&
                !p->no_expand && !p->peeking)
            {
                return command_error_raises(p);
            }
            /* PLANC-100 F: $EOF or $EXIT of the main source file (lexer.c, main_file_end_on_f) */
            if (r->kind == PLANC_TOK_DIRECTIVE &&
                (r->sub == PLANC_CMD_EOF || r->sub == PLANC_CMD_EXIT) && r->ivalue != 0 &&
                !p->no_expand && !p->peeking)
            {
                return end_command_on_f(p);
            }
            /* PLANC-100 F: $LOAD inside a module (load_in_module_on_f) */
            if (r->kind == PLANC_TOK_DIRECTIVE && r->sub == PLANC_CMD_LOAD && p->modules_open > 0 &&
                !p->no_expand && !p->peeking)
            {
                return load_in_module_on_f(p);
            }
            return &p->t[p->i];
        }
    }
}

/* The token after the one the parser is at (a macro call there is carried out too). */
static const planc_token *peek1(parser *p)
{
    const planc_token *r;
    size_t at;
    if (p->eos_back)
    { /* the token after it is the one the parser is at */
        const planc_token *back = p->eos_back;
        p->eos_back = NULL;
        p->peeking++;
        r = tk(p);
        p->peeking--;
        p->eos_back = back;
        return r;
    }
    if (tk(p)->kind == PLANC_TOK_EOF)
    {
        return tk(p);
    }
    at = p->i;
    p->i = at + 1;
    p->peeking++;
    r = tk(p);
    p->peeking--;
    p->i = at;
    return r;
}

static void next(parser *p)
{
    if (p->eos_back)
    { /* the end of statement that was put back */
        p->eos_back = NULL;
        return;
    }
    if (tk(p)->kind == PLANC_TOK_EOF)
    {
        return;
    }
    p->i++;
}

/*
 * THE ERROR CATCHERS OF PLANC-500 G AFTER A MALFORMED TOKEN
 *
 * Rule (docs/measurements/recovery-2026-10-15.md, read in nd500/planc-500-g00.asm and
 *   checked against probes): the lexer has dropped the rest of the line with its line end
 *   (illegal_character in lexer.c). The error then goes to the nearest catcher:
 *   - the statement list of a routine body (08004628): skips to the next end of statement
 *     or ENDROUTINE and goes on there;
 *   - a statement list inside IF, CASE, FOR, DO, ON (08004892): ends quietly, nothing
 *     skipped; the construct then sees the end of statement that was read last (eos_back)
 *     and carries on with its own checks;
 *   - a declaration, a whole routine too (080063DC): skips to the next end of statement
 *     and passes the error on;
 *   - the statement list of the module (08004628 again): in parse state 1 or 2 (the
 *     module head and its declarations) it goes on at once; in state 3 or 4 it skips as
 *     the body list does.
 *   A malformed token met while a catcher skips is a new error: that catcher is given up
 *   and the error goes to the next one out. When it goes past the module's catcher, the
 *   real compiler leaves the COMPILE command and reads no more of the source
 *   (leave_compile).
 * Limit: only the error of a malformed token is handled so. Every other message of the
 *   real compiler raises an error to the same catchers too (BUGS.md B2); ours still gives
 *   up the statement after those (skip_statement).
 */

/* The skip of a catcher: symbols are read to the next end of statement, and with
 * `at_endroutine` to an ENDROUTINE. That symbol is put back (left for the caller): the
 * statement list goes on there, and a catcher further out that skips next stops at it at
 * once. Returns the malformed token met on the way - it is gone past: a new error while
 * the catcher skipped - or NULL. */
static const planc_token *catcher_skip(parser *p, int at_endroutine)
{
    for (;;)
    {
        const planc_token *t = tk(p);
        if (t->kind == PLANC_TOK_EOF)
        {
            return NULL;
        }
        if (t->kind == PLANC_TOK_ERROR)
        {
            next(p);
            return t;
        }
        if (t->kind == PLANC_TOK_EOS)
        {
            return NULL;
        }
        if (at_endroutine && t->kind == PLANC_TOK_KEYWORD && t->sub == (int)PLANC_KW_ENDROUTINE)
        {
            return NULL;
        }
        next(p);
    }
}

/* An error went past the module's catcher at the malformed token `t`: PLANC-500 G leaves
 * the COMPILE command there and reads commands from the terminal - no more message, no
 * summary line (probes LEX48, LEX65, LEX66: the fourth error in a row in a routine body;
 * at module level it does not happen, LEX71). Going quiet looks like a fault of that
 * compiler, not a rule of the language. The owner decided on 2026-10-12 that the COMPILER
 * gives up the same way and the tools do not (PLAN.md "Decided by Ronny" item 2): with
 * planc_options.max_chained_illegal_characters 0 (the linter, the language server) nothing
 * happens here and the module's catcher goes on.
 * Must stay in step with order_diagnostics in support.c: this only notes the place (quiet,
 * quiet_ndiags, quiet_file, quiet_offset in fe_internal.h); the messages are taken out
 * there. Not built: after it has gone quiet the real compiler still prints ILLEGAL MODULE
 * TERMINATION when its next command arrives (in the oracle's compile.log, not a .diag). */
static void leave_compile(parser *p, const planc_token *t)
{
    planc_result *res = p->res;
    if (res->quiet || res->opt.max_chained_illegal_characters <= 0)
    {
        return;
    }
    res->quiet = 1;
    res->quiet_ndiags = res->ndiags;
    res->quiet_file = t->file;
    res->quiet_offset = t->offset;
}

/* The real compiler stops at `t` because of a fault of its own (a read it traps on): it prints
 * no more messages and no summary line. One message of ours says why, and then the compile
 * is left as leave_compile leaves it. Like leave_compile, the COMPILER only (owner decision
 * 2026-10-12, PLAN.md "Decided by Ronny" item 2): with max_chained_illegal_characters 0 (the
 * linter, the language server) nothing happens here and the reading goes on. Returns 1 when
 * the compile was left. Used by type_value_operand (probes FB22, FB23). */
static int stop_as_the_real_compiler(parser *p, const planc_token *t, const char *why)
{
    planc_result *res = p->res;
    if (res->quiet || res->opt.max_chained_illegal_characters <= 0)
    {
        return 0;
    }
    fe_diag(res, PLANC_SEV_ERROR, PLANC_D_NOT_SUPPORTED_YET, 0, t, why);
    res->quiet = 1;
    res->quiet_ndiags = res->ndiags;
    res->quiet_file = t->file;
    res->quiet_offset = t->offset;
    p->failed = 1;
    return 1;
}

/* A statement list inside a construct ended on the malformed token `t` (08004892): it puts
 * back the end of statement it had read last, and the construct reads that next. A message
 * about it carries the line of `t`: PLANC-500 G gives a message the number of the last line
 * READ (08007118), and that is the line of the bad token (probe LEX72: EXPECTS "ENDIF" ...
 * "END OF STATEMENT" on line 10, the line of "9B"). */
static void put_back_eos(parser *p, const planc_token *t)
{
    p->eos_back_tok = *t;
    p->eos_back_tok.kind = PLANC_TOK_EOS;
    p->eos_back_tok.sub = 0;
    p->eos_back_tok.length = 0;
    p->eos_back_tok.text = NULL;
    p->eos_back_tok.text_len = 0;
    p->eos_back = &p->eos_back_tok;
}

static int is_eos(parser *p);
static void own_error_here(parser *p, const planc_token *t, const char *text); /* directives.inc */
static void error_syntax(parser *p);
static fe_sym *lookup(parser *p, const char *name);
static void diag_at(parser *p, const planc_token *t, planc_severity sev, planc_diag_id id,
                    const char *text);

/* PLANC-100 F, after a scanner error in the first word of a line (read in
 * PLANC-100-F00.PROG; docs/measurements/k5-1-statement-end-2026-11-01.md):
 * - the scanner's error exit (ram:04b6) zeroes the line buffer cells 13a4/13a5: the rest of
 *   the bad line and its line end are gone (the lexer has dropped them already);
 * - the error comes back in the statement tail of the statement before (ram:1cd8) and goes
 *   to the body list's catcher (ram:1c3a); in state 3 or 4 it reads words up to the next end
 *   of statement or ENDROUTINE (ram:1c43-1c4c), puts that one back (ram:1c4d) and resumes in
 *   the tail at ram:1cd9;
 * - there the tail compares A with 2FH, but A holds what the put-back left in it, the
 *   address of a history node (ram:54b3; the nodes lie from data 1c43 on), never 2FH; so the
 *   tail puts back a SECOND time (ram:1cdd): the word before the stopper is read again.
 * So the last word skipped is a statement of its own (the stopper after it ends it): a
 * number or a name gives EXPRESSION DOES NOT STORE A VALUE, ")" ILLEGAL SYNTAX, a routine
 * name a call without "(", ENDIF or THEN MISPLACED STATEMENT while the state is still 3,
 * DO the start of a DO loop. When nothing is skipped (a blank line, ";", ENDROUTINE) the word
 * read again is the line end before the bad token: nothing happens.
 * Checked against the real results of tests/oracle100-fe FSZ*, FSY*, FSX*, FSW*.
 * A bad token behind an expression statement on the same line does not come here: the
 * expression reader's catcher (6254) skips to the end of the next line and the expression
 * statement's catcher (5b76) ends that statement normally for code 0
 * (parse_expression_statement; probes FSC01, FSC03-FSC06, FSC09, QP45, QP50-QP52). */
static void next_line_joins(parser *p, const planc_token *bad)
{
    size_t from = p->i; /* the first token after the bad one */
    size_t back;
    const planc_token *stop;
    if (p->eos_back)
    {
        return;
    }
    stop = catcher_skip(p, 1);
    if (stop != NULL)
    {
        /* A second malformed token while skipping: the skip goes on past it to the next end
         * of statement or ENDROUTINE and no word is read again. Measured only for two LINE
         * IS TOO LONG in a row, the second on the carried-over rest of the first line
         * (tests/oracle100-fe LLE301: "2 =: a" after them gives nothing; LLE450: "dd =: a"
         * gives nothing, no NOT PREVIOUSLY DECLARED; both end with the summary line).
         * LIMIT: the code of the real compiler for this was not read. */
        while (catcher_skip(p, 1) != NULL)
        {
        }
        return;
    }
    if (tk(p)->kind == PLANC_TOK_EOF)
    {
        return;
    }
    /* the word before the stopper, if the skip went past one */
    back = p->i;
    while (back > from)
    {
        back--;
        if (p->t[back].kind != PLANC_TOK_COMMENT)
        {
            break;
        }
    }
    if (back < from || back == p->i || p->t[back].kind == PLANC_TOK_COMMENT)
    {
        return;
    }
    (void)bad;
    p->i = back;
}

/* The catcher of a statement list met the malformed token at tk(p) (a statement starts
 * with it, or a statement stopped at it). It is gone past. In a routine body (08004628)
 * the catcher skips; when that meets another one, the error goes out (p->escape). In a
 * list inside a construct (08004892) the list ends. Returns 1 if the list ends. */
static int list_catches(parser *p, int is_body)
{
    const planc_token *bad = tk(p);
    const planc_token *before = NULL;
    if (!is_body && p->res->opt.target_machine == 100 && bad->sub == PLANC_D_TOO_MANY_NESTED)
    {
        /* PLANC-100 F, a macro call too deep as the first word of a statement in a list
         * inside a construct (macros.inc, expand_macro; BUGS.md B23). Read in
         * PLANC-100-F00.PROG and followed with an nd100x trace of QP77: the error leaves the
         * word reader through its error exits (no line cut) and lands in the list reader's
         * catcher 1CEB (list reader 1CE7, called by IF at 3F9A), which calls 54AF (1CEE):
         * the word history's cursor, data 1C41, is set to the node before it (54B2-54B4),
         * so the next read gives again the word read before the call, and the list ends.
         * IF then reads that word (3F9E) and its ENDIF check 54E8 (3FEE) meets it. The word
         * before is the line end when the call stands on a line of its own (QP75 in IF,
         * QP76 in DO: EXPECTS "ENDIF" ILLEGAL SYNTAX "END OF STATEMENT"), THEN in
         * "IF k = 0 THEN rr ENDIF" (QP77: EXPECTS "ENDIF" ILLEGAL SYNTAX "THEN", then the
         * statement tail 1CD5 gives ILLEGAL SYNTAX "THEN"). Ours puts that word back. */
        size_t b = p->i;
        while (b > 0 && p->t[b - 1].kind == PLANC_TOK_COMMENT)
        {
            b--;
        }
        if (b > 0 && !(p->t[b - 1].kind == PLANC_TOK_EOS && p->t[b - 1].sub == '\n'))
        {
            before = &p->t[b - 1];
        }
    }
    next(p);
    if (!is_body)
    {
        if (before != NULL)
        {
            p->eos_back_tok = *before;
            p->eos_back = &p->eos_back_tok;
            return 1;
        }
        put_back_eos(p, bad);
        return 1;
    }
    if (p->res->opt.target_machine == 100)
    {
        next_line_joins(p, bad);
        return 0;
    }
    if (catcher_skip(p, 1))
    {
        p->escape = 1;
        return 1;
    }
    return 0;
}

/* The condition of an IF or ELSIF stopped at a malformed token. The expression's catcher
 * (0800E41E) skips to a symbol of kind 18H to 2FH (the list is at stops_catcher) - puts it back and passes
 * the error on; the condition's catcher (0800D553) ends it quietly, and the IF goes on and
 * expects THEN (probe LEX31: EXPECTS "THEN" ILLEGAL SYNTAX "END OF STATEMENT" on the line
 * after the bad one). */
static void expression_catcher_skip(parser *p);
static int stops_catcher(const planc_token *t);

static void condition_catches(parser *p)
{
    if (tk(p)->kind != PLANC_TOK_ERROR)
    {
        return;
    }
    expression_catcher_skip(p);
    p->failed = 0;
}

/* The skip of the expression's catcher (0800E41E) from the malformed token at tk(p): the
 * token is gone past, then symbols to one of kind 18H to 2FH, which is left for the caller.
 *
 * The words of kind 18H to 2EH, from the real compiler's predeclared symbol table (the kind is
 * bits 0-6 of the word in front of each entry's name, data 08014700 on; read 2026-12-11):
 * THEN 18, ELSIF 19, ELSE 1A, ENDIF 1B, CASE 1C, INCASE 1D, ENDCASE 1E, FOR 1F, DO 20,
 * EXITFOR 21, EXITWHILE 22, ENDFOR 23, ENDDO 24, WHILE 25, GO 26, ASSERT 27, ON 28, ENDON 29,
 * MODULE 2A, ENDMODULE 2B, ENDRECORD 2C, ENDROUTINE 2D, and 2E for ASSERTFALSE, OVERFLOW,
 * POINTERERROR, RANGEERROR, ROUTINEERROR, STACKERROR. 2F is the end of statement. */
static int stops_catcher(const planc_token *t)
{
    if (t->kind != PLANC_TOK_KEYWORD)
    {
        return 0;
    }
    switch (t->sub)
    {
    case PLANC_KW_THEN:
    case PLANC_KW_ELSIF:
    case PLANC_KW_ELSE:
    case PLANC_KW_ENDIF:
    case PLANC_KW_CASE:
    case PLANC_KW_INCASE:
    case PLANC_KW_ENDCASE:
    case PLANC_KW_FOR:
    case PLANC_KW_DO:
    case PLANC_KW_EXITFOR:
    case PLANC_KW_EXITWHILE:
    case PLANC_KW_ENDFOR:
    case PLANC_KW_ENDDO:
    case PLANC_KW_WHILE:
    case PLANC_KW_GO:
    case PLANC_KW_ASSERT:
    case PLANC_KW_ON:
    case PLANC_KW_ENDON:
    case PLANC_KW_MODULE:
    case PLANC_KW_ENDMODULE:
    case PLANC_KW_ENDRECORD:
    case PLANC_KW_ENDROUTINE:
    case PLANC_KW_ASSERTFALSE:
    case PLANC_KW_OVERFLOW:
    case PLANC_KW_POINTERERROR:
    case PLANC_KW_RANGEERROR:
    case PLANC_KW_ROUTINEERROR:
    case PLANC_KW_STACKERROR:
        return 1;
    default:
        return 0;
    }
}

static void expression_catcher_skip(parser *p)
{
    next(p);
    for (;;)
    {
        const planc_token *t = tk(p);
        if (t->kind == PLANC_TOK_EOF || t->kind == PLANC_TOK_EOS)
        {
            break;
        }
        if (stops_catcher(t))
        {
            break;
        }
        next(p); /* a malformed token met here ends this catcher too */
    }
}

/* The skip of 0800E41E when the error was raised at the word at tk(p) itself (0800F104): the
 * word goes, then symbols to one of kind 18H to 2FH, which is left for the next statement. */
static void expression_catcher_skip_word(parser *p)
{
    if (tk(p)->kind != PLANC_TOK_EOS && tk(p)->kind != PLANC_TOK_EOF)
    {
        expression_catcher_skip(p);
    }
    p->failed = 0;
}

static int routine_left(const parser *p)
{
    return p->shadow_state == FE_STATE_ROUTINE || p->shadow_state == FE_STATE_STATEMENTS;
}

/* The catcher of the module's statement list (08004628): in parse state 1 or 2 (the module
 * head and its declarations) it goes on at once, nothing skipped (probe LEX71); after a
 * routine was left by an error (state 3 or 4 of the order check) it skips as the body's catcher
 * does, and a malformed token met then takes the error past it: the compile is left. */
static void module_catches(parser *p)
{
    const planc_token *bad;
    if (!routine_left(p))
    {
        return;
    }
    bad = catcher_skip(p, 1);
    if (bad)
    {
        leave_compile(p, bad);
    }
}

static int is_kw(parser *p, planc_keyword kw)
{
    return tk(p)->kind == PLANC_TOK_KEYWORD && tk(p)->sub == (int)kw;
}

static int is_op(parser *p, planc_op op)
{
    return tk(p)->kind == PLANC_TOK_OP && tk(p)->sub == (int)op;
}

static int is_punct(parser *p, int c)
{
    return tk(p)->kind == PLANC_TOK_PUNCT && tk(p)->sub == c;
}

static int is_eos(parser *p)
{
    return tk(p)->kind == PLANC_TOK_EOS || tk(p)->kind == PLANC_TOK_EOF;
}

static int accept_kw(parser *p, planc_keyword kw)
{
    if (!is_kw(p, kw))
    {
        return 0;
    }
    next(p);
    return 1;
}

/* INLINE, STANDARD, REFERENCE, SPECIAL, SYSTEM and COMMON are not reserved in the real
 * compiler: a program may name a data-element so and gets no message (probes KW01, KW02,
 * KW21, KW27, KW29, KW30, DCL30). They are ordinary names that mean something only in
 * their one place, so they are matched by spelling there. */
static int accept_word(parser *p, const char *word)
{
    if (tk(p)->kind != PLANC_TOK_IDENT || strcmp(tk(p)->text, word) != 0)
    {
        return 0;
    }
    next(p);
    return 1;
}

/* May this token be the name in a declaration? A name, or one of the predeclared words:
 * the real compiler lets a program declare its own IF, REAL or TYPE and answers only with
 * the warning IDENTIFIER ALREADY SPECIFIED/DECLARED (probes DCL31, KW03-KW39). What the
 * word means in the lines after that is not measured; here it keeps its built-in meaning.
 *
 * One fault of the real compiler is NOT copied here
 * (docs/measurements/preprocessor-keywords-2026-10-11.md; docs/tutorial/new-findings.md
 * A.6; docs/real-compiler-faults.md section 4): declaring NIL, TRUE, OVERFLOW,
 * POINTERERROR, RANGEERROR, ROUTINEERROR, STACKERROR or INTEGER1 makes PLANC-500 G never
 * finish after the warning (probes KW07, KW09, KW12, KW16, KW25, KW28, KW32, DCL31). Ours
 * gives the warning and goes on. An ARRAY named by a predeclared word with a start value
 * (MISPLACED STATEMENT "" after the warning, program ch12/T1211) IS copied since
 * 2026-10-14: parse_declaration, BUGS.md T14. */
/* The symbol kind of a name the program has not declared itself and that is a predeclared word
 * of the real compiler (TYPEOF, and USING, ENDUSING in version G): the kind byte of its entry
 * (stmt.c, fe_predeclared_kind). 0 for every other token. */
static int predeclared_kind(parser *p, const planc_token *t)
{
    if (t->kind != PLANC_TOK_IDENT || lookup(p, t->text))
    {
        return 0;
    }
    return fe_predeclared_kind(t->text, p->res->opt.target_machine);
}

static int name_token(parser *p, const planc_token *t)
{
    int k = t->kind == PLANC_TOK_IDENT
                ? fe_predeclared_kind(t->text, p->res->opt.target_machine)
                : 0;
    if (t->kind == PLANC_TOK_IDENT && strcmp(t->text, "PACK") != 0 && k != FE_KIND_USING &&
        k != FE_KIND_ENDUSING)
    {
        return 1;
    }
    /* PACK, USING and ENDUSING are predeclared in version G too (probes KW37-KW39) */
    if (t->kind == PLANC_TOK_KEYWORD || t->kind == PLANC_TOK_IDENT)
    {
        char buf[120];
        char key[PLANC_IDENT_SIGNIFICANT + 1];
        size_t n = strlen(t->text);
        if (n > PLANC_IDENT_SIGNIFICANT)
        {
            n = PLANC_IDENT_SIGNIFICANT;
        }
        memcpy(key, t->text, n);
        key[n] = 0;
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 0, key, NULL);
        fe_diag(p->res, PLANC_SEV_WARNING, PLANC_D_ALREADY_DECLARED, 1, t, buf);
        p->res->diags[p->res->ndiags - 1].routine = p->res->routine;
        return 1;
    }
    return 0;
}

static int accept_op(parser *p, planc_op op)
{
    if (!is_op(p, op))
    {
        return 0;
    }
    next(p);
    return 1;
}

static int accept_punct(parser *p, int c)
{
    if (!is_punct(p, c))
    {
        return 0;
    }
    next(p);
    return 1;
}

/* ---- diagnostics ------------------------------------------------------------------- */

/* How the real compiler names a token in a message: the text as written (upper-cased for
 * names), or END OF STATEMENT (probes LEX32, DCL25). A number has no name: the message
 * shows two quotes with nothing between them (probes MAC04 and MAC19, MISPLACED STATEMENT
 * "" for a statement that starts with 5 or 2; probe MAC20, ILLEGAL SYNTAX "" for a 2). */
static const char *tok_name(const planc_token *t)
{
    if (t->kind == PLANC_TOK_EOS || t->kind == PLANC_TOK_EOF)
    {
        return "END OF STATEMENT";
    }
    if (t->kind == PLANC_TOK_INT || t->kind == PLANC_TOK_REAL ||
        (t->kind == PLANC_TOK_DIRECTIVE && t->sub == PLANC_CMD_TARGET_MACHINE))
    {
        /* $TARGET-MACHINE is a number to the real compiler: MISPLACED STATEMENT "" for a
         * statement that starts with it (probe pre/QG10). A real number has no name either:
         * MISPLACED STATEMENT "" for the "1.5)" a declaration at the outer level leaves
         * (probe dcl/K4P98 line 9, PLANC-500 G) */
        return "";
    }
    if (t->kind == PLANC_TOK_PUNCT)
    {
        static char one[2];
        one[0] = (char)t->sub;
        one[1] = 0;
        return one;
    }
    /* A name or a reserved word is shown in its first ten characters, as the real compiler
     * keeps it (it copies ten characters of a name, lexer.c find_keyword). Measured the same
     * on PLANC-100 F and PLANC-500 G for names of 9, 10, 11, 16 and 40 characters in NOT
     * PREVIOUSLY DECLARED, ILLEGAL SYNTAX, IDENTIFIER ALREADY SPECIFIED/DECLARED, ILLEGAL
     * DATA TYPE and ILLEGAL OPERAND FOR STORE OPERATOR (probes tests/oracle100-fe NMA1 to
     * NMA6, LLA300, LLB255; tests/oracle/dcl NMA1 to NMA6, the same .diag). A few buffers in turn, so two
     * names in one message do not share one. */
    if ((t->kind == PLANC_TOK_IDENT || t->kind == PLANC_TOK_KEYWORD) && t->text &&
        strlen(t->text) > PLANC_IDENT_SIGNIFICANT)
    {
        static char cut[4][PLANC_IDENT_SIGNIFICANT + 1];
        static unsigned next_cut;
        char *b = cut[next_cut++ % 4];
        memcpy(b, t->text, PLANC_IDENT_SIGNIFICANT);
        b[PLANC_IDENT_SIGNIFICANT] = 0;
        return b;
    }
    return t->text ? t->text : "";
}

static void diag_at(parser *p, const planc_token *t, planc_severity sev, planc_diag_id id,
                    const char *text)
{
    fe_diag(p->res, sev, id, 1, t, text);
    p->res->diags[p->res->ndiags - 1].routine = p->res->routine;
    if (sev == PLANC_SEV_ERROR && p->shadow.record)
    {
        /* PLANC-500 G prints every error through 0800500A, and at its end (080050AA) adds the
         * warning "- IN RECORD SPECIFICATION" (descriptor 08009824, through the warning
         * printer 080050C9) while the record flag 08008E44 is set. Warnings (080050C9) get
         * none. The flag is set by the record body (08008767) and put back only when the body
         * ends normally (080087F0); probes tests/oracle/dcl ROL01, ROL03, TYN06, K4P72,
         * K4P75, K4P78. */
        fe_diag(p->res, PLANC_SEV_WARNING, PLANC_D_RECORD_SPEC, 1, t,
                planc_message_text(PLANC_D_RECORD_SPEC));
        p->res->diags[p->res->ndiags - 1].routine = p->res->routine;
    }
}

/* The table's text of `id` with `word` put in for its <...> (messages.c, plan C16), for the
 * places that name a fixed word: ILLEGAL SYNTAX "," . The text is in one of eight buffers used
 * in turn; fe_diag copies it. */
static const char *msg_word(planc_diag_id id, const char *word)
{
    static char ring[8][200];
    static unsigned turn;
    char *b = ring[turn++ & 7u];
    planc_message_put(id, b, sizeof ring[0], 0, word, NULL);
    return b;
}

/* EXPRESSION DOES NOT STORE A VALUE for a statement that starts at `at`. When the statement
 * is a bare $DATE the message stands one line LATER: reading the $ command takes the end of
 * its line, so the compiler's line counter is already on the next line when the statement
 * ends (probes tests/oracle/pre/DT02, DT03, DT05, DT06 and tests/oracle100-fe DT05, DT08,
 * DT09: the warning is on the line behind the $DATE, with a blank line or a comment between
 * as well). A string in quotes stays on its own line (pre/DT04, oracle100-fe DT06). */
static void diag_no_store(parser *p, const planc_token *at)
{
    planc_token moved;
    if (at->kind == PLANC_TOK_STRING && at->sub == PLANC_CMD_DATE)
    {
        moved = *at;
        moved.line++;
        moved.global_line++;
        at = &moved;
    }
    diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_NO_STORE, planc_message_text(PLANC_D_NO_STORE));
}

/* The call of an operator word (ABS, MOD, SHIFT, AND, OR, XOR, NOT, IN): in PLANC-500 G these
 * are operator entries of kind 4 class B, the same as "+" (stmt.c, fe_word_operator), not
 * routines, and a statement that is only such a value gets the warning EXPRESSION DOES NOT
 * STORE A VALUE as "n + 5" does (0800D33C, site 0800D45C or 0800D4D0,
 * docs/measurements/k5-1-statement-end-2026-11-01.md 3.3; which of the two sites is taken
 * for them is not read). Probes dcl/K4P38-K4P48 in a routine, K4P53 refused at the outer
 * level of a module; PLANC-100 F the same. */
static int operator_word_call(const fe_node *e)
{
    return e->kind == N_CALL && e->sym && e->sym->std && e->sym->kind == SY_ROUTINE &&
           fe_word_operator(e->sym->key) != 0;
}

/* A statement that is only a call of a standard word: what PLANC-500 G's expression
 * statement 0800D33C sees in the node the expression reader returns (08008F44, a node of
 * kind 4 unwrapped to its +0EH). The entry of the node is at +6. When its class (bits 28-31
 * of entry+4) is not 0BH, the operator class, the statement gets EXPRESSION DOES NOT STORE A
 * VALUE at 0800D451-0800D467 (descriptor 0800A424). With class 0BH only a node of kind 1
 * (bits 24-27 of node+4, 0800D47A-0800D481) goes on to the list of operation codes at
 * 0800D496; any other kind gives nothing. Read in instruction traces of the probes:
 *   ADDR(q)        node kind 6, entry ADDR (class 0BH): nothing (dcl/K4P257, K4P268 ADDR(stack))
 *   IND(ip)        node kind 7, entry ip itself (class 8): the warning (K4P260, K4P264 IND(rp))
 *   IND(ADDR(q))   node kind 7, entry ADDR (class 0BH): nothing (K4P262)
 *   SIZE(q)        node kind 0, a constant (entry class 4): the warning (K4P263; BIT_SIZE K4P267
 *                  and BIT_POSITION K4P269 give the same message, their nodes not traced)
 *   IND(rr.p), IND(pa(1))  the warning (K4P270, K4P271; measured, nodes not traced)
 * So IND takes over the entry of its operand. PLANC-100 F gives the same on every probe.
 * Returns 1 when the statement gets the warning, 0 when it does not (or another rule
 * decides), -1 when the case is refused (not measured). */
static int std_call_statement_value(parser *p, const fe_node *e)
{
    const char *key = e->sym->key;
    if (strcmp(key, "SIZE") == 0 || strcmp(key, "BIT_SIZE") == 0)
    {
        return 1;
    }
    if (strcmp(key, "IND") == 0 && e->nkids == 1 && e->kids[0])
    {
        const fe_node *x = e->kids[0];
        if ((x->kind == N_NAME && x->sym && x->sym->kind == SY_VAR) || x->kind == N_FIELD ||
            x->kind == N_INDEX)
        {
            /* the entry is a data-element: class not 0BH. A record component (IND(rr.p),
             * dcl/K4P270) and an array element (IND(pa(1)), K4P271) warn as the plain name
             * does; measured on G and F, their nodes not traced. */
            return 1;
        }
        if (x->kind == N_CALL && x->sym && x->sym->std && strcmp(x->sym->key, "ADDR") == 0)
        {
            return 0; /* the entry is ADDR's, class 0BH, node kind 7: nothing */
        }
        fe_refuse(p->res, &p->t[e->tok],
                  "IND of an operand other than a data-element or ADDR as a statement "
                  "(PLANC-500 G 0800D451, the entry of the operand's node decides): not measured");
        p->failed = 1;
        return -1;
    }
    if (strcmp(key, "BIT_POSITI") == 0) /* keys are cut to ten characters */
    {
        /* BIT_POSITION(rr.b) gives the warning as SIZE does (dcl/K4P269, G and F; its node is
         * not traced). BIT_POSITION(q) of a plain variable gets INVALID PARAMETER LIST
         * "BIT_POSITI" from its reader before this (K4P273, G and F). */
        return 1;
    }
    return 0;
}

/* One error per statement: after the first, the rest of the statement is skipped, so
 * further complaints about it would only be noise from our own recovery.
 *
 * This is a limit of ours, not what the real compiler does (BUGS.md B2, open): after the
 * first error PLANC-500 G often reads on and reports more (ILLEGAL DATA TYPE "GO", a
 * second EXPECTS ")"), and in some places fewer. What is right today is whether the
 * program is in error and the line of the first error; the probes whose later messages
 * differ are named in tests/oracle/TEXT-OPEN. The exceptions that are built are the
 * callers that clear p->failed on purpose (error_expects, missing_end, check_condition,
 * the CASE that is given up, `resume` after CONSTANT and TYPE); each says which probe
 * showed that the real compiler goes on there. Do not add another "go on" without a
 * probe: how the real compiler recovers has to be read from its parser
 * (nd500/planc-500-g00.asm), more probes alone have not settled it. */
static void error_text(parser *p, const planc_token *t, planc_diag_id id, const char *text)
{
    if (p->failed)
    {
        return;
    }
    p->failed = 1;
    diag_at(p, t, PLANC_SEV_ERROR, id, text);
}

/* An error that is given however often it is asked for, without ending the statement. */
static void error_text_at_force(parser *p, const planc_token *t, planc_diag_id id, const char *text)
{
    diag_at(p, t, PLANC_SEV_ERROR, id, text);
}

static void error_syntax(parser *p)
{
    char buf[160];
    /* A malformed token already has its ILLEGAL CHARACTER from the lexer; the real compiler
     * says nothing more about it (probes LEX21, LEX33, LEX55-LEX57). The statement is
     * still given up. */
    if (tk(p)->kind == PLANC_TOK_ERROR)
    {
        p->failed = 1;
        return;
    }
    planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 100, tok_name(tk(p)), NULL);
    error_text(p, tk(p), PLANC_D_ILLEGAL_SYNTAX, buf);
}

/* EXPECTS "<what>" ILLEGAL SYNTAX "<found>", from the table (messages.c, plan C16). Each word
 * is cut to 100 characters; `what` is always a keyword, an operator or a punctuation mark. */
static void expects_text(char *buf, size_t n, const char *what, const char *found)
{
    /* The expected word goes into a fixed place of the message: PLANC-500 G's 0800C67E
     * copies the symbol's text from byte 9 on (0800C6EE-0800C70B) and puts the closing
     * quote at byte 17 (0800C711), so no more than 8 characters of it are printed:
     * EXPECTS "ENDRECOR" (probes dcl/K4P72, K4P86-K4P90 on G; K4P86-K4P88 the same on
     * PLANC-100 F). */
    char word[9];
    snprintf(word, sizeof word, "%s", what);
    planc_message_put(PLANC_D_EXPECTS, buf, n, 100, word, found);
}

static void error_expects(parser *p, const char *what)
{
    char buf[200];
    expects_text(buf, sizeof buf, what, tok_name(tk(p)));
    /* The real compiler reports the missing word and carries on as if it had been there:
     * "1 =: a (( 2" gives EXPECTS ")" twice, once for each open bracket (probe LEX54). So
     * this message does not end the parsing of the statement. */
    if (!p->failed)
    {
        diag_at(p, tk(p), PLANC_SEV_ERROR, PLANC_D_EXPECTS, buf);
    }
}

/* "<head> \"<token>\"": the head is the table's (messages.c, plan C16), so no text is written at
 * the places that make these messages. */
static void error_named(parser *p, const planc_token *t, planc_diag_id id)
{
    char buf[300];
    /* A string (or $DATE) that starts a refused statement is named "" like a number, on
     * both compilers (probes tests/oracle/pre/DT02, DT04; tests/oracle100-fe DT04, DT06). */
    planc_message_put(id, buf, sizeof buf, 100,
                      id == PLANC_D_MISPLACED && t->kind == PLANC_TOK_STRING ? "" : tok_name(t),
                      NULL);
    error_text(p, t, id, buf);
}

static void expect_punct(parser *p, int c)
{
    char s[2];
    if (accept_punct(p, c))
    {
        return;
    }
    s[0] = (char)c;
    s[1] = 0;
    error_expects(p, s);
}

static void expect_op(parser *p, planc_op op)
{
    if (!accept_op(p, op))
    {
        error_expects(p, planc_op_name(op));
    }
}

static void expect_kw(parser *p, planc_keyword kw)
{
    if (!accept_kw(p, kw))
    {
        error_expects(p, planc_keyword_name(kw));
    }
}

/* Skips to the end of the statement and over it. This is all our recovery does after an
 * error; what the real compiler drops and what it keeps after a malformed token is not
 * understood (BUGS.md B1) and after other errors only partly (BUGS.md B2). */
static void skip_statement(parser *p)
{
    while (!is_eos(p))
    {
        next(p);
    }
    if (tk(p)->kind == PLANC_TOK_EOS)
    {
        next(p);
    }
}

/* ---- nodes, types, symbols --------------------------------------------------------- */

static fe_node *node(parser *p, node_kind kind)
{
    fe_node *n = fe_alloc(p->res, sizeof *n);
    memset(n, 0, sizeof *n);
    n->kind = kind;
    tk(p);
    n->tok = (uint32_t)p->i;
    return n;
}

static void add(parser *p, fe_node *parent, fe_node *kid)
{
    if (!kid)
    {
        return;
    }
    if (parent->nkids == parent->capkids)
    {
        uint32_t cap = parent->capkids ? parent->capkids * 2 : 4;
        fe_node **k = fe_alloc(p->res, cap * sizeof *k);
        if (parent->nkids)
        {
            memcpy(k, parent->kids, parent->nkids * sizeof *k);
        }
        parent->kids = k;
        parent->capkids = cap;
    }
    parent->kids[parent->nkids++] = kid;
}

static fe_type *new_type(parser *p, ty_kind kind)
{
    fe_type *t = fe_alloc(p->res, sizeof *t);
    memset(t, 0, sizeof *t);
    t->kind = kind;
    return t;
}

static fe_type *copy_type(parser *p, const fe_type *src)
{
    fe_type *t = fe_alloc(p->res, sizeof *t);
    *t = *src;
    return t;
}

/* Only the first ten characters of a name count (RM 3801; probe LEX06). */
static void make_key(char *key, const char *name)
{
    size_t n = strlen(name);
    if (n > PLANC_IDENT_SIGNIFICANT)
    {
        n = PLANC_IDENT_SIGNIFICANT;
    }
    memcpy(key, name, n);
    key[n] = 0;
}

static fe_sym *find_in(fe_sym *list, const char *name)
{
    char key[PLANC_IDENT_SIGNIFICANT + 1];
    make_key(key, name);
    for (; list; list = list->next)
    {
        if (strcmp(list->key, key) == 0)
        {
            return list;
        }
    }
    return NULL;
}

static void sym_bind(parser *p, const planc_token *t, const fe_sym *y, size_t export_id);

static fe_sym *lookup(parser *p, const char *name)
{
    scope *s;
    for (s = p->sc; s; s = s->up)
    {
        fe_sym *y = find_in(s->syms, name);
        if (y)
        {
            /* for the tools: the name the parser is at is bound to this symbol */
            if (name == p->t[p->i].text)
            {
                sym_bind(p, &p->t[p->i], y, 0);
            }
            return y;
        }
    }
    return NULL;
}

/* ---- symbols for the tools ---------------------------------------------------------
 *
 * The parser notes every declaration it reads (sym_record) and every name it binds to
 * a symbol (sym_bind). planc_symbol_get and planc_symbol_at (support.c) answer from the
 * two lists. Nothing in the compiler itself reads them. */

/* The end of the last token before the one the parser is at that is no statement end
 * and no comment, if it lies in `file`; else 0. */
static uint32_t prev_token_end(parser *p, uint16_t file)
{
    size_t j = p->i;
    while (j > 0)
    {
        const planc_token *t = &p->t[--j];
        if (t->kind == PLANC_TOK_EOS || t->kind == PLANC_TOK_COMMENT)
        {
            continue;
        }
        return t->file == file ? t->offset + t->length : 0;
    }
    return 0;
}

static void sym_bind(parser *p, const planc_token *t, const fe_sym *y, size_t export_id)
{
    planc_result *res = p->res;
    fe_bind *b;
    size_t i;
    /* the newest answer for a token holds: a name is looked up before it is declared */
    for (i = res->nbinds; i > 0 && res->nbinds - i < 8; i--)
    {
        if (res->binds[i - 1].file == t->file && res->binds[i - 1].offset == t->offset)
        {
            res->binds[i - 1].sym = y;
            res->binds[i - 1].export_id = export_id;
            return;
        }
    }
    if (res->nbinds == res->capbinds)
    {
        size_t cap = res->capbinds ? res->capbinds * 2 : 256;
        fe_bind *bigger = realloc(res->binds, cap * sizeof *bigger);
        if (!bigger)
        {
            return; /* the tools get fewer answers */
        }
        res->binds = bigger;
        res->capbinds = cap;
    }
    b = &res->binds[res->nbinds++];
    b->file = t->file;
    b->offset = t->offset;
    b->length = t->length;
    b->sym = y;
    b->export_id = export_id;
}

/* Notes a declaration: `name` is the token of the name, `y` its symbol (NULL for a
 * module). Returns its index, or -1. The declaration starts at the statement being read;
 * its end is set by sym_close_statement, or by the caller for something with a body. */
static int32_t sym_record(parser *p, const planc_token *name, planc_symbol_kind kind, fe_sym *y)
{
    planc_result *res = p->res;
    const planc_token *first = p->stmt ? p->stmt : name;
    fe_symrec *r;
    size_t n;

    if (res->nsymrecs == res->capsymrecs)
    {
        size_t cap = res->capsymrecs ? res->capsymrecs * 2 : 64;
        fe_symrec *bigger = realloc(res->symrecs, cap * sizeof *bigger);
        if (!bigger)
        {
            return -1;
        }
        res->symrecs = bigger;
        res->capsymrecs = cap;
    }
    r = &res->symrecs[res->nsymrecs];
    memset(r, 0, sizeof *r);
    r->sym = y;
    r->info.kind = kind;
    r->info.file = name->file;
    r->text_file = name->file;
    r->info.name_offset = name->offset;
    r->info.name_length = name->length;
    r->info.name_line = name->line;
    r->info.name_column = name->column;
    if (first->file != name->file)
    {
        first = name;
    }
    r->info.decl_offset = first->offset;
    r->info.decl_line = first->line;
    r->info.decl_column = first->column;
    r->info.parent = p->sym_parent;
    r->info.imported = p->importing > 0;
    r->info.from_macro = name->file < p->nfile_depth && p->file_depth[name->file] > 0;
    n = strlen(name->text);
    if (n > PLANC_IDENT_SIGNIFICANT)
    {
        n = PLANC_IDENT_SIGNIFICANT;
    }
    memcpy(r->key, name->text, n);
    r->key[n] = 0;
    if (kind == PLANC_SYM_PARAMETER || kind == PLANC_SYM_ENUM_VALUE)
    {
        r->info.decl_offset = name->offset; /* the name alone */
        r->info.decl_line = name->line;
        r->info.decl_column = name->column;
        r->info.decl_length = name->length;
        r->closed = 1;
    }
    if (y)
    {
        y->decl_id = (uint32_t)res->nsymrecs + 1u;
        sym_bind(p, name, y, 0);
    }
    return (int32_t)res->nsymrecs++;
}

static fe_symrec *sym_rec_of(parser *p, const fe_sym *y)
{
    return y && y->decl_id ? &p->res->symrecs[y->decl_id - 1] : NULL;
}

/* A statement is done: the declarations it made, from number `first` on, end where it
 * ends. Those that are closed already (a routine with its body, the statements inside
 * it) are left alone. */
static void sym_close_statement(parser *p, size_t first)
{
    planc_result *res = p->res;
    size_t i;
    for (i = first; i < res->nsymrecs; i++)
    {
        fe_symrec *r = &res->symrecs[i];
        uint32_t end;
        if (r->closed || r->block)
        {
            continue;
        }
        end = prev_token_end(p, r->info.file);
        r->info.decl_length = end > r->info.decl_offset ? end - r->info.decl_offset : 0;
        r->closed = 1;
    }
}

static fe_sym *new_sym(parser *p, const char *name, sy_kind kind, fe_type *type)
{
    fe_sym *y = fe_alloc(p->res, sizeof *y);
    memset(y, 0, sizeof *y);
    y->name = name;
    make_key(y->key, name);
    y->kind = kind;
    y->type = type;
    y->prio = 11;
    return y;
}

static int same_signature_in_scope(parser *p, const char *name, const fe_type *type);

/* The earlier declaration that a new name in the current scope meets, or NULL. In a record the
 * name is also entered as a component of the scope the record type stands in; *pmark is that
 * entry (or NULL), so that the caller can give it the declaration id. */
static fe_sym *declare_find_old(parser *p, const planc_token *t, fe_type *type, fe_sym **pmark)
{
    fe_sym *old;
    scope *home = p->sc;

    if (p->sc->kind == SC_RECORD)
    {
        old = find_in(p->sc->syms, t->text); /* twice in one record: probe DCL61 */
        if (!old && p->sc->rec_base && p->sc->rec_base->kind == TY_RECORD)
        {
            /* A variant component with the name of a component of its base record: WARNING
             * IDENTIFIER ALREADY SPECIFIED/DECLARED, one message (probe QG05 on PLANC-500
             * G). Which of the two a later "v.a" reaches is not measured. */
            old = find_in(p->sc->rec_base->fields, t->text);
        }
        while (home->kind == SC_RECORD && home->up)
        {
            home = home->up;
        }
        if (!old)
        {
            scope *save = p->sc;
            p->sc = home;
            old = lookup(p, t->text);
            p->sc = save;
            if (old && old->kind == SY_COMPONENT)
            {
                old = NULL;
            }
            else if (old && old->kind == SY_CONST && p->lay->machine == 100)
            {
                /* PLANC-100 F: a component named like a CONSTANT leaves the name the
                 * constant; declare_how drops the component (probes FDCL58, FDKQ01) */
            }
            else if (!old || old->kind != SY_TYPE)
            {
                /* the name alone now means "a component" (probe DCL58: it hides a
                 * data-element declared before it). A type keeps its meaning (probe
                 * DCL60: "v.t1" is then read as "v." and the type). */
                fe_sym *mark = new_sym(p, t->text, SY_COMPONENT, type);
                mark->next = home->syms;
                home->syms = mark;
                *pmark = mark;
            }
        }
    }
    else if (p->modules_open > 1)
    {
        /* Inside an inner module a declaration looks in the tables of its own module (the
         * module's and its routines') and in the predeclared names, not in the modules around
         * it: each module has its own table (08008E0C; the outer one is +1C). Measured: an
         * IMPORT (INTEGER : x) inside a module whose outer module imports x has no message
         * at the IMPORT (dcl/K4P209, K4P210), nor INTEGER : x inside a module whose outer
         * module declares x (K4P230, read on after MISPLACED STATEMENT
         * "MODULE"); both equal on PLANC-100 F. */
        scope *s;
        old = NULL;
        for (s = p->sc; s && !old; s = s->up)
        {
            old = find_in(s->syms, t->text);
            if (s->kind == SC_MODULE)
            {
                while (s->up)
                {
                    s = s->up;
                }
                if (!old && s->kind == SC_OUTER)
                {
                    old = find_in(s->syms, t->text);
                }
                break;
            }
        }
        if (old && t->text == p->t[p->i].text)
        {
            sym_bind(p, &p->t[p->i], old, 0);
        }
    }
    else
    {
        old = lookup(p, t->text);
    }
    return old;
}

/* What the tools call a declared name. */
static planc_symbol_kind declare_tool_kind(const parser *p, sy_kind kind, const fe_type *type,
                                           int formal)
{
    return kind == SY_CONST     ? PLANC_SYM_CONSTANT
           : kind == SY_TYPE    ? PLANC_SYM_TYPE
           : kind == SY_LABEL   ? PLANC_SYM_LABEL
           : kind == SY_ENUMLIT ? PLANC_SYM_ENUM_VALUE
           : kind == SY_ROUTINE
               ? (type && (type->mods & MOD_MAIN) ? PLANC_SYM_PROGRAM : PLANC_SYM_ROUTINE)
           : formal                   ? PLANC_SYM_PARAMETER
           : p->sc->kind == SC_RECORD ? PLANC_SYM_FIELD
                                      : PLANC_SYM_DATA;
}

/* The new name meets an earlier one (old) that is not a pending forward declaration. Gives the
 * error or the warning of the real compiler. Returns 1 when the name is not declared. */
static int declare_clash(parser *p, const planc_token *t, sy_kind kind, const fe_type *type,
                         const fe_sym *old, int formal)
{
    if (old && kind == SY_ROUTINE && old->kind == SY_ROUTINE && type &&
        same_signature_in_scope(p, old->key, type))
    {
        /* Two routines of one name are a family only when they differ in the type of the
         * in-value or of the parameters (R-014, RM 7732). The same types: the ERROR
         * IDENTIFIER ALREADY SPECIFIED/DECLARED, and the routine is not declared (probe
         * tests/oracle/dcl MS04 on PLANC-500 G, two "ROUTINE VOID,VOID : p"; BUGS.md B8
         * row 25). Until 2026-10-14 ours took both. */
        char buf[120];
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 0, old->key, NULL);
        p->failed = 0;
        error_text(p, t, PLANC_D_ALREADY_DECLARED, buf);
        return 1;
    }
    if (old && !(kind == SY_ROUTINE && old->kind == SY_ROUTINE))
    {
        char buf[120];
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 0, old->key, NULL);
        if (formal || kind == SY_CONST || kind == SY_TYPE || kind == SY_ROUTINE)
        {
            p->failed = 0;
            error_text(p, t, PLANC_D_ALREADY_DECLARED, buf);
            return 1;
        }
        /* A predeclared word declared a second time ("TYPEOF INTEGER : a" then "TYPEOF
         * (INTEGER) : b", both read on as declarations of INTEGER): one warning, the one
         * name_token gave (probe dcl/K4P82 line 6 on PLANC-500 G and PLANC-100 F) */
        if (!p->name_warned)
        {
            diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_ALREADY_DECLARED, buf);
        }
    }
    return 0;
}

/* Declares a name in the current scope. A second declaration of the same name is a
 * warning in the real compiler, not an error (probes LEX06, LEX58, DCL11). A name that
 * was predeclared with '?' is completed without a message (probe DCL10). Several routines
 * may share a name (a "family", R-014); that is not reported here. */
static int same_signature_in_scope(parser *p, const char *name, const fe_type *type);
static int predeclared_same_type(const target_layout *L, const fe_type *a, const fe_type *b);

/* Does a type hold a BOOLEAN or an enumeration anywhere (element, component, pointed-to
 * type, in-value, out-value, parameter)? Deeper than `depth` counts as yes. */
static int type_has_bool_or_enum(const fe_type *t, int depth)
{
    const fe_sym *f;
    int i;
    if (!t)
    {
        return 0;
    }
    if (depth <= 0 || t->kind == TY_BOOLEAN || t->kind == TY_ENUM)
    {
        return 1;
    }
    if (type_has_bool_or_enum(t->base, depth - 1) || type_has_bool_or_enum(t->in, depth - 1) ||
        type_has_bool_or_enum(t->out, depth - 1))
    {
        return 1;
    }
    for (f = t->fields; f; f = f->next)
    {
        if (type_has_bool_or_enum(f->type, depth - 1))
        {
            return 1;
        }
    }
    for (i = 0; t->params && i < t->nparams; i++)
    {
        if (type_has_bool_or_enum(t->params[i], depth - 1))
        {
            return 1;
        }
    }
    return 0;
}

static fe_sym *declare_how(parser *p, const planc_token *t, sy_kind kind, fe_type *type, int formal)
{
    fe_sym *old;
    fe_sym *y;
    fe_sym *mark = NULL;
    planc_symbol_kind sk;

    /* $OPTION BOOLEAN2-ENUMERATION2 on the ND-500 (directives.inc, option_command): the one
     * measured shape is a BOOLEAN data-element of the outer module (PLANC-500 G, probe
     * tests/oracle/exp QF27: 2 bytes, SIZE 2). Any other BOOLEAN or enumeration - in a
     * routine, a parameter, an array, a record, a pointer, a routine type, an enumeration
     * type or its values - is not measured under the option and is refused by name. */
    if (p->res->bool2 && (kind == SY_ENUMLIT || type_has_bool_or_enum(type, 8)) &&
        !(kind == SY_VAR && !formal && type && type->kind == TY_BOOLEAN &&
          p->sc->kind == SC_MODULE && p->modules_open == 1))
    {
        fe_refuse(p->res, t,
                  "a BOOLEAN or enumeration under $OPTION BOOLEAN2-ENUMERATION2 other than a "
                  "BOOLEAN data-element of the module (not measured)");
    }

    /* A name is looked for in every scope around the declaration, not only in its own:
     * PLANC-500 G has no hiding of an outer name by an inner one (RM 8593: a routine "may
     * not have an identifier name which is identical to an identifier whose scope includes
     * this routine"). Measured (docs/measurements/types-2026-10-12.md section 1):
     *   a data-element or a label          warning, and the new meaning holds
     *                                      (probes DCL11, DCL45, DCL63; a predeclared word:
     *                                      LEX58, DCL31)
     *   a formal parameter                 error, and the name keeps its old meaning
     *                                      (probes DCL46, DCL62)
     *   a CONSTANT, a TYPE, a routine      error, nothing is declared (probes DCL42,
     *                                      DCL47, DCL62)
     * The components of a record are names of the scope the record type stands in. A
     * component may have the name of a component of another record without a message
     * (probe DCL35); with any other name that is taken it is warned about (probes DCL58,
     * DCL60, DCL61). */
    old = declare_find_old(p, t, type, &mark);
    /* what the tools call it */
    sk = declare_tool_kind(p, kind, type, formal);
    if (old && old->pending == 3 && kind != SY_TYPE)
        /* The name was written as the target of a pointer and is now declared as
         * something that is no type: the real compiler warns IDENTIFIER ALREADY
         * SPECIFIED/DECLARED and still says at the end that the type never came (probe
         * FWD06: "xraddr POINTER : pp" then "INTEGER : xraddr"). So this is a taken name
         * like any other, handled below, and the pending type stays in its scope. */
        ;
    else if (old && old->pending)
    {
        /* pending == 3 with a TYPE: the pointers made so far point at old->type, so
         * that object is kept and parse_typedef fills it in (probes TYN07, FWD07) */
        if (old->pending == 1 && old->kind == SY_VAR && kind == SY_VAR &&
            !predeclared_same_type(p->lay, old->type, type))
        {
            /* A data-element predeclared with ? and declared with another type: WARNING
             * IDENTIFIER ALREADY SPECIFIED/DECLARED at the name of the declaration, and the
             * new type holds (PLANC-500 G 080065FC-08006643: the old entry's type is compared
             * with the new one, the message is given with the name, then the new type is
             * stored). Probes QD40 (INTEGER then INTEGER2), A4/B3/B5/B6/B7/B9 of the
             * 2026-12-11 round in predeclared_same_type. */
            char buf[120];
            planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 0, old->key, NULL);
            diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_ALREADY_DECLARED, buf);
        }
        if (old->pending != 3)
        {
            old->type = type;
        }
        old->pending = 0;
        old->kind = kind;
        sym_record(p, t, sk, old); /* the real declaration */
        return old;
    }
    if (declare_clash(p, t, kind, type, old, formal))
    {
        return NULL;
    }
    y = new_sym(p, t->text, kind, type);
    if (old && kind == SY_ROUTINE && old->kind == SY_ROUTINE)
    {
        y->family = old->family = 1; /* several routines, one name: R-014 */
    }
    if (old && old->std && old->keeps_meaning && kind == SY_VAR)
    {
        /* a standard word that keeps its meaning (A6): the data-element is read through, but
         * the name is not entered, so later uses see the standard entry */
        sym_record(p, t, sk, y);
        return y;
    }
    if (old && old->kind == SY_CONST && kind == SY_VAR && p->sc->kind == SC_RECORD &&
        p->lay->machine == 100)
    {
        /* PLANC-100 F: a record component named like a CONSTANT gets the warning above and
         * is not entered: the name keeps the constant's meaning ("k1 =: n" no message,
         * probes FDCL58, FDKQ01, FDKQ04), "v.k1" is IDENTIFIER USED IN DOT NOTATION IS NOT
         * A RECORD COMPONENT (FDKQ02), and the component takes no word in the record: with
         * "INTEGER : a1 / INTEGER : k1 / INTEGER : c1" the record is 2 words and c1 is at
         * word 1, where a record with k2 for k1 is 3 words and c1 at word 2 (the BRF of
         * probes FDKQ05 and FDKQ06). PLANC-500 G gives the same meaning on line 17 of DCL58
         * but never finishes that probe, so its layout is not measured and G is left as it
         * was. */
        sym_record(p, t, sk, y);
        return y;
    }
    if (old && old->kind == SY_TYPE && old->unknown_type && kind == SY_VAR)
    {
        /* A data-element named like a word that was read as an unknown type before
         * (unknown_type_statement): after the warning the later uses still find the
         * unknown type - "1 =: xs" is ILLEGAL OPERAND FOR STORE OPERATOR "XS" and "xs" as
         * an operand NOT PREVIOUSLY DECLARED "XS" (probe QK19 lines 2, 4, 7, 8, on PLANC-500
         * G and PLANC-100 F). Measured for this shape only; where in the real compiler the
         * new entry is dropped was not read. */
        sym_record(p, t, sk, y);
        return y;
    }
    y->next = p->sc->syms;
    p->sc->syms = y;
    sym_record(p, t, sk, y);
    if (mark)
    {
        mark->decl_id = y->decl_id; /* the name alone means the component */
    }
    return y;
}

static fe_sym *declare(parser *p, const planc_token *t, sy_kind kind, fe_type *type)
{
    return declare_how(p, t, kind, type, 0);
}

static void push_scope(parser *p)
{
    scope *s = fe_alloc(p->res, sizeof *s);
    s->up = p->sc;
    s->syms = NULL;
    s->kind = SC_OUTER;
    s->data_size = 0;
    s->data_seen = 0;
    s->rec_base = NULL;
    p->sc = s;
}

static void pop_scope(parser *p)
{
    p->sc = p->sc->up;
}

/* The names every program starts with: word operators and standard routines. They are
 * ordinary names in the outermost scope - a program may declare its own MOD or OUTPUT and
 * only gets a warning (probe LEX58). Strengths from the priority table RM 6119 ff. and the
 * standard-routine table RM 8888-8992 (R-086..R-118). `in` = takes an in-value; `nparams`
 * -1 = a parenthesised list of any length.
 *
 * The strengths are the measured ones of the table at the top of this file
 * (docs/measurements/expressions-2026-10-11.md): MOD at 11 is tighter than "*" (9) and
 * SHIFT at 8 is equal to "+"; both look wrong and are what PLANC-500 G does. The strengths of
 * the operator words OR, XOR, AND, NOT, IN, SHIFT, ABS and MOD are the field in their symbol
 * entries (see binary_strength); the other words here have no such entry read.
 *
 * A name is found by its first ten characters (make_key), so the code that asks for one
 * of these by name compares with the cut form: "MONITOR_CA" for MONITOR_CALL, here in
 * parse_prefix_call and in src/planc/fe/lower.c.
 *
 * USING and ENDUSING are not in this list although version G has them predeclared
 * (probes KW38, KW39), and neither is TYPEOF: their kinds come from the real symbol entries
 * (predeclared_kind, stmt.c fe_predeclared_kind) where they may stand.
 * The result of every routine here has the type `ty_any`, which no check looks at
 * (class_of gives C_UNKNOWN); check_std and the callers put a real type in where one was
 * measured. */
static void predeclare(parser *p)
{
    static const struct
    {
        const char *name;
        int in;
        int nparams;
        int prio;
        int type_param;
    } std[] = {{"OR", 1, 1, 2, 0},
               {"XOR", 1, 1, 2, 0},
               {"AND", 1, 1, 3, 0},
               {"NOT", 0, 1, 4, 0},
               {"IN", 1, 1, 5, 0},
               {"INSERT", 1, 1, 5, 0},
               {"APPEND", 1, 1, 5, 0},
               {"REMOVE", 1, 1, 5, 0},
               {"SHIFT", 1, 1, 8, 0},
               {"ABS", 0, 1, 11, 0},
               {"MOD", 1, 1, 11, 0},
               {"CONVERT", 1, 1, 11, 1},
               {"FORCE", 1, 1, 11, 1},
               {"ADDR", 0, 1, 14, 0},
               {"IND", 0, 1, 14, 0},
               {"INISTACK", 0, 1, 14, 0},
               {"SIZE", 0, 1, 11, 0},
               {"BIT_SIZE", 0, 1, 11, 0},
               {"BIT_POSITION", 0, 1, 11, 0},
               {"MININDEX", 0, -1, 11, 0},
               {"MAXINDEX", 0, -1, 11, 0},
               {"PRED", 0, 1, 11, 0},
               {"SUCC", 0, 1, 11, 0},
               {"DISPOSE", 0, 1, 11, 0},
               {"OUTPUT", 0, -1, 11, 0},
               {"INPUT", 0, -1, 11, 0},
               {"OPEN", 0, -1, 11, 0},
               {"CLOSE", 0, 1, 11, 0},
               {"MONITOR_CALL", 0, -1, 11, 0},
               {"BIT", 0, -1, 11, 0},
               {"FILESIZE", 0, 1, 11, 0},
               {"BLOCKSIZE", 1, 1, 11, 0},
               {"NEW", 0, 1, 11, 1}};
    /* The words that keep their meaning when the program declares a data-element of that name
     * (the warning IDENTIFIER ALREADY SPECIFIED/DECLARED is given and the data-element is not
     * entered): measured on PLANC-500 G and PLANC-100 F, which agree, with `1 =: w` and
     * `w + 1 =: n` for each word (STD01-STD12, STE01-STE48, STF01-STF36). The other words
     * measured become the program's variable. INISTACK keeps its meaning too: every use
     * after `INTEGER : inistack` gives what it gives when the word is not declared (probes
     * STI01-STI15, G and F alike). Why these 14 and not the rest is not known (the real
     * flag of the entry is not read). */
    static const char *const kept[] = {"SIZE",         "NEW",      "ADDR",     "IND",    "BIT_SIZE",
                                       "BIT_POSITION", "MININDEX", "MAXINDEX", "CONVERT", "FORCE",
                                       "INSERT",       "APPEND",   "REMOVE",   "INISTACK"};
    /* The standard words that give ILLEGAL OPERAND FOR STORE OPERATOR as the target of a store
     * (probes STG01-STG11, STH01-STH21, G and F alike). The other standard words give ILLEGAL
     * SYNTAX "END OF STATEMENT" (IND, ABS, ...) or EXPECTS "(" (OPEN, BIT, INPUT, OUTPUT),
     * which is what ours already says. */
    static const char *const nostore[] = {"SIZE",     "NEW",      "ADDR",     "MININDEX", "MAXINDEX",
                                          "CONVERT",  "FORCE",    "INSERT",   "APPEND",   "REMOVE",
                                          "BIT_SIZE", "BIT_POSITION", "INISTACK"};
    /* The standard routines whose every version has no out-value. Read in the predeclared
     * entries of PLANC-500 G (kind 04, class B): the word at +14H points at the routine type,
     * whose +18H is the out-type and +28H the in-type (VOID is the entry 08013BE0). OPEN
     * 08013910 -> 08012A94, CLOSE 08013940 -> 08012B28, DISPOSE 08013A60 -> 08011E50,
     * BLOCKSIZE 08013970 -> 08012B5A (in INTEGER): out-type VOID. The words with a version that
     * has a value are not here (BIT, FILESIZE: one version each way; OUTPUT, INPUT, MONITOR_CALL
     * INTEGER; PRED, SUCC ENUMERATION). As the source of a store such a routine is ILLEGAL DATA
     * TYPE "<word>", as a routine of the program with no out-value is (probes STL24 DISPOSE,
     * STL28 CLOSE, exp/QO08 OPEN on PLANC-500 G and PLANC-100 F). */
    static const char *const no_value[] = {"OPEN", "CLOSE", "DISPOSE", "BLOCKSIZE"};
    size_t k;
    size_t i;
    for (i = 0; i < sizeof std / sizeof std[0]; i++)
    {
        fe_type *t = new_type(p, TY_ROUTINE);
        fe_sym *y;
        t->in = std[i].in ? &p->ty_any : &p->ty_void;
        t->out = &p->ty_any;
        for (k = 0; k < sizeof no_value / sizeof no_value[0]; k++)
        {
            if (strcmp(no_value[k], std[i].name) == 0)
            {
                t->out = &p->ty_void;
            }
        }
        t->nparams = std[i].nparams;
        y = new_sym(p, std[i].name, SY_ROUTINE, t);
        y->prio = std[i].prio;
        y->std = 1;
        y->infix_type = std[i].type_param;
        for (k = 0; k < sizeof kept / sizeof kept[0]; k++)
        {
            if (strcmp(kept[k], std[i].name) == 0)
            {
                y->keeps_meaning = 1;
            }
        }
        for (k = 0; k < sizeof nostore / sizeof nostore[0]; k++)
        {
            if (strcmp(nostore[k], std[i].name) == 0)
            {
                y->store_operand = 1;
            }
        }
        y->next = p->sc->syms;
        p->sc->syms = y;
    }
}

/* ---- forward declarations ---------------------------------------------------------- */

static fe_node *parse_expr(parser *p, int min);
static fe_type *parse_type(parser *p);
static void type_value_operand(parser *p, const planc_token *t, fe_node *n);
static void syntax_and_go_on(parser *p);
static fe_node *parse_statements(parser *p);
static void shadow_begin(parser *p, const planc_token *t, int kind, int klass);
static int order_verdict(const parser *p, const planc_token *t);
static void shadow_end(parser *p);
static void export_outer_imports(parser *p, const planc_token *t);
static int export_named_here(parser *p, const planc_token *name, const fe_sym *y);
static void parse_declaration(parser *p, fe_node *parent, fe_type *type, int importing);
static int starts_declaration(parser *p);
static void separators(parser *p);
static void parse_constant(parser *p, fe_node *parent);
static int eval(const target_layout *L, fe_node *n, int32_t *v);
static void parse_decl_statement(parser *p, fe_node *parent);

#include "layout.inc"

static int binary_strength(int op);
static int member_value(const target_layout *L, fe_node *n, int32_t *v);

#include "types.inc"

/* A routine of this scope with the name `name` whose in-value and parameters have the
 * same types as `type`: then a routine of that type is no member of a family but the
 * same name declared twice (R-014; declare_how; probe tests/oracle/dcl MS04). The types
 * are compared as same_type compares them; a type that is not known counts as the same. */
static int same_signature_in_scope(parser *p, const char *name, const fe_type *type)
{
    const fe_sym *s;
    int i;
    if (type->kind != TY_ROUTINE)
    {
        return 0;
    }
    for (s = p->sc->syms; s; s = s->next)
    {
        const fe_type *o = s->type;
        if (s->kind != SY_ROUTINE || strcmp(s->key, name) != 0 || !o || o->kind != TY_ROUTINE)
        {
            continue;
        }
        if (!same_type(p->lay, o->in, type->in) || o->nparams != type->nparams)
        {
            continue;
        }
        for (i = 0; i < type->nparams; i++)
        {
            if (!same_type(p->lay, o->params[i], type->params[i]))
            {
                break;
            }
        }
        if (i == type->nparams)
        {
            return 1;
        }
    }
    return 0;
}

/* ---- types ------------------------------------------------------------------------- */

/* The member type of a set and the selector of a CASE must be "small": the real compiler
 * keeps one bit, or one word of a jump table, for every value from 0 up. Measured on
 * integer types (probes DCL37, DCL48, DCL51, DCL52, DCL55, DCL56): it takes a range that
 * starts at 0 or at 1 and ends at 255 or below - (0:255), (1:255), (1:20), (0:0), (1:1) -
 * and warns OUT OF RANGE for every other one: (0:256), (2:20), (5:5), (10:20), (-3:3),
 * INTEGER, INTEGER1, INTEGER2, INTEGER4. Why 1 is taken as a start and 2 is not is not
 * known. Returns 1 for an integer type the warning is given for; 0 for a type that is
 * taken, for a type that is no integer, and for a range whose bounds are not known. */
static int small_range_fails(const fe_type *t)
{
    if (!t || t->kind != TY_INTEGER)
    {
        return 0;
    }
    if (!t->has_range)
    {
        return 1;
    }
    if (!t->range_known)
    {
        return 0;
    }
    return !((t->lo == 0 || t->lo == 1) && t->hi <= 255);
}

/* The number a member of a set or a value of an INCASE list stands for: an integer known
 * at compile time, or the place of an enumeration literal in its type (0 for the first). */
static int member_value(const target_layout *L, fe_node *n, int32_t *v)
{
    if (n && n->kind == N_NAME && n->sym && n->sym->kind == SY_ENUMLIT && n->sym->type)
    {
        const fe_sym *f;
        int32_t at = 0;
        for (f = n->sym->type->fields; f; f = f->next, at++)
        {
            if (strcmp(f->key, n->sym->key) == 0)
            {
                *v = at;
                return 1;
            }
        }
        return 0;
    }
    return eval(L, n, v) == 1;
}

/* The members written in a list, `from` the first kid that is one: marks each in `seen`
 * (256 bits) and gives the warnings the real compiler gives for a member list (probes
 * DCL53, DCL56, DCL57, DCL59):
 *   SET MEMBER OVERLAP  once for every member that is written a second time - (1, 1, 1)
 *                       and (1:3, 2:3) give two - and once for every member below 0 or
 *                       above 255: (300), (-1), (256), (300, 301) gives two.
 * A member that the set's own range does not hold, but that is 255 or below, gets no
 * message: (41) for a set of (0:40). An implied range that runs backwards, (5:2), is
 * empty. `all`, when given, is the members of the lists before this one in the same CASE:
 * a member found there makes the function return 1 after all its warnings (the caller
 * gives INCASE CONTAINS INVALID VALUE); `limit` is the highest value the selector can
 * have, or -1. Members that are not known at compile time are passed over.
 *
 * The table of what was written and what the real compiler said is
 * docs/measurements/types-2026-10-12.md section 2. The 255 is the measured limit, the
 * same for every set and every selector whatever its own range. Not measured: an implied
 * range that lies partly outside 0 to 255; here it gets the warning once for every member
 * outside, as a list of single values does. */
static int check_members(parser *p, fe_node *list, uint32_t from, const planc_token *at,
                         uint8_t *all, int32_t limit)
{
    uint8_t seen[32];
    uint32_t i;
    int invalid = 0;

    memset(seen, 0, sizeof seen);
    for (i = from; i < list->nkids; i++)
    {
        fe_node *m = list->kids[i];
        int32_t lo;
        int32_t hi;
        int32_t v;
        if (!m)
        {
            continue;
        }
        if (m->kind == N_RANGE && m->nkids == 2)
        {
            if (!member_value(p->lay, m->kids[0], &lo) || !member_value(p->lay, m->kids[1], &hi))
            {
                continue;
            }
        }
        else if (member_value(p->lay, m, &lo))
        {
            hi = lo;
        }
        else
        {
            continue;
        }
        for (v = lo; v <= hi; v++)
        {
            if (v < 0 || v > 255 || (seen[v >> 3] & (1u << (v & 7))))
            {
                diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_SET_MEMBER_OVERLAP,
                        planc_message_text(PLANC_D_SET_MEMBER_OVERLAP));
            }
            else
            {
                seen[v >> 3] |= (uint8_t)(1u << (v & 7));
                if (all && ((all[v >> 3] & (1u << (v & 7))) || (limit >= 0 && v > limit)))
                {
                    invalid = 1;
                }
            }
            if (v == INT32_MAX)
            {
                break;
            }
        }
    }
    if (all)
    {
        for (i = 0; i < 32; i++)
        {
            all[i] |= seen[i];
        }
    }
    return invalid;
}

/* A set constant - a start value list or "type ( members )" - of the set type `set`. A
 * set type that got OUT OF RANGE where it was declared gets it once more for every
 * constant (probe DCL37, lines 4 and 9); only for the other set types are the members
 * looked at. */
static void check_set_constant(parser *p, const fe_type *set, fe_node *list, uint32_t from,
                               const planc_token *at)
{
    if (!set || set->kind != TY_SET || !list || p->failed)
    {
        return;
    }
    if (small_range_fails(set->base))
    {
        diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_OUT_OF_RANGE,
                planc_message_text(PLANC_D_OUT_OF_RANGE));
    }
    else
    {
        check_members(p, list, from, at, NULL, -1);
    }
}

static int starts_type(parser *p)
{
    const planc_token *t = tk(p);
    if (t->kind == PLANC_TOK_KEYWORD)
    {
        switch ((planc_keyword)t->sub)
        {
        case PLANC_KW_INTEGER:
        case PLANC_KW_INTEGER1:
        case PLANC_KW_INTEGER2:
        case PLANC_KW_INTEGER4:
        case PLANC_KW_REAL:
        case PLANC_KW_REAL8:
        case PLANC_KW_BOOLEAN:
        case PLANC_KW_LABEL:
        case PLANC_KW_VOID:
        case PLANC_KW_BYTE:
        case PLANC_KW_BYTES:
        case PLANC_KW_BITS:
        case PLANC_KW_ENUMERATION:
        case PLANC_KW_RECORD:
        case PLANC_KW_ROUTINE:
            return 1;
        default:
            return 0;
        }
    }
    if (t->kind == PLANC_TOK_IDENT)
    {
        fe_sym *y = lookup(p, t->text);
        if (y && y->kind == SY_TYPE)
        {
            return 1;
        }
        /* TYPEOF is a predeclared name too, used in the type position (D-15) */
        if (predeclared_kind(p, t) == FE_KIND_TYPEOF)
        {
            return 1;
        }
    }
    return 0;
}

/* The words PACKED, PACK, READ and WRITE behind RECORD. */
static void record_modifiers(parser *p, fe_type *t)
{
    for (;;)
    {
        if (accept_kw(p, PLANC_KW_PACKED))
        {
            t->packed = 1;
        }
        else if (tk(p)->kind == PLANC_TOK_IDENT && strcmp(tk(p)->text, "PACK") == 0)
        {
            /* the old spelling, still taken by PLANC-500 G (probe DCL29; RM 14709 says it
             * will be removed) */
            next(p);
            t->packed = 1;
        }
        else if (accept_kw(p, PLANC_KW_READ))
        {
            t->access |= ACC_READ;
        }
        else if (accept_kw(p, PLANC_KW_WRITE))
        {
            t->access |= ACC_WRITE;
        }
        else
        {
            break;
        }
    }
}

/* Makes the field list of record t from the scope of its components. */
static void record_make_fields(parser *p, fe_type *t, fe_type *base)
{
    /* The scope holds the newest name first; the record wants declaration order, and
     * a variant starts with the components of its base record (RM 5272). */
    fe_sym *f;
    fe_sym *list = NULL;
    fe_sym **tail = &t->fields;

    for (f = p->sc->syms; f;)
    {
        fe_sym *nx = f->next;
        f->next = list;
        list = f;
        f = nx;
    }
    if (base && base->kind == TY_RECORD)
    {
        for (f = base->fields; f; f = f->next)
        {
            fe_sym *c = fe_alloc(p->res, sizeof *c);
            *c = *f;
            c->next = NULL;
            *tail = c;
            tail = &c->next;
        }
    }
    *tail = list;
    for (f = t->fields; f; f = f->next)
    {
        if (f->kind == SY_VAR)
        {
            f->kind = SY_FIELD;
        }
    }
}

static void parse_module_items(parser *p, fe_node *parent, int in_module);
static void module_tail(parser *p, struct module_ctx *c);

/* The components of a record at the outer level of a module, read as PLANC-500 G reads them:
 * the record body 08008701 runs the order check with kind 03 (080087BD-080087C7) and then the
 * general statement list 08004620 (080087CE), the one of the module, with the record flag
 * set. So each line is judged by the order check and sent through the statement table like
 * any statement of the module: a declaration is a component, a value is MISPLACED STATEMENT
 * and still read as an expression (probe dcl/K4P78 line 5), PROGRAM is a routine declared
 * there (K4P78 line 7, read in the instruction trace: 080063D4, then its body through
 * 08004620). The list returns at ENDRECORD (kind 2C, the table's return). ENDMODULE in it
 * runs the module's end (080053FF, from 080047DF) and returns with code 0 (080047E5: K not
 * set), so the same list goes on behind it, outside the module and with the record flag
 * still set: a MODULE statement there starts a module, and its errors get "- IN RECORD
 * SPECIFICATION" (dcl/K4P368, PLANC-500 G and PLANC-100 F alike). The list ends at the end
 * of the input: the byte reader gives code 3 there (0800007A), every catcher passes it up,
 * and nothing more is said, ENDRECORD included (K4P78, where the input ends right behind
 * the ENDMODULE; the instruction traces in docs/measurements/
 * k4-statement-codes-2026-12-13.md). Returns 1 when the input ended in the list. */
static int record_list(parser *p)
{
    int saved_rec_list = p->rec_list;
    const planc_token *saved_stmt = p->stmt;
    fe_node *dummy = node(p, N_BLOCK);
    int in_module = 1;
    (void)fe_order_check(&p->shadow, FE_KIND_TYPE_NAME, 0); /* 080087C7: state 1 becomes 2 */
    p->rec_list = 1;
    for (;;)
    {
        parse_module_items(p, dummy, in_module);
        if (in_module && p->mod && !p->mod->ended && is_kw(p, PLANC_KW_ENDMODULE) &&
            !p->shadow_refused)
        {
            module_tail(p, p->mod); /* 080053FF; the list goes on */
            in_module = 0;
            continue;
        }
        break;
    }
    p->rec_list = saved_rec_list;
    p->stmt = saved_stmt;
    if (tk(p)->kind == PLANC_TOK_EOF && !tk(p)->sub)
    {
        p->ended_in_record = 1;
        return 1;
    }
    return 0;
}

/*
 * A WARNING FOR EACH RANGE OF A RECORD PACKED THAT ITS BITS CANNOT HOLD (ND-500)
 *
 * Rule: after the record is laid out, each of its own components (not those of the base
 *   record of a variant, warned at that record) that is a range with a negative bound in
 *   fewer bits than its values need gets a warning of ours on its name: which range, how
 *   many bits, and which values the bits hold.
 * Why: the owner's decision of 2026-12-19 (BUGS.md A19): such a range gets PLANC-500 G's
 *   width bit for bit (pack_width_integer in layout.inc) and the programmer is told; G
 *   itself says nothing (tests/oracle/dcl PKW01.diag, PKR02.diag: 0 DIAGNOSTICS).
 */
static void warn_short_ranges(parser *p, const fe_type *t, const fe_type *base)
{
    const fe_sym *f = t->fields;
    const fe_sym *b;
    char text[200];

    if (base && base->kind == TY_RECORD)
    {
        for (b = base->fields; b && f; b = b->next)
        {
            f = f->next;
        }
    }
    for (; f; f = f->next)
    {
        int w = fe_packed_range_short(f);
        const fe_symrec *r = f->decl_id ? &p->res->symrecs[f->decl_id - 1] : NULL;
        const planc_token *at = NULL;
        size_t i;
        if (!w || !r)
        {
            continue;
        }
        for (i = 0; i < p->res->ntokens; i++)
        {
            if (p->res->tokens[i].offset == r->info.name_offset &&
                p->res->tokens[i].file == r->info.file)
            {
                at = &p->res->tokens[i];
                break;
            }
        }
        if (!at)
        {
            continue;
        }
        snprintf(text, sizeof text,
                 "the range (%ld:%ld) does not fit the %d bit%s the real PLANC-500 compiler "
                 "gives it in a RECORD PACKED: only %ld to %ld read back as stored",
                 (long)f->type->lo, (long)f->type->hi, w, w == 1 ? "" : "s",
                 -(1L << (w - 1)), (1L << (w - 1)) - 1);
        fe_diag(p->res, PLANC_SEV_WARNING, PLANC_D_PACKED_RANGE_SHORT, 0, at, text);
    }
}

/* RECORD [PACKED|READ|WRITE]... components ENDRECORD (RM 5163, 5422; in place: probe DCL13) */
static fe_type *record_body_read(parser *p, fe_type *base, fe_type *self)
{
    fe_type *t = new_type(p, TY_RECORD);
    scope *outer = p->sc;
    /* PLANC-500 G, the record body 08008701: the record flag 08008E44 is kept (0800871B) and
     * set to the new record (08008767) before PACKED, READ, WRITE are read; it is put back at
     * the normal end (080087F0). While it is set every error gets the warning "- IN RECORD
     * SPECIFICATION" (diag_at) and the order check knows a record is open (08004D2A,
     * 08004E73). */
    int saved_record = p->shadow.record;
    int saved_state = p->shadow.state; /* 08008714: the parse state 08008E24 is kept */
    p->shadow.record = 1;

    t->base = base;
    record_modifiers(p, t);
    if (tk(p)->kind != PLANC_TOK_EOS && starts_type(p))
    {
        /* A component written on the line of RECORD: ILLEGAL SYNTAX "<its first word>"
         * and the warning "- IN RECORD SPECIFICATION", and the components are read on
         * as usual (probes tests/oracle/dcl ROL01 and ROL03 on PLANC-500 G, "TYPE pair =
         * RECORD INTEGER : f, g"; ENDRECORD behind the last component on its line is
         * fine, ROL02; BUGS.md B9). Until 2026-10-14 ours took it in silence. */
        error_syntax(p); /* with the warning: diag_at, the record flag */
        p->failed = 0;
    }
    /* The components are declared into a scope of their own, which becomes the field list.
     * A variant starts with the components of its base record (RM 5272). */
    push_scope(p);
    p->sc->kind = SC_RECORD;
    p->sc->rec_base = base;
    p->open_self = self;
    p->open_self_scope = self ? p->sc : NULL;
    if (saved_state == FE_STATE_HEAD || saved_state == FE_STATE_DECLS)
    {
        /* At the outer level of a module the components are read by the module's statement
         * list (record_list). */
        if (record_list(p))
        {
            /* the input ended inside: code 3 goes up (080087D4, ifkret); the flag stays set
             * (08008E44 is put back only at 080087F0), ENDRECORD is not looked for, and the
             * declaration around says nothing more (p->failed) */
            record_make_fields(p, t, base);
            p->sc = outer;
            p->failed = 1;
            return t;
        }
        expect_kw(p, PLANC_KW_ENDRECORD);
        p->shadow.record = saved_record;
        p->shadow.state = saved_state; /* 08008829 */
        record_make_fields(p, t, base);
        layout_record(p->lay, t);
        warn_short_ranges(p, t, base);
        p->sc = outer;
        return t;
    }
    /* Inside a routine (parse state 3) the record body 08008701 does the same: the order
     * check with kind 03 (080087C7; the state stays 3) and the list 08004620 (080087CE),
     * here the statement list of the routine (parse_statements as a body, in_record). A
     * declaration is a component; a value is an expression statement that moves the state
     * to 4 (probe dcl/K4P86 line 7: EXPRESSION DOES NOT STORE A VALUE, no MISPLACED
     * STATEMENT); the components are found by the statements of the list (K4P87 line 9:
     * QUALIFIER REQUIRED FOR THIS RECORD COMPONENT). ENDROUTINE ends the list as it ends a
     * body (kind 2D); the record body's ENDRECORD check (0800C67E at 080087E2) then reports
     * EXPECTS "ENDRECOR" and returns normally, so the flag and the state are put back
     * (080087F0, 08008829) and the declaration around goes on (trace of K4P88: the TYPE
     * statement wants its end at 08006064, ILLEGAL SYNTAX "ENDROUTINE" with no record
     * warning). */
    (void)fe_order_check(&p->shadow, FE_KIND_TYPE_NAME, 0); /* 080087C7 */
    {
        const planc_token *saved_stmt = p->stmt;
        int saved_body = p->body_pending;
        int saved_main = p->main_pending;
        p->body_pending = 1;
        p->main_pending = 0;
        p->record_list_pending = 1;
        (void)parse_statements(p);
        p->body_pending = saved_body;
        p->main_pending = saved_main;
        p->stmt = saved_stmt;
    }
    expect_kw(p, PLANC_KW_ENDRECORD);
    p->shadow.record = saved_record;
    p->shadow.state = saved_state; /* 08008829 */
    record_make_fields(p, t, base);
    layout_record(p->lay, t);
    warn_short_ranges(p, t, base);
    p->sc = outer;
    return t;
}

/* The record body. "self" is the TYPE's entry when the body was given it (08008E3C, see
 * parse_keyword_type): while the body is read that name is the record (record_self_view). */
static fe_type *parse_record_body(parser *p, fe_type *base)
{
    fe_type *self = p->record_self_next;
    fe_type *saved_self = p->open_self;
    struct scope *saved_scope = p->open_self_scope;
    fe_type *t;
    p->record_self_next = NULL;
    t = record_body_read(p, base, self);
    p->open_self = saved_self;
    p->open_self_scope = saved_scope;
    return t;
}

/* ROUTINE [INLINE|STANDARD|REFERENCE|SPECIAL]... in-type , out-type [ ( param-types ) ]
 * (R-003, R-005, R-010; RM 7684-7700) */
/* The in-type or out-type of a routine heading. PLANC-500 G calls its type reader
 * (08008130) for both (08008A05, 08008A2B); a word there that is no type gets ILLEGAL
 * SYNTAX "<word>", the word is eaten (not put back), and the reader's catcher (08008138)
 * returns normally with no error, so the heading reads on. Trace of probe pre/CSX29
 * ("7 ROUTINE" then "MODULE m"): the in-type eats the line end, the "," is EXPECTS ","
 * ILLEGAL SYNTAX "MODULE", the out-type eats MODULE. Measured for a line end and a
 * keyword that is no type; other tokens keep the general path of parse_type. */
static fe_type *routine_heading_type(parser *p)
{
    const planc_token *t = tk(p);
    if ((t->kind == PLANC_TOK_EOS && t->sub == '\n') ||
        (t->kind == PLANC_TOK_KEYWORD && !starts_type(p)))
    {
        error_syntax(p);
        next(p);
        p->failed = 0;
        return &p->ty_err;
    }
    return parse_type(p);
}

static fe_type *parse_routine_type(parser *p)
{
    fe_type *t = new_type(p, TY_ROUTINE);
    fe_type *params[64]; /* our own limit: a parameter type after
                                                    the 64th is read and dropped, with no
                                                    message. What the real compiler's
                                                    limit is, is not measured. */
    int n = 0;
    int in_refused = 0; /* a STANDARD routine with an in-value: ILLEGAL DATA TYPE given */
    int invalid_type = 0; /* a routine type as in-, out- or parameter type (08008897) */

    for (;;)
    {
        if (accept_word(p, "INLINE"))
        {
            t->mods |= MOD_INLINE;
        }
        else if (accept_word(p, "STANDARD"))
        {
            t->mods |= MOD_STANDARD;
        }
        else if (accept_word(p, "REFERENCE"))
        {
            t->mods |= MOD_REFERENCE;
        }
        else if (accept_word(p, "SPECIAL"))
        {
            t->mods |= MOD_SPECIAL;
        }
        else if (accept_word(p, "DOMAIN"))
        {
            /* PLANC-500 G compares the word with six texts (080088F7 to 080089F0: INLINE,
             * STANDARD, REFERENCE, SPECIAL, DOMAIN, NATIVE) and sets one bit of the word at
             * +30 of the routine type each: INLINE 14H, STANDARD 15H and 13H, REFERENCE 13H,
             * SPECIAL 16H, DOMAIN 12H, NATIVE 11H. What DOMAIN and NATIVE change in the code
             * is not read: lower.c refuses a routine with either (lay_out_signature). The
             * INISTACK reader reads SPECIAL and NATIVE (prefix_inistack). DOMAIN is taken
             * with no message by G and by PLANC-100 F (probe K4P128 in tests/oracle/dcl and
             * tests/oracle100-fe); F has no word NATIVE: NOT PREVIOUSLY DECLARED "NATIVE"
             * and the heading's cascade (K4P127, K4P129 in tests/oracle100-fe), so on F it
             * is left to the general path. */
            t->mods |= MOD_DOMAIN;
        }
        else if (p->lay->machine != 100 && accept_word(p, "NATIVE"))
        {
            t->mods |= MOD_NATIVE; /* probes dcl/K4P127, K4P129 (G) */
        }
        else
        {
            break;
        }
    }
    {
        const planc_token *in_tok = tk(p);
        int was_failed = p->failed;
        t->in = routine_heading_type(p);
        /* PLANC-500 G: a STANDARD routine takes no in-value. Any in-type but VOID is
         * ILLEGAL DATA TYPE "<the in-type as written>" on the heading, and the routine is
         * still declared: the calls get no message (probes RS32 for REAL and REAL8, RS34
         * for INTEGER; docs/real-compiler-faults.md). The heading is read on, but the
         * routine is declared with NO parameters: the list of parameter types is read
         * with no message, and a list of names behind the routine's name is then ILLEGAL
         * SYNTAX "(" and "<first name>", a name of the list used in the body is not
         * declared, and a call with arguments is ILLEGAL DATA TYPE "<routine>" (RS34 line 8,
         * RS35 to RS37). */
        if ((t->mods & MOD_STANDARD) && t->in && t->in->kind != TY_VOID && !was_failed &&
            p->lay->machine != 100)
        {
            p->failed = 0;
            error_named(p, in_tok, PLANC_D_ILLEGAL_DATA_TYPE);
            p->failed = 0;
            in_refused = 1;
        }
    }
    expect_punct(p, ',');
    t->out = routine_heading_type(p);
    if ((t->in && t->in->kind == TY_ROUTINE) || (t->out && t->out->kind == TY_ROUTINE))
    {
        /* 08008A5B-08008A8A: an in-type or out-type of kind 0BH (a routine type) */
        invalid_type = 1;
    }
    else if (accept_punct(p, '('))
    {
        do
        {
            fe_type *pt = parse_type(p);
            if (pt && pt->kind == TY_ROUTINE)
            {
                /* 08008B0E-08008B2F: a parameter type of kind 0BH (probe exp/QF24) */
                invalid_type = 1;
                break;
            }
            if (n < 64)
            {
                params[n++] = pt;
            }
        } while (accept_punct(p, ','));
        if (!invalid_type)
        {
            expect_punct(p, ')');
        }
    }
    if (invalid_type)
    {
        /* PLANC-500 G, the routine type reader 08008897: a routine type (kind 0BH) as the
         * in-type, the out-type or a parameter type is INVALID TYPE FOR IN-VALUE/OUT-VALUE/
         * PARAMETER/ "" (descriptor 08009E38 or 08009E44, through 0800500A with the new,
         * unnamed type entry, so the name is empty). The error goes to the reader's catcher
         * 0800889F: it reads on to the end of the statement or to ":" (kind 2FH or 33H),
         * puts that symbol back and returns the type as it stands, with no error. The
         * parameter count (B.30) holds the parameters taken before the bad one; with none,
         * the list of names behind the routine's name is ILLEGAL SYNTAX "(" and "<name>"
         * and a call with arguments ILLEGAL DATA TYPE "<routine>", as for the STANDARD
         * routine below (probe exp/QF24: all four messages). */
        char buf[120];
        p->failed = 0;
        planc_message_put(PLANC_D_INVALID_PARAM_TYPE, buf, sizeof buf, 0, "", NULL);
        diag_at(p, tk(p), PLANC_SEV_ERROR, PLANC_D_INVALID_PARAM_TYPE, buf);
        while (!is_eos(p) && !is_op(p, PLANC_OP_COLON))
        {
            next(p);
        }
        p->failed = 0;
        if (n == 0)
        {
            t->params_dropped = 1;
        }
    }
    if (in_refused)
    {
        n = 0; /* the routine has no parameters (RS35) */
        t->params_dropped = 1;
    }
    t->nparams = n;
    if (n)
    {
        t->params = fe_alloc(p->res, (size_t)n * sizeof *t->params);
        memcpy(t->params, params, (size_t)n * sizeof *t->params);
    }
    return t;
}

/* A name that is not declared, written in front of POINTER: the real compiler takes it as
 * a type that is declared later (RM 5990 shows it for a record that points at itself;
 * measured for another record declared further down, probes TYN07, FWD07, FWD13, and for
 * a TYPE that comes after the main program, FWD09). The name becomes a type of its scope
 * - the nearest one that is no record - with an empty type object of its own, exactly the
 * object a TYPE statement makes for a name while its body is read (parse_typedef), so
 * parse_type hands out the object itself and the later TYPE fills it in.
 * Once named so, the name is a type also without POINTER: "xraddr : vv" after "xraddr
 * POINTER : pp" gets no message (probe FWD10). */
static fe_sym *forward_type(parser *p, const planc_token *t)
{
    scope *home = p->sc;
    fe_sym *y = new_sym(p, t->text, SY_TYPE, new_type(p, TY_ERROR));
    while (home->kind == SC_RECORD && home->up)
    {
        home = home->up;
    }
    y->type->forward = 1;
    y->pending = 3;
    y->next = home->syms;
    home->syms = y;
    return y;
}

/* At the end of a module or a routine (the cursor is on ENDMODULE / ENDROUTINE): every
 * type of this scope that was only ever named as the target of a pointer gets the warning
 * DATA TYPE NOT PREVIOUSLY SPECIFIED "<name>" on that line, once per place counted in
 * forward_uses. Measured: one declaration statement, also with two names, 1 (TYN08,
 * FWD01); two statements 2 (FWD02); a record component 1 (FWD04); a parameter 1, at the
 * ENDMODULE (FWD08); a local 1, at the ENDROUTINE (FWD05); "TYPE t = x POINTER" 2
 * (TYN05, FWD12), and a data-element of that type adds none (FWD03). Why a TYPE counts
 * twice is not known; it is copied because three probes agree.
 * Not measured: the order when two such names are left (here: the order they were first
 * written in). */
static void forward_types_left(parser *p)
{
    const fe_sym *left[64]; /* our own limit, as `late` in parse_module */
    const fe_sym *y;
    int n = 0;
    int k;
    for (y = p->sc->syms; y; y = y->next)
    {
        if (y->kind == SY_TYPE && y->pending == 3 && n < 64)
        {
            left[n++] = y;
        }
    }
    while (n-- > 0)
    { /* the scope lists the newest first */
        char buf[120];
        planc_message_put(PLANC_D_TYPE_NOT_SPECIFIED, buf, sizeof buf, 0, left[n]->key, NULL);
        for (k = 0; k < left[n]->forward_uses; k++)
        {
            diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_TYPE_NOT_SPECIFIED, buf);
        }
    }
}

/* At the ENDROUTINE (the cursor is on it): each LABEL of the routine that was never placed
 * in front of a statement, and each data-element of it predeclared with ? and never
 * declared, gets the warning NOT PREVIOUSLY DECLARED "<name>" on that line.
 * Read: ENDROUTINE `08007863` walks the routine's entries (`080079CA`-`08007A64`); an
 * entry of kind 4 (data-element, label or routine) with flag byte +9 bit 3 clear and bit 0
 * set, whose bits 10H-12H of the kind word are not 3, gets NOT PREVIOUSLY DECLARED
 * (descriptor `08009CAC`, through `080050C9`, a warning). An entry that was declared and
 * placed does not get it (every probe in the MANIFEST), so bit 0 stands for "not yet
 * defined" here; what sets it was not read.
 * Measured: probe QD35 (`LABEL : l1` in a routine, never placed: the warning on the
 * ENDROUTINE line). A predeclared local data-element never declared is the same entry
 * kind as QD41 at the module level; not measured inside a routine.
 * Not measured: the order of two such names (the real walk goes by hash chain; here the
 * order of declaration), and a predeclared routine never declared (left out). */
static void routine_undeclared_names(parser *p)
{
    const fe_sym *left[64]; /* our own limit, as in forward_types_left */
    const fe_sym *y;
    int n = 0;
    for (y = p->sc->syms; y; y = y->next)
    {
        if (n < 64 && ((y->kind == SY_LABEL && y->label_unplaced) ||
                       (y->kind == SY_VAR && y->pending == 1)))
        {
            left[n++] = y;
        }
    }
    while (n-- > 0)
    { /* the scope lists the newest first */
        char buf[120];
        planc_message_put(PLANC_D_NOT_DECLARED, buf, sizeof buf, 0, left[n]->key, NULL);
        diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_NOT_DECLARED, buf);
    }
}

/* ENUMERATION ( name { , name } ): the word has been read (RM 4174). */
static fe_type *parse_enum_type(parser *p)
{
    fe_sym *last = NULL;
    fe_type *ty = new_type(p, TY_ENUM);
    expect_punct(p, '(');
    do
    {
        while (tk(p)->kind == PLANC_TOK_EOS) /* lists run over lines: RM 5657 */
        {
            next(p);
        }
        /* a literal whose name is taken is ILLEGAL SYNTAX and is not consumed (probes
         * DCL42, DCL62, DCL64, DCL65, ENM01-ENM05): the list then wants ")" and says
         * EXPECTS ")" at the same word, the statement end check says ILLEGAL SYNTAX
         * once more, and the word starts the next statement (resume = 2), which is
         * MISPLACED STATEMENT and is read as an expression (misplaced_value). */
        if (tk(p)->kind == PLANC_TOK_IDENT && !lookup(p, tk(p)->text))
        {
            fe_sym *lit = declare(p, tk(p), SY_ENUMLIT, ty);
            fe_sym *f = new_sym(p, lit->name, SY_ENUMLIT, ty);
            if (last)
            {
                last->next = f;
            }
            else
            {
                ty->fields = f;
            }
            last = f;
            next(p);
        }
        else
        {
            error_syntax(p);
            p->failed = 0;
            p->resume = 2;
            break;
        }
        while (tk(p)->kind == PLANC_TOK_EOS)
        {
            next(p);
        }
    } while (accept_punct(p, ','));
    expect_punct(p, ')');
    return ty;
}

/* INTEGER [ RANGE ( lo : hi ) ]: the word has been read (RM 4332; probe DCL19). */
static fe_type *parse_integer_type(parser *p)
{
    fe_type *ty = copy_type(p, &p->ty_int);
    if (accept_kw(p, PLANC_KW_RANGE))
    {
        ty->has_range = 1;
        expect_punct(p, '(');
        {
            fe_node *lo = parse_expr(p, 8);
            fe_node *hi;
            expect_op(p, PLANC_OP_COLON);
            hi = parse_expr(p, 8);
            ty->range_known = eval(p->lay, lo, &ty->lo) == 1 && eval(p->lay, hi, &ty->hi) == 1;
        }
        expect_punct(p, ')');
    }
    return ty;
}

/* REAL [PRECISION (n)]; the word REAL has been read. */
static fe_type *parse_real_type(parser *p)
{
    /* REAL is read and type-checked here like any other type. Code is made for a
     * 32-bit REAL data-element on the ND-500 only (src/planc/fe/lower.c, real_type). A REAL
     * literal stays the text the lexer kept (N_REAL has no value); the lowering works
     * it out (src/planc/fe/realnum.c, BUGS.md B3). */
    fe_type *ty = copy_type(p, p->real_double ? &p->ty_real8 : &p->ty_real);

    if (accept_kw(p, PLANC_KW_PRECISION))
    { /* RM 4365 */
        /* REAL PRECISION (n) is a REAL of 4 bytes for n up to 7 and a REAL8 of 8 bytes
         * from 8 on; zero and a negative number give the 4-byte REAL, no message (probes
         * tests/oracle/real RD50, RD51, RD52 on PLANC-500 G: the size of the data-element
         * that follows). The number is a constant expression, also a named constant or a
         * sum (RD52); a variable or a REAL number is a cascade of messages, copied below
         * (RD51; faults 2.43). */
        fe_node *prec;
        const planc_token *at;
        int32_t digits = 0;
        expect_punct(p, '(');
        at = tk(p);
        prec = parse_expr(p, 2);
        if (eval(p->lay, prec, &digits) != 1)
        {
            /* The real compiler gives UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME for a
             * variable and ILLEGAL DATA TYPE "" for a REAL number, leaves the ")" unread and
             * goes on with the declaration: EXPECTS ":" ILLEGAL SYNTAX ")", ")" declared as
             * a name, and the rest of the line as a new statement (probe tests/oracle/real
             * RD51 lines 10 and 11, 14 messages; faults 2.43). Other kinds of value are not
             * measured. */
            if (prec && prec->kind == N_REAL)
            {
                char buf[80];
                planc_message_put(PLANC_D_ILLEGAL_DATA_TYPE, buf, sizeof buf, 0, "", NULL);
                error_text_at_force(p, at, PLANC_D_ILLEGAL_DATA_TYPE, buf);
            }
            else if (prec && prec->kind == N_NAME)
            {
                error_text_at_force(p, at, PLANC_D_UNABLE_TO_EVALUATE,
                                    planc_message_text(PLANC_D_UNABLE_TO_EVALUATE));
            }
            else
            {
                fe_refuse(p->res, tk(p),
                          "REAL PRECISION with a value that is not a constant integer");
            }
            p->resume = 1; /* the ":" after the ")" name: module_item_other */
            return ty;
        }
        expect_punct(p, ')');
        if (digits >= 8 && p->lay->machine != 100)
        {
            /* (PLANC-100 F was not probed: its REAL PRECISION stays as it was) */
            ty->bits = 64;
        }
    }
    return ty;
}

/* The type that starts with a keyword (ROUTINE is read by the caller). NULL when the keyword
 * starts no type. */
static fe_type *parse_keyword_type(parser *p, const planc_token *t)
{
    fe_type *ty = NULL;
    switch ((planc_keyword)t->sub)
    {
    case PLANC_KW_INTEGER:
        next(p);
        ty = parse_integer_type(p);
        break;
    case PLANC_KW_INTEGER1:
        next(p);
        ty = copy_type(p, &p->ty_int);
        ty->bits = 8;
        break;
    case PLANC_KW_INTEGER2:
        next(p);
        ty = copy_type(p, &p->ty_int);
        ty->bits = 16;
        break;
    case PLANC_KW_INTEGER4:
        next(p);
        ty = copy_type(p, &p->ty_int);
        ty->bits = 32;
        break;
    case PLANC_KW_REAL:
        next(p);
        ty = parse_real_type(p);
        break;
    case PLANC_KW_REAL8:
        next(p);
        ty = copy_type(p, &p->ty_real);
        ty->bits = 64;
        break;
    case PLANC_KW_BOOLEAN:
        next(p);
        ty = copy_type(p, &p->ty_bool);
        break;
    case PLANC_KW_LABEL:
        next(p);
        ty = copy_type(p, &p->ty_label);
        break;
    case PLANC_KW_VOID:
        next(p);
        ty = copy_type(p, &p->ty_void);
        break;
    case PLANC_KW_BYTE:
        next(p);
        ty = copy_type(p, &p->ty_byte);
        break;
    case PLANC_KW_BYTES: /* an array of BYTE (RM 4436-4440) */
        next(p);
        ty = new_type(p, TY_ARRAY);
        ty->base = &p->ty_byte;
        ty->packed = 1;
        break;
    case PLANC_KW_BITS: /* an array of BOOLEAN (RM 4440) */
        next(p);
        ty = new_type(p, TY_ARRAY);
        ty->base = &p->ty_bool;
        ty->packed = 1;
        break;
    case PLANC_KW_ENUMERATION:
        next(p);
        ty = parse_enum_type(p);
        break;
    case PLANC_KW_RECORD:
        /* The record body 08008701 takes the TYPE's entry in 08008E3C as the record itself
         * when it is set (0800872F, 0800874C: class A put in bits 28-31 of +4, 08008E3C
         * cleared at 0800875C). The writes of 08008E3C in the whole compiler are these three and
         * the TYPE statement's two (08005F9C, 08006057); the only other reader is the
         * ENUMERATION reader (080082A2 compares the type word with the entry 08011478 points
         * to, 08013D68 "ENUMERATION", kind 03 class 7; 080082AC-080082EA takes the TYPE's
         * entry as the enumeration type, class 7, and does not clear it). So the first record
         * body read while the TYPE's type is read takes the entry, wherever its RECORD stands,
         * and clears it. */
        p->record_self_next = p->typedef_entry;
        p->typedef_entry = NULL; /* 0800875C */
        next(p);
        ty = parse_record_body(p, NULL);
        break;
    default:
        break;
    }
    return ty;
}

/* The type that starts with a declared type name or with TYPEOF. NULL when the name is none
 * of these. */
/* A symbol of kind 04 of the real compiler: a data element or a routine (frontend-map part 1
 * section 0). INISTACK is kind 11 (shadow_kind). */
static int symbol_is_value(const fe_sym *s)
{
    if (s->std && strcmp(s->key, "INISTACK") == 0)
    {
        return 0;
    }
    return s->kind == SY_VAR || s->kind == SY_ROUTINE;
}

static fe_type *parse_named_type(parser *p, const planc_token *t, int of_typedef)
{
    fe_type *ty = NULL;
    fe_sym *y = lookup(p, t->text);
    if (y && y->kind == SY_TYPE)
    {
        next(p);
        if (y->pending == 3 && is_kw(p, PLANC_KW_POINTER))
        {
            y->forward_uses += of_typedef ? 2 : 1; /* forward_types_left */
        }
        /* A type that is named inside its own definition ("node POINTER : next" in
         * the record node, RM 5990) is not complete yet: a copy would stay empty for
         * ever, so the type itself is used and is filled in when its definition ends
         * (parse_typedef). Found with probe BE18: "np.next.val" had no type. */
        ty = y->type->kind == TY_ERROR && y->type != &p->ty_err ? y->type : copy_type(p, y->type);
        if (is_kw(p, PLANC_KW_RECORD))
        { /* variant: base RECORD ... (RM 5272) */
            next(p);
            ty = parse_record_body(p, y->type);
        }
    }
    else if (predeclared_kind(p, t) == FE_KIND_TYPEOF)
    { /* both forms: probes DCL03, DCL04 */
        /* PLANC-500 G, the type reader 08008130 at 0800815E (kind 10): the next symbol is read
         * (0800BF1A); one of kind 04 (a data element or routine) gives its type (08008176 to
         * 080081E4). Any other is put back (0800C618) and the form "( name )" is wanted, each
         * part through 0800C67E, which reports and goes on: "(" (kind 30), then a symbol of
         * kind 04 (ILLEGAL SYNTAX "<word>" when it is not one), then ")" (kind 31). Probes
         * dcl/K4P74, K4P79-K4P83. */
        fe_sym *of;
        next(p);
        of = tk(p)->kind == PLANC_TOK_IDENT ? lookup(p, tk(p)->text) : NULL;
        if (of && symbol_is_value(of))
        {
            ty = copy_type(p, of->type);
            next(p);
            return ty;
        }
        expect_punct(p, '(');
        of = tk(p)->kind == PLANC_TOK_IDENT ? lookup(p, tk(p)->text) : NULL;
        if (of && symbol_is_value(of))
        {
            ty = copy_type(p, of->type);
            next(p);
        }
        else
        {
            if (!p->failed)
            {
                char buf[160];
                planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 100, tok_name(tk(p)),
                                  NULL);
                diag_at(p, tk(p), PLANC_SEV_ERROR, PLANC_D_ILLEGAL_SYNTAX, buf);
            }
            ty = &p->ty_err;
        }
        expect_punct(p, ')');
    }
    return ty;
}

/* A NAME THAT IS NOT DECLARED WHERE A TYPE MUST STAND (BUGS.md A5, closed
 * 2026-10-12; docs/measurements/frontend-2026-10-12.md section 1).
 *
 * In front of POINTER it is a type that will be declared later: no message
 * here (forward_type above); the forward type is returned.
 *
 * Anywhere else the real compiler says NOT PREVIOUSLY DECLARED "<name>" and
 * reads on as if a type had stood there: a routine with such a type in its
 * heading gets this one message and its body is compiled (probes TYN02, TYN03,
 * TYN14); so do a data-element at the outer level of a module (TYN01), a local
 * (TYN13), a TYPE (TYN04), an IMPORT (TYN10) and the corpus fragment CHATXMS,
 * where it was first seen ("IMPORT (ROUTINE VOID, xrAddr (BYTES) : xrAddrOf)").
 * So the message does not give up the statement. The words after the name
 * (ARRAY, SET ...) are NOT taken with it: "xraddr ARRAY : arr(1:3)" goes on with
 * EXPECTS ":" ILLEGAL SYNTAX "ARRAY" (probe TYN12).
 * For a component of a record there is a second line, the warning
 * "- IN RECORD SPECIFICATION" (probe TYN06; the text starts with the dash). NULL is
 * returned after the message, and the caller gives the error type.
 *
 * Believed before: ILLEGAL SYNTAX "<name>", kept "because one message for every
 * place would be a guess". Fourteen places were probed since.
 * Still open: what follows the first message in an IMPORT of a routine (probe TYN09:
 * BUGS.md B2). */
static fe_type *parse_undeclared_type(parser *p, const planc_token *t, int of_typedef)
{
    const planc_token *after = peek1(p);
    if (after->kind == PLANC_TOK_KEYWORD && after->sub == PLANC_KW_POINTER)
    {
        fe_sym *y = forward_type(p, t);
        y->forward_uses = of_typedef ? 2 : 1;
        next(p);
        return y->type;
    }
    if (!p->failed)
    {
        char buf[160];
        planc_message_put(PLANC_D_NOT_DECLARED, buf, sizeof buf, 100, tok_name(t), NULL);
        diag_at(p, t, PLANC_SEV_ERROR, PLANC_D_NOT_DECLARED, buf); /* the record's warning:
                                                                       diag_at */
    }
    next(p);
    return NULL;
}

/* One ARRAY word for every dimension: two dimensions are "INTEGER ARRAY ARRAY :
 * m2(1:2,1:3)". With one ARRAY and two bound pairs the real compiler says EXPECTS ")"
 * at the comma (probes DCL66, TYP01; docs/measurements/types-2026-10-12.md section 3).
 * parse_declaration counts these words to know how many bound pairs to read. */
static fe_type *parse_type_modifiers(parser *p, fe_type *ty)
{
    for (;;)
    {
        if (accept_kw(p, PLANC_KW_READ))
        {
            ty->access |= ACC_READ;
        }
        else if (accept_kw(p, PLANC_KW_WRITE))
        {
            ty->access |= ACC_WRITE;
        }
        else if (accept_kw(p, PLANC_KW_PACKED))
        {
            ty->packed = 1;
        }
        else if (accept_kw(p, PLANC_KW_ARRAY))
        {
            fe_type *a = new_type(p, TY_ARRAY);
            a->base = ty;
            ty = a;
        }
        else if (accept_kw(p, PLANC_KW_POINTER))
        {
            fe_type *a = new_type(p, TY_POINTER);
            a->base = ty;
            ty = a;
        }
        else if (is_kw(p, PLANC_KW_SET))
        {
            const planc_token *at = tk(p);
            fe_type *a = new_type(p, TY_SET);
            next(p);
            if (ty->kind == TY_BOOLEAN)
            { /* probe DCL52 */
                error_named(p, at, PLANC_D_INVALID_KEYWORD_USE);
                return &p->ty_err;
            }
            if (small_range_fails(ty))
            {
                /* twice at the type (probes DCL37, DCL52, DCL55) */
                diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_OUT_OF_RANGE,
                        planc_message_text(PLANC_D_OUT_OF_RANGE));
                diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_OUT_OF_RANGE,
                        planc_message_text(PLANC_D_OUT_OF_RANGE));
            }
            a->base = ty;
            ty = a;
        }
        else
        {
            break;
        }
    }
    return ty;
}

/* A type expression: an element type followed by any of READ WRITE PACKED ARRAY POINTER SET
 * (grammar in docs/spec/declarations.md section 2; the order after ARRAY is free, probes
 * DCL17, DCL18). */
static fe_type *parse_type(parser *p)
{
    const planc_token *t = tk(p);
    fe_type *ty = NULL;
    int of_typedef = p->type_of_typedef;

    p->type_of_typedef = 0; /* types read inside this one are not the type of the TYPE */

    if (t->kind == PLANC_TOK_KEYWORD)
    {
        if ((planc_keyword)t->sub == PLANC_KW_ROUTINE)
        {
            next(p);
            return parse_routine_type(p);
        }
        ty = parse_keyword_type(p, t);
    }
    else if (t->kind == PLANC_TOK_IDENT)
    {
        ty = parse_named_type(p, t, of_typedef);
    }
    if (!ty && t->kind == PLANC_TOK_IDENT && !lookup(p, t->text))
    {
        ty = parse_undeclared_type(p, t, of_typedef);
        if (!ty)
        {
            return &p->ty_err;
        }
    }
    if (!ty)
    {
        /* Anything else that is no type: a name that IS declared, as something that is
         * no type ("n : v" with a data-element n), or a token that is no name. What the
         * real compiler says for these is not measured; ours says ILLEGAL SYNTAX and
         * gives the statement up. */
        error_syntax(p);
        return &p->ty_err;
    }
    return parse_type_modifiers(p, ty);
}

/* ---- expressions ------------------------------------------------------------------- */

/* "( expr { , expr } )". A line end inside is NOT skipped: an open bracket does not
 * carry an expression to the next line without "&" (probe DCL25: ILLEGAL SYNTAX "END OF
 * STATEMENT"). Only a start-value list may run over lines (parse_init, probe DCL15), so
 * do not make the two alike. */
static fe_node *parse_list(parser *p, fe_node *call, int ranges)
{
    int saved = p->ranges;
    int saved_comma = p->comma_list;
    const planc_token *saved_call = p->call_name;
    p->ranges = ranges;
    p->comma_list = ranges == 0; /* the parameters of a call, not an index set */
    /* the arguments of a standard routine: a data-element of the error type among them is
     * ILLEGAL DATA TYPE with the name of the routine (probe UPL02, OUTPUT) */
    if (call->sym && call->sym->std)
    {
        p->call_name = &p->t[call->tok];
    }
    expect_punct(p, '(');
    if (!is_punct(p, ')'))
    {
        do
        {
            add(p, call, parse_expr(p, 2));
        } while (accept_punct(p, ','));
    }
    expect_punct(p, ')');
    p->ranges = saved;
    p->comma_list = saved_comma;
    p->call_name = saved_call;
    return call;
}

/* The actual parameters of a call: plain expressions. */
static fe_node *parse_args(parser *p, fe_node *call)
{
    return parse_list(p, call, 0);
}

/* A start value: an expression, or a parenthesised list that may nest and may run over
 * several lines without '&' (probe DCL15). */
static fe_node *parse_init(parser *p)
{
    if (is_punct(p, '('))
    {
        fe_node *list = node(p, N_LIST);
        int saved = p->ranges;
        p->ranges = 1; /* set members: a : b (RM 5559) */
        next(p);
        for (;;)
        {
            while (tk(p)->kind == PLANC_TOK_EOS && tk(p)->sub == '\n')
            {
                next(p);
            }
            if (is_punct(p, ')'))
            {
                break;
            }
            add(p, list, parse_init(p));
            while (tk(p)->kind == PLANC_TOK_EOS && tk(p)->sub == '\n')
            {
                next(p);
            }
            if (!accept_punct(p, ','))
            {
                break;
            }
        }
        expect_punct(p, ')');
        p->ranges = saved;
        /* "(a + 1) * 2" as a start value begins with '(' too: the parser goes back to the
         * "(" and reads the whole thing again as an expression. */
        if (list->nkids == 1 && !is_eos(p) && !is_punct(p, ',') && !is_punct(p, ')'))
        {
            p->i = list->tok;
            return parse_expr(p, 2);
        }
        return list;
    }
    return parse_expr(p, 2);
}

/* With $OPTION ARRAY-INDEX-CHECK ON: the warning for a constant index outside its bounds. */
static void index_range_warning(parser *p, const fe_node *ix)
{
    /* PLANC-500 G, the index reader 08010075: with bit 5 of 0800710C set ($OPTION
     * ARRAY-INDEX-CHECK ON, 08002AEB; tested at 08010132) the test of each index against the
     * bounds of its dimension is made as a tree (the IN routine 08011249 from 08010210, worked
     * out by 0800FF52); from the second index on the tests are joined by 0801076E with the
     * entry 08011518 (0801023D-08010257). When the joined tree is a constant entry (kind 2,
     * 0801054A, 08010591) whose value (+18) is 0, FALSE, the warning ARRAY INDEX OUT OF RANGE
     * (descriptors 0800A98C and 0800A9B0, no name, through 080050C9) is given and the test is
     * dropped (08010570, 080105B7). The two places are two ends of the reader; which index
     * lists reach the second is not read (both give the same text, so it does not show).
     * Measured (dcl/K4P192-K4P198 without K4P195, K4P215-K4P219, K4P227, K4P228, equal on
     * PLANC-100 F): one message for the statement, on its line, when every index written is
     * a constant and one of them lies outside its dimension: a(5), a(-1), n =: a(4), a(1+4)
     * of a(0:3); a(1,5), a(5,1), a(5,7) and a(5) alone of a(0:2,0:3). None when an index is
     * no constant, also beside a constant outside its bounds (a(n), a(5,n), a(n,5)); none
     * inside the bounds, none without the option. Refused by name: a range index beside a
     * constant one, an array that is no declared data-element with known bounds (a
     * parameter, a component). */
    const fe_sym *arr = ix->nkids > 0 && ix->kids[0] && ix->kids[0]->kind == N_NAME ? ix->kids[0]->sym : NULL;
    const fe_node *bad = NULL;
    int nconst = 0;
    int nrange = 0;
    uint32_t k;
    for (k = 1; k < ix->nkids; k++)
    {
        fe_node *e = ix->kids[k];
        int32_t v = 0;
        if (!e)
        {
            return;
        }
        if (e->kind == N_RANGE)
        {
            nrange++;
            continue;
        }
        if (eval(p->lay, e, &v) != 1)
        {
            return; /* an index is no constant: the joined test stays for the run (K4P197, K4P227) */
        }
        nconst++;
        if (!bad && arr && arr->kind == SY_VAR && !arr->formal && k - 1 < (uint32_t)arr->nbounds &&
            (v < arr->bound_lo[k - 1] || v > arr->bound_hi[k - 1]))
        {
            bad = e;
        }
    }
    if (nconst == 0)
    {
        return;
    }
    if (nrange > 0 || !arr || arr->kind != SY_VAR || arr->formal || (uint32_t)arr->nbounds + 1 < ix->nkids)
    {
        fe_refuse(p->res, &p->t[ix->kids[1]->tok],
                  "a constant index with $OPTION ARRAY-INDEX-CHECK ON in a form not measured "
                  "(a range index beside it, or no declared array with known bounds)");
        return;
    }
    if (bad)
    {
        diag_at(p, &p->t[bad->tok], PLANC_SEV_WARNING, PLANC_D_INDEX_OUT_OF_RANGE,
                planc_message_text(PLANC_D_INDEX_OUT_OF_RANGE));
    }
}

/* An index list "(i, j, ...)" behind an array; the parser is at the '('. Returns the index node. */
static fe_node *postfix_index(parser *p, fe_node *n)
{
    fe_node *ix = node(p, N_INDEX);
    fe_type *ty = n->type;
    int saved = p->ranges;
    int saved_comma = p->comma_list;

    p->ranges = 1; /* sub-array: a(4:8) (RM 5003) */
    p->comma_list = 0; /* "ia(NOT 1, 1)" has no message (probe XN36) */
    add(p, ix, n);
    next(p);
    do
    {
        const planc_token *at = tk(p);
        fe_node *e = parse_expr(p, 2);
        add(p, ix, e);
        if (e && !p->failed && !(ty && ty->kind == TY_ARRAY))
        {
            /* probe TYP10: "ia(1,2)", "m2(1,2,3)" */
            error_text(p, at, PLANC_D_MORE_SUBSCRIPTS, planc_message_text(PLANC_D_MORE_SUBSCRIPTS));
            break;
        }
        /* PLANC-500 G checks every index with 0800FEC8 (called at 0801008E from the index
         * routine 08010075; six other callers not followed): an index whose type has a class
         * other than 4, 5 and 7 (0800FED3-0800FEE4) gives the WARNING ILLEGAL DATA TYPE
         * "<type>" (descriptor 0800A92C, warning raiser 080050C9) and the index is read on.
         * Measured: an integer, an enumeration and a REAL are taken (TYP10, K4P320, K4P323);
         * a BOOLEAN "BOOLEAN", a pointer "" and a record "REC" are warned about (TYP10,
         * K4P287-K4P289, K4P321, K4P322). By the code a set or an array index is warned
         * about too; that is not measured (its name comes from type_named_message). */
        if (e && !p->failed && e->kind != N_RANGE && p->lay->machine != 100 &&
            (class_of(e->type) == C_BOOL || class_of(e->type) == C_PTR ||
             class_of(e->type) == C_REC || class_of(e->type) == C_SET ||
             class_of(e->type) == C_ARR))
        {
            /* PLANC-100 F gives no message for either (probe FTYP10) */
            type_named_message(p, at, PLANC_SEV_WARNING, e, e->type);
        }
        /* one dimension is used up per index; an implied range keeps it (RM 5003) */
        if (ty && ty->kind == TY_ARRAY && !(e && e->kind == N_RANGE))
        {
            ty = ty->base;
        }
    } while (accept_punct(p, ','));
    if (!p->failed && ix->nkids == 2 && ix->kids[1] && ix->kids[1]->kind == N_RANGE &&
        n->type && n->type->kind == TY_ARRAY && n->type->base &&
        n->type->base->kind == TY_ARRAY)
    {
        /* one ":" alone is an array part (PLANC-500 G 0800F255-0800F27E, 080105EF), and the
         * count of its index sets, one, is compared with the dimension count of the type
         * (08010714): "m(1:2)" with an INTEGER ARRAY ARRAY of two dimensions is INCONSISTENT
         * DIMENSIONS with no name (dcl/K4P410, equal on PLANC-100 F); "m(1:2,1:2)" is no
         * part there and gives no such message (K4P413). See part_of_no_array. */
        error_text(p, &p->t[ix->kids[1]->tok], PLANC_D_INCONSISTENT_DIMENSIONS,
                   planc_message_head_str(PLANC_D_INCONSISTENT_DIMENSIONS));
    }
    if (!p->failed && p->index_check && n->type && n->type->kind == TY_ARRAY)
    {
        index_range_warning(p, ix); /* the whole list, as the joined test (08010233) */
        ix->flags |= NF_INDEX_CHECK;
    }
    expect_punct(p, ')');
    p->ranges = saved;
    p->comma_list = saved_comma;
    ix->type = ty;
    return ix;
}

/* A component "n.name"; the parser is at the '.'. Returns the field node. *stop is set to 1 when
 * the text behind the dot is no component name and the postfix list ends there. */
static fe_node *postfix_field(parser *p, fe_node *n, int *stop)
{
    fe_node *f = node(p, N_FIELD);
    fe_type *rec = n->type;

    add(p, f, n);
    next(p);
    if (rec && rec->kind == TY_POINTER)
    {
        rec = rec->base;
    }
    if (tk(p)->kind != PLANC_TOK_IDENT && tk(p)->kind != PLANC_TOK_KEYWORD)
    {
        error_syntax(p);
        *stop = 1;
        return f;
    }
    if (tk(p)->kind == PLANC_TOK_IDENT)
    {
        /* a name that is a type is read as the type, also after the dot: a
         * component with the name of a type cannot be reached (probe DCL60:
         * "6 =: v.t1" is ILLEGAL SYNTAX "END OF STATEMENT") */
        fe_sym *ty = lookup(p, tk(p)->text);
        if (ty && ty->kind == SY_TYPE)
        {
            next(p);
            error_syntax(p);
            *stop = 1;
            return f;
        }
    }
    /* rec->forward: a pointer to a type that was never declared has no
     * components - "pp.zz" is ILLEGAL SYNTAX "ZZ" as for a record without that
     * component (probe FWD11) */
    if (rec && (rec->kind == TY_RECORD || rec->forward))
    {
        fe_sym *fy = find_in(rec->fields, tk(p)->text);
        if (fy)
        {
            sym_bind(p, tk(p), fy, 0);
        }
        tk(p);
        f->ivalue = (uint32_t)p->i; /* for messages: expr_token */
        if (!fy && tk(p)->kind == PLANC_TOK_IDENT && !lookup(p, tk(p)->text))
        {
            error_syntax(p); /* probe TYP10: "v1.zz" */
        }
        else if (!fy && p->lay->machine == 100 && lookup(p, tk(p)->text) &&
                 lookup(p, tk(p)->text)->kind == SY_CONST)
        {
            /* PLANC-100 F: a CONSTANT behind the dot (the record's component of that name
             * was dropped, declare_how) is IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD
             * COMPONENT "<name>" (probe FDKQ02). Other declared names that are no
             * component of the record are not measured on F and keep the old message. */
            error_named(p, tk(p), PLANC_D_DOT_NOT_COMPONENT);
        }
        else if (!fy)
        {
            error_named(p, tk(p), PLANC_D_NOT_DECLARED);
        }
        else
        {
            f->sym = fy;
            f->type = fy->type;
        }
    }
    else if (rec && rec->kind != TY_ERROR && rec->kind != TY_RECORD)
    {
        /* probe LEX44, "a . b" with two INTEGERs: the message names what stands
         * after the dot */
        error_named(p, tk(p), PLANC_D_DOT_NOT_RECORD);
    }
    next(p);
    return f;
}

/* PLANC-500 G, "(" behind any operand (0800F20C): the list is read with 0800E416; when it is
 * one ":" node (class 1, code 2FH, 0800F255-0800F26A) it is an array part and goes to
 * 080105EF (called at 0800F27E), otherwise to the index routine 08010075. 080105EF reads the
 * part, counts the index sets read (b.30, from 1) and compares the count with the dimension
 * count of the operand's type (word +28 of the type, 08010714-08010719); when they differ it
 * is INCONSISTENT DIMENSIONS with no name (descriptor 0800A9C8, w1 = 0, 0801071D), then the
 * expression catcher. Returns 1 when list (the read list of a "(" behind an operand whose
 * type is no array) is such a part: then the message is given, or the form is refused by
 * name. Measured on PLANC-500 G and PLANC-100 F, the same: an element of BYTES
 * "s(1)(1:3)" (dcl/K4P403), of an INTEGER ARRAY "ia(1)(1:3)" (K4P408), an INTEGER
 * data-element "n(1:3)" (K4P409). Other classes of the operand are not measured. */
static int part_of_no_array(parser *p, const planc_token *at, const fe_node *list,
                            const fe_type *ty)
{
    if (p->failed || list->nkids != 1 || !list->kids[0] || list->kids[0]->kind != N_RANGE)
    {
        return 0;
    }
    if (class_of(ty) != C_INT)
    {
        fe_refuse(p->res, at,
                  "an array part \"(a : b)\" behind a value that is no INTEGER or BYTE "
                  "(PLANC-500 G 080105EF, INCONSISTENT DIMENSIONS by the dimension count of "
                  "the type): not measured for this type");
        p->failed = 1;
        return 1;
    }
    error_text(p, at, PLANC_D_INCONSISTENT_DIMENSIONS,
               planc_message_head_str(PLANC_D_INCONSISTENT_DIMENSIONS));
    return 1;
}

/* What may follow a name or another operand directly: index lists and components. */
static fe_node *parse_postfix(parser *p, fe_node *n)
{
    if (p->no_postfix)
    { /* the operand of ADDR: the name alone */
        p->no_postfix = 0;
        return n;
    }
    for (;;)
    {
        if (is_punct(p, '(') && n->type && n->type->kind == TY_POINTER && p->lay->machine == 100)
        {
            /* PLANC-100 F: an index list behind a pointer ("ip(2)", "(ADDR ia)(2)",
             * "ADDR ia(2)", "ADDR n(2)") is read up to its first index; when that index
             * has no fault, it is MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION, and the
             * rest of the statement is not read: "ADDR ia(2,3,4)" and "ADDR ia(2)(3)" give
             * that one message, a statement behind ";" or on the next line is read again
             * (probes FADP01-FADP13, FDCL50, FADQ01-FADQ04, FADQ09-FADQ11 of
             * tests/oracle100-fe). A fault in the index is given instead ("ADDR ia(zz)" is
             * ILLEGAL SYNTAX "ZZ", FADQ08). */
            const planc_token *at;
            next(p);
            at = tk(p);
            parse_expr(p, 2);
            error_text(p, at, PLANC_D_MORE_SUBSCRIPTS, planc_message_text(PLANC_D_MORE_SUBSCRIPTS));
            while (!is_eos(p))
            {
                next(p);
            }
            return n;
        }
        if (is_punct(p, '(') && n->type && n->type->kind == TY_ARRAY)
        {
            n = postfix_index(p, n);
        }
        else if (is_punct(p, '(') && n->kind == N_INDEX && n->type && !p->failed)
        {
            /* "(" behind an indexed element that is no array: a part is the check of
             * part_of_no_array (dcl/K4P403, K4P408); an index list there is not measured */
            const planc_token *at = tk(p);
            fe_node *list = node(p, N_BLOCK);
            parse_list(p, list, 1);
            if (!part_of_no_array(p, at, list, n->type) && !p->failed)
            {
                fe_refuse(p->res, at,
                          "an index list behind an indexed element that is no array (PLANC-500 "
                          "G 08010075): not measured");
                p->failed = 1;
            }
            return n;
        }
        else if (is_punct(p, '(') && n->type && n->type->kind == TY_ROUTINE)
        {
            /* a routine reached through a pointer is called with its parameters after
             * it: IND(rp)(42) (R-074; probe GEN29) */
            fe_node *call = node(p, N_CALL);
            add(p, call, n);
            parse_args(p, call);
            call->type = n->type->out;
            n = call;
        }
        else if (is_punct(p, '.'))
        {
            int stop = 0;
            n = postfix_field(p, n, &stop);
            if (stop)
            {
                return n;
            }
        }
        else
        {
            break;
        }
    }
    return n;
}

/* Reads the file of monitor call names the first time it is needed. mon_names_state becomes 1
 * when the file was read and 2 when it was not there. */
static void mon_names_load(parser *p)
{
    planc_result *res = p->res;
    size_t i;

    if (p->mon_names_state == 0)
    {
        planc_source *src = res->opt.include ? res->opt.include(res->opt.include_user,
                                                                "(SYSTEM)MON-CALL-NAMES:DATA")
                                             : NULL;
        p->mon_names_state = 2;
        if (src)
        {
            char *copy = fe_alloc(res, src->len + 1);
            for (i = 0; i < src->len; i++)
            {
                copy[i] = (char)(src->text[i] & 0x7f);
            }
            copy[src->len] = 0;
            p->mon_names = copy;
            p->mon_names_len = src->len;
            p->mon_names_state = 1;
            planc_source_free(src);
        }
    }
}

/* Looks the name want (n characters) up in the table of names: a line with the same name, else
 * the one line whose name starts with it. Returns 1 and the number in *pnumber when found. */
static int mon_names_find(const parser *p, const char *want, size_t n, uint32_t *pnumber)
{
    size_t at;
    int found = 0;
    int prefixes = 0;
    uint32_t number = 0;
    uint32_t prefix_number = 0;

    for (at = 0; n && at < p->mon_names_len && !found;)
    {
        const char *line = p->mon_names + at;
        const char *nm;
        size_t len = 0;
        size_t k = 0;
        size_t nlen;
        uint32_t v = 0;
        while (at + len < p->mon_names_len && line[len] != '\n' && line[len] != '\r')
        {
            len++;
        }
        at += len;
        while (at < p->mon_names_len && (p->mon_names[at] == '\n' || p->mon_names[at] == '\r'))
        {
            at++;
        }
        while (k < len && line[k] >= '0' && line[k] <= '7')
        {
            v = (v * 8) + (uint32_t)(line[k++] - '0');
        }
        if (k == 0 || k >= len || line[k] != ' ')
        {
            continue; /* not a line of the table */
        }
        while (k < len && line[k] == ' ')
        {
            k++;
        }
        nm = line + k;
        nlen = len - k;
        while (nlen && nm[nlen - 1] == ' ')
        {
            nlen--;
        }
        if (nlen < n || memcmp(nm, want, n) != 0)
        {
            continue;
        }
        if (nlen == n)
        {
            found = 1;
            number = v;
        }
        else if (!prefixes++)
        {
            prefix_number = v;
        }
    }
    if (!found && prefixes == 1)
    {
        found = 1;
        number = prefix_number;
    }
    *pnumber = number;
    return found;
}

/* MONITOR_CALL('name', ...): the name of a monitor call in place of its number (RM
 * 8750-8760). The real compiler does not know the names itself: it reads them from a file
 * on user SYSTEM, MON-CALL-NAMES:DATA, which comes with the SINTRAN III Monitor Call
 * Package (ND-210913). Here the file is asked for the way an $INCLUDE file is, under the
 * name "(SYSTEM)MON-CALL-NAMES:DATA".
 *
 * The file is text, one name on a line: three octal digits, a blank, the name -
 *     002 OUTBT
 *     002 OUTBYTE
 * with bit 7 of the characters used as a parity bit.
 *
 * How a name is found, measured on PLANC-500 G (probes BE30, BE31, BE32;
 * docs/measurements/backend-2026-10-11.md 1.19): the name written is put into upper case
 * and blanks at its end are dropped. A line whose name is the same gives the number. If
 * there is none, the name may be the start of exactly ONE name in the file ('OutByt',
 * 'LEA'); the start of two or more is no name ('Out', also 'XM' although XMSG and
 * XMSGFUNCTION are the same call). The names in the file are compared as they stand:
 * "UELogin" in the file is never found, 'UELOGIN' is no name and 'UELO' is UELOG.
 *
 * Changes the string node into a number node and returns 1, or gives the real
 * compiler's message and returns 0.
 *
 * Must stay in step with find_include in src/planc/driver/planc.c, which turns the name asked
 * for here into the file MON-CALL-NAMES.DATA in a directory given with -I; a copy of ND's
 * file lies in tests/corpus/include and beside the probes. Without the file every name
 * form is THE MON-CALL-NAMES FILE WAS NOT FOUND, as in the real compiler (probe BE29 as
 * first run).
 *
 * Limits: a name longer than 63 characters is "no name" here (the buffer `want`); what
 * the real compiler does with one is not measured. Only a string LITERAL as the first parameter
 * is a name: a BYTES data-element there is taken as a parameter by the real compiler, with no
 * number at all (probe BE30 line 11), and the lowering refuses it. What the call itself
 * becomes - a call of the library routine #MON_P, not a pass-through to the monitor - is
 * in src/planc/fe/lower.c and docs/measurements/backend-2026-10-11.md 1.19. */
static int monitor_call_name(parser *p, fe_node *name)
{
    const planc_token *t = &p->t[name->tok];
    char want[64];
    size_t n = 0;
    size_t i;
    int found;
    uint32_t number = 0;

    mon_names_load(p);
    if (p->mon_names_state != 1)
    {
        error_text(p, t, PLANC_D_MON_NAMES_NOT_FOUND,
                   planc_message_text(PLANC_D_MON_NAMES_NOT_FOUND));
        return 0;
    }
    for (i = 0; i < t->text_len && n < sizeof want - 1; i++)
    {
        char c = t->text[i];
        want[n++] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
    }
    if (i < t->text_len)
    {
        n = 0; /* longer than any name: no name */
    }
    while (n && want[n - 1] == ' ')
    {
        n--;
    }
    want[n] = 0;

    found = mon_names_find(p, want, n, &number);
    if (!found)
    {
        error_text(p, t, PLANC_D_INVALID_MON_NAME, planc_message_text(PLANC_D_INVALID_MON_NAME));
        return 0;
    }
    name->kind = N_INT;
    name->ivalue = number;
    name->type = &p->ty_int;
    return 1;
}

/* NEW of an array type with "(" behind it (PLANC-500 G, the NEW reader 0800EF74): when the
 * type from 080108B5 is of class 9 (0800F01A; an INTEGER ARRAY, dcl/K4P404) the "(" is asked
 * for (0800C67E), one expression is read (0800E416) and 080105EF wants it to be a ":" node
 * (class 1, operation code 2FH at 08010629); each end then goes through the index check
 * 0800FEC8. Anything else is the ERROR ILLEGAL SYNTAX named by the node's entry (descriptor
 * 0800A9BC at 08010667, raiser 0800500A) and the error goes up to the expression catcher:
 * "(5)" gives "" (a constant's entry has no name, dcl/K4P405), "(n)" gives "N" (K4P406),
 * "(n + 1)" gives "+" (K4P407); traced on G (08010665 reached in all three), equal on
 * PLANC-100 F. More than one index set, and other operand kinds, are not measured. */
static void new_index_set_check(parser *p, const fe_node *call, uint32_t first)
{
    const fe_node *set = call->kids[first];
    char buf[160];
    if (call->nkids != first + 1 || !set)
    {
        fe_refuse(p->res, &p->t[call->tok],
                  "NEW of an array type with more than one index set (PLANC-500 G 0800F023: "
                  "not measured)");
        p->failed = 1;
        return;
    }
    if (set->kind == N_RANGE)
    {
        return;
    }
    if (set->kind == N_NAME)
    {
        error_named(p, &p->t[set->tok], PLANC_D_ILLEGAL_SYNTAX);
        return;
    }
    if (set->kind == N_BINARY)
    {
        error_named(p, &p->t[set->tok], PLANC_D_ILLEGAL_SYNTAX);
        return;
    }
    if (set->kind == N_INT)
    {
        planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 0, "", NULL);
        error_text(p, &p->t[set->tok], PLANC_D_ILLEGAL_SYNTAX, buf);
        p->failed = 1;
        return;
    }
    fe_refuse(p->res, &p->t[set->tok],
              "NEW of an array type with an index set of this kind (PLANC-500 G 080105EF: not "
              "measured)");
    p->failed = 1;
}

/* NEW data-type [ ( index-set ... ) ] [ IN int-array ] (RM 5866-5876); the word NEW has been
 * read. */
static fe_node *prefix_new_call(parser *p, fe_node *call, const planc_token *name)
{
    fe_node *tn = node(p, N_TYPE);
    int paren = is_punct(p, '(') && peek1(p)->kind != PLANC_TOK_EOF;
    if (paren)
    {
        next(p);
    }
    tn->type = parse_type(p);
    add(p, call, tn);
    if (p->failed && !paren && is_op(p, PLANC_OP_STORE))
    {
        /* "new =: n": the bad word is the store operator itself, so nothing is stored
         * and the statement also gets the warning (probes STN04, STJ33, STE38, STG05;
         * "new + 1 =: n" gets the error alone, STK33) */
        diag_at(p, name, PLANC_SEV_WARNING, PLANC_D_NO_STORE, planc_message_text(PLANC_D_NO_STORE));
    }
    if (p->failed && paren && (tk(p)->kind == PLANC_TOK_IDENT || tk(p)->kind == PLANC_TOK_INT))
    {
        /* "new(m) =: n", "new(5) =: n": the word that is no type is given up after its
         * ILLEGAL SYNTAX, the bracket is closed, and the result - a pointer to nothing -
         * is stored: ILLEGAL DATA TYPE with the target (probes STN01-STN03, STL33,
         * STE39) */
        fe_type *pt = new_type(p, TY_POINTER);
        p->failed = 0;
        next(p);
        expect_punct(p, ')');
        pt->base = &p->ty_err;
        pt->of_error = 1;
        call->type = pt;
        return call;
    }
    if (is_punct(p, '('))
    {
        uint32_t first = call->nkids;
        parse_list(p, call, 1); /* index sets */
        if (!p->failed && !paren && tn->type && tn->type->kind == TY_ARRAY &&
            call->nkids > first)
        {
            new_index_set_check(p, call, first);
            if (p->failed)
            {
                return call;
            }
        }
    }
    if (paren)
    {
        expect_punct(p, ')');
    }
    if (tk(p)->kind == PLANC_TOK_IDENT && strcmp(tk(p)->text, "IN") == 0)
    {
        next(p);
        add(p, call, parse_expr(p, 12));
    }
    {
        fe_type *pt = new_type(p, TY_POINTER);
        pt->base = tn->type;
        call->type = pt;
    }
    return call;
}

/* ADDR of a routine or of a component named alone: the routine itself, not a call of it
 * (R-077). Returns 1 when the name was taken. */
static int addr_of_name(parser *p, fe_node *call)
{
    fe_sym *target = lookup(p, tk(p)->text);
    fe_node *arg;
    if (!(target && (target->kind == SY_ROUTINE || target->kind == SY_COMPONENT)))
    {
        return 0;
    }
    /* a component named alone is taken here without a message (probe
     * DCL43, line 15); what the address is, is not measured - the
     * lowering refuses it */
    arg = node(p, N_NAME);
    arg->sym = target;
    next(p);
    add(p, call, arg);
    if (target->kind == SY_COMPONENT)
    {
        fe_type *pt = new_type(p, TY_POINTER);
        pt->base = target->type;
        call->type = pt;
    }
    return 1;
}

/* "ADDR ia(2)": the "(" and the expression behind it are taken without a
 * message and without the ")" they would need - "ADDR ia(2" alone is no error -
 * so a ")" is left over, and the statement list says ILLEGAL SYNTAX ")" (probes
 * DCL50, ADP01, ADP04, ADP09, ADP11-ADP13). How the real compiler reads them is
 * not known; a comma inside is not built (ADP02, ADP10). */
static void addr_paren_tail(parser *p)
{
    next(p);
    if (!is_punct(p, ')') && !is_eos(p))
    {
        size_t k;
        int commas = 0;
        parse_expr(p, 1);
        /* a list on the left of the second comma is ILLEGAL DATA TYPE "," and nothing
         * else (probe ADP10); one comma is the pair of probe ADP02, which the statement
         * list reads */
        for (k = p->i; commas < 2 && p->t[k].kind != PLANC_TOK_EOS &&
                       p->t[k].kind != PLANC_TOK_EOF &&
                       !(p->t[k].kind == PLANC_TOK_PUNCT && p->t[k].sub == ')');
             k++)
        {
            if (p->t[k].kind == PLANC_TOK_PUNCT && p->t[k].sub == ',' && ++commas == 2)
            {
                p->failed = 0;
                error_named(p, &p->t[k], PLANC_D_ILLEGAL_DATA_TYPE);
                while (!is_eos(p))
                {
                    next(p);
                }
            }
        }
    }
}

/* The type of ADDR arg: a pointer to the type of the operand. */
static void addr_result_type(parser *p, fe_node *call, const fe_node *arg)
{
    if (arg && arg->type == &p->ty_err && arg->kind == N_NAME)
    {
        /* the address of a data-element of the error type fits no pointer: a store of
         * it is ILLEGAL DATA TYPE "<target>" (tutorial-like probe FUSE01 line 27) */
        fe_type *pt = new_type(p, TY_POINTER);
        pt->base = &p->ty_err;
        pt->of_error = 1;
        call->type = pt;
    }
    else if (arg && arg->type && arg->type->kind != TY_ERROR)
    {
        fe_type *pt = new_type(p, TY_POINTER);
        pt->base = arg->type;
        call->type = pt;
    }
}

/* Gives INVALID ARRAY FOR INISTACK INVOCATION when the INISTACK argument is no array. The
 * real compiler checks it as soon as the name is read, so the message stands before whatever
 * is left of the statement. Returns 1 when it gave the error. Defined with check_inistack. */
static int inistack_array_error(parser *p, const fe_node *arg);

/* INISTACK after the first statement of the main program (probes STI03, STI07, STJ16, STM02,
 * STM04-STM07, STM09, STM11; the word declared again or not, the same). The word has been
 * read. The array is a name, with or without brackets round it:
 *   - "=:", a number or the end of the statement instead of the array: four messages, EXPECTS
 *     "(" and ILLEGAL SYNTAX with the token, ILLEGAL SYNTAX again, EXPECTS ")" and then INVALID
 *     ARRAY with the word INISTACK (STI03, STI07, STJ16, STM02, STM06);
 *   - brackets: the name is read, ")" is asked for at the token behind it (EXPECTS ")" ILLEGAL
 *     SYNTAX with that token, STM07, STM09), the array is checked, and what is left of the
 *     statement is read as it stands ("(stack, n)" leaves ", n)": ILLEGAL SYNTAX ",");
 *   - an element of an array, "stack(0)": the array is taken and the statement gets EXPRESSION
 *     DOES NOT STORE A VALUE (STM04). Only this one shape of an element is measured.
 * Signs are INVALID ARRAY with the sign (STK16, STM08): the caller has them. */
static fe_node *prefix_inistack(parser *p, fe_node *call, const planc_token *name)
{
    int bracket = is_punct(p, '(');
    fe_node *arg;
    char buf[200];

    if (name != p->stmt && is_punct(p, ')'))
    {
        /* the word as a value in a list, "OUTPUT(1,'I4',inistack)": ILLEGAL SYNTAX with the
         * word itself, whether it is declared again or not (probes STI11, STI13). Only the
         * bracket behind it is measured. */
        planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 100, tok_name(name), NULL);
        error_text(p, name, PLANC_D_ILLEGAL_SYNTAX, buf);
        return call;
    }
    /* A name that is not declared is one more such token: "INISTACK stack" with stack
     * never declared gives the same four messages with "STACK" (PLANC-500 G 2026-12-11,
     * probe dcl/STI16; and the INISTACK of exp/QF44, where the declaration of stack was
     * lost) */
    if (!bracket && (tk(p)->kind == PLANC_TOK_INT || tk(p)->kind == PLANC_TOK_EOS ||
                     tk(p)->kind == PLANC_TOK_EOF ||
                     (tk(p)->kind == PLANC_TOK_IDENT && !lookup(p, tk(p)->text)) ||
                     (tk(p)->kind == PLANC_TOK_OP && tk(p)->sub == PLANC_OP_STORE)))
    {
        const planc_token *at = tk(p);
        if (p->lay->machine != 100 && (p->routine_mods & (MOD_SPECIAL | MOD_NATIVE)))
        {
            /* 08007B95 would give its warning (08007C14) between EXPECTS ")" and INVALID
             * ARRAY, with the symbol read again at 08007BD6: not measured */
            fe_refuse(p->res, at,
                      "INISTACK with no array in a SPECIAL or NATIVE routine (PLANC-500 G "
                      "08007B95): not measured");
            p->failed = 1;
            return call;
        }
        error_expects(p, "(");
        error_syntax(p);
        expects_text(buf, sizeof buf, ")", tok_name(at));
        error_text_at_force(p, at, PLANC_D_EXPECTS, buf);
        planc_message_put(PLANC_D_INISTACK_ARRAY, buf, sizeof buf, 100, tok_name(name), NULL);
        error_text_at_force(p, name, PLANC_D_INISTACK_ARRAY, buf);
        return call;
    }
    if (bracket)
    {
        next(p);
    }
    arg = parse_expr(p, 15);
    add(p, call, arg);
    if (bracket)
    {
        expect_punct(p, ')');
    }
    if (!p->failed && arg && p->lay->machine != 100 &&
        (p->routine_mods & (MOD_SPECIAL | MOD_NATIVE)))
    {
        /* The INISTACK reader 08007B95, after the name and its brackets: when the routine
         * 08008E68 is SPECIAL (bit 40H of byte +31, 08007BFB) or NATIVE (bit 2, 08007C0C)
         * it gives WARNING ILLEGAL SYNTAX "<the name>" (descriptor 08009CC4, warning path
         * 080050C9) and goes on to the array checks (08007C2C). Probes dcl/K4P125 (SPECIAL),
         * K4P127 (NATIVE), K4P129 (both, "(stack)": one warning); DOMAIN gives none
         * (K4P128). PLANC-100 F gives no warning (K4P125 in tests/oracle100-fe). Measured for
         * a plain name only. */
        if (arg->kind != N_NAME)
        {
            fe_refuse(p->res, &p->t[arg->tok],
                      "INISTACK with no plain name in a SPECIAL or NATIVE routine (PLANC-500 G "
                      "08007B95): not measured");
            p->failed = 1;
            return call;
        }
        {
            char wbuf[160];
            const planc_token *at = &p->t[arg->tok];
            planc_message_put(PLANC_D_ILLEGAL_SYNTAX, wbuf, sizeof wbuf, 100, tok_name(at), NULL);
            diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_ILLEGAL_SYNTAX, wbuf);
        }
    }
    if (!p->failed && arg && !inistack_array_error(p, arg) && arg->kind == N_INDEX && arg->nkids &&
        arg->kids[0] && arg->kids[0]->kind == N_NAME && class_of(arg->kids[0]->type) == C_ARR)
    {
        diag_no_store(p, name);
    }
    return call;
}

/* A routine with one parameter: name operand. The word has been read. */
static fe_node *prefix_one_param(parser *p, fe_node *call, const fe_sym *y,
                                 const planc_token *name)
{
    fe_node *arg;
    /* ADDR of a routine is the routine itself, not a call of it (R-077) */
    int is_addr = y->std && strcmp(y->key, "ADDR") == 0;
    if (is_addr && tk(p)->kind == PLANC_TOK_IDENT)
    {
        if (addr_of_name(p, call))
        {
            return call;
        }
        /* ADDR takes the name alone; an index list or a component after it is
         * applied to the address: "ADDR n1.cnt" is "(ADDR n1).cnt", the component
         * itself, and "ADDR(n1.cnt)" is the address of the component (probes DCL41,
         * DCL44; "ADDR ia(2)" is an error, probe DCL50). This looks like a slip in
         * the parser and is the measured rule: do not let ADDR take a whole operand.
         * Open (BUGS.md B2): for "ADDR ia(2) =: ip" the real compiler gives ONE
         * message, ILLEGAL SYNTAX ")"; ours ends the statement after "ADDR ia" and
         * reports the store "(2) =: ip". How the real compiler reads the "(" there
         * is not known (DCL50 is in tests/oracle/TEXT-OPEN). */
        p->no_postfix = 1;
    }
    if (y->std && strcmp(y->key, "INISTACK") == 0 &&
        (is_op(p, PLANC_OP_PLUS) || is_op(p, PLANC_OP_MINUS)))
    {
        /* INISTACK followed by a sign: the sign is taken as the array and is not one,
         * and the rest of the statement is dropped (probes STK16, STM08; the same
         * with the word not declared and declared again, STI05, STI08) */
        error_named(p, tk(p), PLANC_D_INISTACK_ARRAY);
        while (!is_eos(p))
        {
            next(p);
        }
        return call;
    }
    if (y->std && strcmp(y->key, "INISTACK") == 0)
    {
        return prefix_inistack(p, call, name);
    }
    if (y->std && strcmp(y->key, "IND") == 0 && is_punct(p, '('))
    {
        /* IND with its operand in brackets: what follows the closing bracket belongs to
         * the result of IND - "IND(rp).cb" is (IND(rp)).cb, and "IND(r).pc" with r a
         * record is ILLEGAL DATA TYPE "ONE", not IND(r.pc). Measured on PLANC-100 F and
         * PLANC-500 G, probes IP1, DP2 and DP3 of tests/oracle100 (BUGS.md nd100 D16).
         * Without brackets IND takes the name alone (below). */
        next(p);
        arg = parse_expr(p, 2);
        expect_punct(p, ')');
    }
    else
    {
        if (y->std && strcmp(y->key, "IND") == 0 && tk(p)->kind == PLANC_TOK_IDENT)
        {
            /* IND without brackets takes the name alone, as ADDR does: a component or an
             * index list after it is applied to the result. "IND p.f" with p a record
             * pointer is (IND p).f (prints the component), "IND r.pc" with r a record is
             * ILLEGAL DATA TYPE "REC", "IND ap(2)" with ap a pointer array is ILLEGAL DATA
             * TYPE "" (PLANC-500 G, probes QK03, QK36, QK37 of tests/oracle/exp). */
            p->no_postfix = 1;
        }
        p->in_addr = is_addr; /* the address of a data-element of the error type is no error */
        arg = parse_expr(p, y->prio + 1);
        p->in_addr = 0;
    }
    p->no_postfix = 0;
    add(p, call, arg);
    if (is_addr && is_punct(p, '(') && !p->failed &&
        !(p->lay->machine == 100 && peek1(p)->kind != PLANC_TOK_EOS &&
          !(peek1(p)->kind == PLANC_TOK_PUNCT && peek1(p)->sub == ')')))
    {
        /* PLANC-100 F: only "ADDR ia()" comes here (ILLEGAL SYNTAX ")", probe FADQ06);
         * an index list behind ADDR name is an index of the pointer ADDR gives, read
         * by parse_postfix (probes FADP01 to FADP13, FDCL50, FADQ02) */
        addr_paren_tail(p);
        return call;
    }
    if (is_addr)
    {
        addr_result_type(p, call, arg);
        return parse_postfix(p, call);
    }
    if (y->std && strcmp(y->key, "IND") == 0 && arg && arg->type && arg->type->kind == TY_POINTER)
    {
        call->type = arg->type->base;
        if (p->lay->machine == 100 && is_punct(p, '(') &&
            (class_of(call->type) == C_INT || class_of(call->type) == C_BOOL ||
             class_of(call->type) == C_ENUM || class_of(call->type) == C_REAL))
        {
            /* PLANC-100 F: an index list behind IND(ip) whose target is no array is read
             * as a list and then the statement gets ILLEGAL DATA TYPE without a name, as
             * "3 =: n(2)" does (probes FADQ12, FADQ07 and the K5 round of 2026-12-11:
             * "IND(ip)(zz)" and "IND(ip)(2,zz)" give ILLEGAL SYNTAX "ZZ" alone, "IND(ip) (2"
             * EXPECTS ")" then the message, "n2 + IND(ip)(2)" and "IND(ip)(2).x" the message
             * alone). Measured for an INTEGER target only; G not measured. */
            fe_node *scratch = node(p, N_BLOCK);
            parse_list(p, scratch, 0);
            error_text(p, name, PLANC_D_ILLEGAL_DATA_TYPE,
                       planc_message_head_str(PLANC_D_ILLEGAL_DATA_TYPE));
            return call;
        }
        return parse_postfix(p, call);
    }
    if (y->std && strcmp(y->key, "IND") == 0 && arg && !p->failed &&
        class_of(arg->type) != C_UNKNOWN)
    {
        /* IND of something that is no pointer: the message names the type of the
         * operand (probe TYP12: "IND i" is ILLEGAL DATA TYPE "INTEGER") */
        type_named_message(p, name, PLANC_SEV_ERROR, arg, arg->type);
    }
    else if (y->std)
    {
        check_std(p, call, name);
    }
    else
    {
        check_user_call(p, call, name, 0);
    }
    return call;
}

/* The checks on a call whose parameters were read by parse_args. */
static void prefix_args_checks(parser *p, fe_node *call, const fe_sym *y, const planc_token *name)
{
    if (y->std && !p->failed &&
        (((strcmp(y->key, "OUTPUT") == 0 || strcmp(y->key, "INPUT") == 0) && call->nkids != 3) ||
         (strcmp(y->key, "BIT") == 0 && call->nkids != 2) ||
         (strcmp(y->key, "OPEN") == 0 && call->nkids == 1)))
    {
        /* three parameters for OUTPUT and INPUT (the formatted and the random forms both
         * have three), two for BIT; 0, 1, 2, 4 and 5 for OUTPUT, 2 and 4 for INPUT, 1 and 3
         * for BIT are INVALID PARAMETER LIST (probes PRM01-PRM08, ENM04, T0408) */
        error_named(p, name, PLANC_D_INVALID_PARAMETER_LIST);
    }
    else if (y->std && !p->failed && strcmp(y->key, "OUTPUT") == 0 && call->nkids == 3 &&
             call->kids[2] && class_of(call->kids[2]->type) == C_ENUM)
    {
        /* the value of an enumeration type is not written, with 'I4' or 'A' (probes OUT01,
         * OUT07, T0709); an INTEGER, a REAL and a BOOLEAN are, with the formats tried */
        error_named(p, name, PLANC_D_ILLEGAL_DATA_TYPE);
    }
    else if (y->std && !p->failed && strcmp(y->key, "OUTPUT") == 0 && call->nkids == 3 &&
             swallowed_list(call->kids[2]))
    {
        /* "OUTPUT(1,'I7',NOT i, j)": the value is the list NOT (i, j) (probe XN37) */
        error_named(p, name, PLANC_D_ILLEGAL_DATA_TYPE);
    }
    if (!y->std)
    {
        check_user_call(p, call, name, 0);
    }
    if (y->std && strcmp(y->key, "INPUT") == 0 && call->nkids >= 3 && call->kids[2] &&
        call->kids[2]->kind == N_NAME && call->kids[2]->sym && call->kids[2]->sym->formal &&
        call->kids[2]->sym->type && call->kids[2]->sym->type->kind == TY_INTEGER &&
        !(call->kids[2]->sym->type->access & ACC_WRITE) && !p->failed)
    {
        /* INPUT into an INTEGER value parameter: ILLEGAL DATA TYPE "INPUT" (probe
         * tests/oracle/be IN03 on PLANC-500 G; BUGS.md T1). Until 2026-10-14 ours
         * refused it in the lowering with another text. A WRITE parameter, a BYTES
         * parameter and the ND-100 are not measured and stay refused there. */
        error_named(p, name, PLANC_D_ILLEGAL_DATA_TYPE);
    }
    if (y->std && (strcmp(y->key, "OUTPUT") == 0 || strcmp(y->key, "INPUT") == 0) && call->nkids == 3 &&
        call->kids[1] && call->kids[1]->kind != N_STRING && call->kids[2] &&
        call->kids[2]->type && call->kids[2]->type->kind == TY_ARRAY &&
        call->kids[2]->type->base && call->kids[2]->type->base->kind == TY_INTEGER &&
        call->kids[1]->type && call->kids[1]->type->kind != TY_ARRAY && !p->failed)
    {
        /* OUTPUT / INPUT with a record number of an INTEGER ARRAY: PLANC-100 F and PLANC-500 G
         * both give ILLEGAL DATA TYPE "OUTPUT" / "INPUT" on the line of the call (probes
         * tests/oracle100 FO5 and tests/oracle/file FI12; BUGS.md nd100 D47). Arrays of other
         * element types were not measured; on the ND-100 the lowering refuses them by name. */
        error_named(p, name, PLANC_D_ILLEGAL_DATA_TYPE);
    }
    if (y->std && strcmp(y->key, "MONITOR_CA") == 0 && call->nkids && call->kids[0] &&
        call->kids[0]->kind == N_STRING && !p->failed)
    {
        monitor_call_name(p, call->kids[0]);
    }
}

/* A call of a routine that takes no in-value, written where an operand may stand.
 *   no parameter      name
 *   one parameter     name operand      - the parentheses are optional (R-054), so "(x)" is
 *                                         just a parenthesised operand
 *   more              name ( a , b ... )
 */
/* 1 when a name stands anywhere in the tree `n`. */
static int tree_has_name(const fe_node *n)
{
    uint32_t k;
    if (!n)
    {
        return 0;
    }
    if (n->kind == N_NAME)
    {
        return 1;
    }
    for (k = 0; k < n->nkids; k++)
    {
        if (tree_has_name(n->kids[k]))
        {
            return 1;
        }
    }
    return 0;
}

/* MININDEX(array, dimension) and MAXINDEX, once read (`call`: the array and the dimension).
 * PLANC-500 G, the reader 0800E9F0: "(", the array (0800E416, class 9 by 0800B455), ",", the
 * dimension (class 4), ")"; then the node of the dimension: a class other than 2 (no constant,
 * 0800EA91-0800EA98) gives UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME "<name>" (descriptor
 * 0800A508), a constant below 1 or above the dimension count +28 of the array's type
 * (0800EAB8-0800EACC) INCONSISTENT DIMENSIONS "<name>" (descriptor 0800A514), both through
 * 0800500A with the name of the dimension's node. That name, measured: a variable gives its own
 * name ("I", probe dcl/K4P169; in brackets too, (i) K4P179), a sum or difference with a
 * variable in it its operator ("+", K4P175 i+1, K4P177 1+i; "-", K4P180 i-1), a constant "" - a number, -1, 1+1, 1-1 (K4P167, K4P168, K4P172-K4P174). The
 * dimension count: 1 for INTEGER ARRAY, 2 for INTEGER ARRAY ARRAY (K4P171: 3 is refused); in
 * an IF condition too (K4P178). The error goes to the expression's catcher (0800E41E): the rest
 * of the statement is skipped, nothing more said. PLANC-100 F gives the same for every probe
 * (tests/oracle100-fe). Checked here only for a name of an array data-element (no parameter)
 * and an integer dimension, the array operand in any other form is left as before; a named
 * constant gives its own name (below); a dimension that is no constant other than a variable,
 * a sum or a difference is not measured and refused by name. */
static void index_bound_check(parser *p, fe_node *call)
{
    fe_node *arr;
    fe_node *dim;
    const fe_type *t;
    int32_t v = 0;
    int32_t ndims = 0;
    const planc_token *at;
    planc_diag_id id;
    char buf[300];
    if (p->failed || call->nkids != 2)
    {
        return;
    }
    arr = call->kids[0];
    dim = call->kids[1];
    if (!arr || !dim || arr->kind != N_NAME || !arr->sym || arr->sym->kind != SY_VAR ||
        arr->sym->formal || !arr->type || arr->type->kind != TY_ARRAY || !dim->type || dim->type->kind != TY_INTEGER)
    {
        return;
    }
    for (t = arr->type; t && t->kind == TY_ARRAY; t = t->base)
    {
        ndims++;
    }
    if (eval(p->lay, dim, &v) == 1)
    {
        /* A named constant keeps its name in the node: INCONSISTENT DIMENSIONS "C2" (K4P274,
         * c2 = 2), "C0" (K4P276), "C3" in brackets (K4P279); a sum of a named constant and a
         * number is worked out into a node with no name: "" (K4P277, c1+1). In range, no
         * message (K4P275, K4P278). Equal on G and F. Other shapes with a constant name in
         * them are not measured. */
        int named = dim->kind == N_NAME;
        if (!named && tree_has_name(dim) &&
            !(dim->kind == N_BINARY && (dim->op == PLANC_OP_PLUS || dim->op == PLANC_OP_MINUS)))
        {
            fe_refuse(p->res, &p->t[dim->tok],
                      "a named constant inside a dimension of MININDEX or MAXINDEX, other than "
                      "alone or in a sum or a difference: not measured");
            p->failed = 1;
            return;
        }
        if (v >= 1 && v <= ndims)
        {
            return;
        }
        id = PLANC_D_INCONSISTENT_DIMENSIONS;
        at = &p->t[dim->tok];
        planc_message_put(id, buf, sizeof buf, 100, named ? tok_name(at) : "", NULL);
    }
    else if ((dim->kind == N_NAME && dim->sym && dim->sym->kind == SY_VAR) ||
             (dim->kind == N_BINARY && (dim->op == PLANC_OP_PLUS || dim->op == PLANC_OP_MINUS)))
    {
        id = PLANC_D_UNABLE_TO_EVALUATE_NAMED;
        at = &p->t[dim->tok];
        planc_message_put(id, buf, sizeof buf, 100, tok_name(at), NULL);
    }
    else
    {
        fe_refuse(p->res, &p->t[dim->tok],
                  "a dimension of MININDEX or MAXINDEX that is no constant, other than a "
                  "variable, a sum or a difference: not measured");
        p->failed = 1;
        return;
    }
    error_text(p, at, id, buf);
    while (tk(p)->kind != PLANC_TOK_EOS && tk(p)->kind != PLANC_TOK_EOF && !stops_catcher(tk(p)))
    {
        next(p);
    }
}

/*
 * THE EXPANSION OF AN INLINE ROUTINE (PLAN.md row K4; probes tests/oracle/dcl K4P222,
 * K4P223, K4P358-K4P366, the same messages on PLANC-500 G and PLANC-100 F)
 *
 * Measured: the body of an INLINE routine gives no message at its declaration, not even
 * NOT PREVIOUSLY DECLARED or ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN (K4P360, K4P358,
 * K4P363). At every invocation the body is read again and its messages come then, once per
 * invocation, on the line of the invocation, with the INLINE routine's name behind the line
 * ("7/R1", K4P359, K4P363). Read in G: the expansion 08007D92 keeps the words of the routine
 * being compiled (08008E84, 08008E48, 08008E68, 08008F44, 08008E7C, 08008E80, 08008E88,
 * 08008E78, 08008F40, 08008F3C), sets the parse state 08008E34 to 3 (08007E7D), pushes a
 * source of kind 1 (08007E8B-08007E8F, through 08001CBC) and reads the body with the
 * statement list of a routine body (08004620, 08007FEC).
 *
 * An INLINE routine invoked while such a body is read (the source kind word 080073C4 is 1,
 * 08007DB2) is ERROR ILLEGAL INLINE INVOCATION (descriptor 08009D20) on the line of the
 * outermost invocation, named by the INLINE routine being expanded (K4P222 "10/R2",
 * K4P365 "13/R4" for r3 -> r4 -> r2 -> r1, K4P361 "8/R1" for r1 in its own body, K4P362
 * from a PROGRAM). After it neither real compiler finishes: G stops on ASSERT VIOLATION AT
 * 01000016001, F prints no summary line; K4P366 (the invocation inside an IF of the body)
 * gives one more message first, MISSING KEYWORD on the ENDROUTINE of the invoking routine,
 * still named R2. Ours stops the compile after the message (stop_as_the_real_compiler) and
 * does not give that last message (docs/real-compiler-faults.md).
 *
 * How ours does it: the body tokens of the declaration (inline_from .. inline_to, from the
 * end of the heading to the ENDROUTINE) are copied in behind the invocation with the line of
 * the invocation, read as a routine body in a scope of their own with the formal names, and
 * taken out again. The state of the statement being read is put back as it was, except what
 * a body leaves for good in the real compiler as far as measured or forced: an operator word
 * made a name (op_overwritten, K4P359 line 8: ILLEGAL DATA TYPE "+" in the invoking routine
 * after the first expansion), and the bookkeeping of the token array and the macro texts.
 * Which of G's kept words matches which of ours is not read. The parsed body is kept
 * in the call node (inline_body, its tokens pointed back at the declaration) and lower.c
 * lowers it in place of the call (THE CODE OF AN INLINE INVOCATION there). Not measured:
 * an invocation of an INLINE routine declared with ? before its body
 * (nothing is expanded here), the end of the body when it holds a nested ROUTINE (ours takes
 * the first ENDROUTINE), and the order of the body's messages against those of the
 * arguments (ours: the arguments first).
 */
static void declare_formals(parser *p, fe_node *r, const fe_type *rt,
                            const planc_token **formals, int nformals);
static void routine_body_and_end(parser *p, fe_node *r, const fe_type *rt, int32_t sym_index);
static int orphan_end_run(parser *p, int is_body, int in_record);
static void replace_tokens(parser *p, size_t from, size_t to, const planc_token *ins,
                           size_t nins);
static int stop_as_the_real_compiler(parser *p, const planc_token *t, const char *why);

/* The tokens of a body read again at an invocation are taken out again behind it
 * (inline_expand). The nodes of that reading are pointed at the same tokens of the
 * declaration's body: the copy at ins + k is the token from + k (the same text; the line of
 * the declaration). Returns 0 when a node points at a token outside the copy: then the body
 * is not kept, and lower.c refuses the call by name. */
static int inline_remap(fe_node *n, size_t ins, size_t count, size_t from)
{
    uint32_t i;
    if (!n)
    {
        return 1;
    }
    if (n->tok < ins || n->tok >= ins + count)
    {
        return 0;
    }
    n->tok = (uint32_t)(n->tok - ins + from);
    if (n->end_tok != 0)
    {
        if (n->end_tok < ins || n->end_tok >= ins + count)
        {
            return 0;
        }
        n->end_tok = (uint32_t)(n->end_tok - ins + from);
    }
    for (i = 0; i < n->nkids; i++)
    {
        if (!inline_remap(n->kids[i], ins, count, from))
        {
            return 0;
        }
    }
    return 1;
}

static void inline_expand(parser *p, fe_sym *y, const planc_token *at, fe_node *call)
{
    parser *saved;
    planc_token *copy;
    size_t count;
    size_t ins;
    size_t n_before;
    size_t k;
    fe_node *r;
    const fe_type *rt = y ? y->type : NULL;
    planc_token where;

    if (!y || y->kind != SY_ROUTINE || !rt || !(rt->mods & MOD_INLINE) || !y->inline_to ||
        p->res->quiet)
    {
        return;
    }
    where = *at;
    if (p->inline_depth > 0)
    {
        diag_at(p, at, PLANC_SEV_ERROR, PLANC_D_ILLEGAL_INLINE_INVOCATION,
                planc_message_text(PLANC_D_ILLEGAL_INLINE_INVOCATION));
        stop_as_the_real_compiler(p, at,
                                  "after ILLEGAL INLINE INVOCATION the real compilers do not "
                                  "finish (G: ASSERT VIOLATION); the compile is left here");
        return;
    }
    count = y->inline_to - y->inline_from + 1;
    copy = malloc(count * sizeof *copy);
    saved = malloc(sizeof *saved);
    if (!copy || !saved)
    {
        fputs("libplancfe: out of memory\n", stderr);
        abort();
    }
    for (k = 0; k < count; k++)
    {
        copy[k] = p->t[y->inline_from - 1 + k];
        copy[k].line = where.line;
        copy[k].global_line = where.global_line;
    }
    *saved = *p;
    /* the copy goes in front of the token the parser is at; with an end of statement put
     * back, that token is the one behind it */
    ins = p->i;
    n_before = p->n;
    replace_tokens(p, ins, ins, copy, count);
    free(copy);
    p->eos_back = NULL;
    p->failed = 0;
    p->escape = 0;
    p->inline_depth++;
    p->res->routine = y->name;
    p->in_type = rt->in;
    p->out_type = rt->out;
    p->routine_mods = rt->mods;
    p->stmt = NULL;
    /* G 08007E7D and 08007E84: 3 into 08008E34 (the order check's marker Q: a routine
     * heading is allowed among statements, an ENDROUTINE leaves the state, order.c) and 3
     * into the state 08008E24 (the declarations of a routine) */
    p->shadow.marker = 3;
    p->shadow.state = FE_STATE_ROUTINE;
    /* The routine depth 08008E38 is not among the words 08007D92 changes: an INISTACK in
     * the body of an INLINE routine invoked from the PROGRAM (depth 1) gets no message on G
     * or F (probe dcl/K4P122), and the INISTACK case of the order check wants depth 1
     * (order.c). routine_body_and_end counts one up, so one is taken off here. */
    p->shadow.depth--;
    r = node(p, N_ROUTINE);
    push_scope(p);
    declare_formals(p, r, rt, y->inline_formals, y->inline_nformals);
    {
        fe_sym *saved_body_sym = p->body_sym;
        p->body_sym = NULL; /* an INLINE expansion: no routine of its own */
        routine_body_and_end(p, r, rt, -1);
        p->body_sym = saved_body_sym;
    }
    {
        /* what stays from the expansion (see above) */
        size_t added = p->n - n_before;
        const planc_token *tokens;
        size_t ntokens;
        uint8_t ops[PLANC_OP_COUNT];
        uint8_t *file_depth = p->file_depth;
        size_t nfile_depth = p->nfile_depth;
        int nmacros = p->nmacros;
        const char *mon_names = p->mon_names;
        size_t mon_names_len = p->mon_names_len;
        int mon_names_state = p->mon_names_state;
        int keep = !p->escape && added == count && call != NULL &&
                   inline_remap(r, ins, count, y->inline_from - 1);
        memcpy(ops, p->op_overwritten, sizeof ops);
        replace_tokens(p, ins, ins + added, NULL, 0);
        if (keep)
        {
            r->sym = y; /* the INLINE routine: its heading for lower.c */
            call->inline_body = r; /* lowered in place of the call (lower.c, THE CODE OF
                                    * AN INLINE INVOCATION) */
        }
        tokens = p->t;
        ntokens = p->n;
        *p = *saved;
        p->t = tokens;
        p->n = ntokens;
        p->not_macro = 0;
        memcpy(p->op_overwritten, ops, sizeof ops);
        p->file_depth = file_depth;
        p->nfile_depth = nfile_depth;
        p->nmacros = nmacros;
        p->mon_names = mon_names;
        p->mon_names_len = mon_names_len;
        p->mon_names_state = mon_names_state;
    }
    free(saved);
}

static fe_node *parse_prefix_call(parser *p, fe_sym *y)
{
    fe_node *call = node(p, N_CALL);
    fe_type *rt = y->type;
    const planc_token *name = tk(p);

    call->sym = y;
    call->type = rt->out;
    next(p);
    if (y->std && strcmp(y->key, "NEW") == 0)
    {
        return prefix_new_call(p, call, name);
    }
    if (rt->nparams == 0)
    {
        /* a routine without parameters with "(" after it (probe TYP08: "pv(1)" and
         * "pv()" are ILLEGAL DATA TYPE "PV") */
        if (!y->std && is_punct(p, '(') && rt->kind == TY_ROUTINE && !y->family)
        {
            error_named(p, name, PLANC_D_ILLEGAL_DATA_TYPE);
        }
        return call;
    }
    if (rt->nparams == 1)
    {
        return prefix_one_param(p, call, y, name);
    }
    if (y->std && strcmp(y->key, "MONITOR_CA") == 0 && !is_punct(p, '('))
    {
        /* MONITOR_CALL with no "(" after it gives no message at all, alone, in a sum, as
         * the source of a store and as the target of one (probes STH12, STJ29, STK29) */
        return call;
    }
    if (y->std && (strcmp(y->key, "MININDEX") == 0 || strcmp(y->key, "MAXINDEX") == 0))
    {
        /* the array and the dimension: both have to be written. With the array alone
         * the real compiler asks for the comma and then for the second parameter
         * (probes DCL32, DCL59: EXPECTS "," ILLEGAL SYNTAX ")" and ILLEGAL SYNTAX ")") */
        expect_punct(p, '(');
        add(p, call, parse_expr(p, 2));
        expect_punct(p, ',');
        add(p, call, parse_expr(p, 2));
        expect_punct(p, ')');
        index_bound_check(p, call);
        return parse_postfix(p, call);
    }
    parse_args(p, call);
    prefix_args_checks(p, call, y, name);
    return parse_postfix(p, call);
}

/* A "(" where an operand is wanted: a bracketed expression or a list of values. */
static fe_node *parse_paren_operand(parser *p, const planc_token *t)
{
    fe_node *n;
    int saved_comma = p->comma_list;
    next(p);
    p->comma_list = 0; /* inside brackets a "," ends the operand (not measured) */
    n = parse_expr(p, 1);
    p->comma_list = saved_comma;
    if (n && !p->failed && is_punct(p, ',') && t == p->stmt)
    {
        /* a statement that starts with "(1, 3)": a set constant needs its type name,
                 * the comma is ILLEGAL SYNTAX (probes SET01-SET04, tutorial T1304) */
        error_syntax(p);
        return n;
    }
    if (n && !p->failed && is_punct(p, ','))
    {
        /* "(a, b)" as an operand is a list of values: "pi(1,2)" with a routine
                 * of one parameter is no syntax error but ILLEGAL DATA TYPE "PI" (probe
                 * TYP08). The lowering refuses a list that is no set constant. */
        fe_node *list = node(p, N_LIST);
        list->tok = n->tok;
        add(p, list, n);
        p->comma_list = 0;
        while (!p->failed && accept_punct(p, ','))
        {
            add(p, list, parse_expr(p, 1));
        }
        p->comma_list = saved_comma;
        expect_punct(p, ')');
        return list;
    }
    expect_punct(p, ')');
    return n ? parse_postfix(p, n) : n;
}

/* A data-element (or a name that is none of the kinds above) as an operand. */
/* Whether y is a component of a record still being read: a name in a record scope that is
 * open (parse_record_body). */
static int open_record_component(const parser *p, const fe_sym *y)
{
    const scope *s;
    for (s = p->sc; s; s = s->up)
    {
        const fe_sym *f;
        for (f = s->syms; f; f = f->next)
        {
            if (f == y)
            {
                return s->kind == SC_RECORD;
            }
        }
    }
    return 0;
}

/*
 * QUALIFIER REQUIRED FOR THIS RECORD COMPONENT
 *
 * Read in PLANC-500 G (nd500/planc-500-g00.asm) and on its instruction trace (probe
 * dcl/K4P95): the message is not given while the operand is read. A complete expression is
 * checked by the tree walker 080116EF: from the expression statement at 0800D512 (after the
 * EXPRESSION DOES NOT STORE A VALUE test at 0800D45C and 0801157F), from 0800E3CC at
 * 0800E40E, 36 call sites in all. The walker jumps on the node kind (bits 18-21 of +4,
 * table 0800AF08) and goes to the operands (0801171B-0801172E, 080117DE). At a name node
 * whose entry is a data-element (bits 0-6 of +4 = 4, 08011736) of class 2 (bits 30-31 of
 * +24, 08011745) with a record at +18 (08011754) it looks through the list at 08008E00 for
 * an element whose record matches (0800B292); when none does (080117E5) the message is
 * raised with the entry's name (descriptor 0800AEFC at 080117EB) through 0800500A, an
 * error: the walker returns at once (ifkret 080117FF) and 0800D344 ends the statement.
 * So one message for each checked expression, for the first such component, and none when
 * the expression had an error of its own before it was checked. Measured on G: K4P99
 * ("a + b" A, "(a + b) * a" A, "b + )" none), K4P100 ("b + a" B, "1 + a =: b" A), K4P87
 * (the IF condition and the statement behind THEN: one each); the first component in the
 * walk is the first one read in all of them. Not read: what the list at 08008E00 holds (a
 * component of a record that is not open is not taken here, open_record_component).
 * 0801097A, which also gives the message (08010A86, through 080050C9), did not run for
 * K4P95.
 */
static void qualifiers_said(parser *p)
{
    const planc_token *t = p->qual_first;
    size_t k;
    p->qual_first = NULL;
    if (!t)
    {
        return;
    }
    /* An error given after the component was read ended the expression before the walker
     * (K4P99 line 7, "b + )": ILLEGAL SYNTAX ")" only). One given before it is the
     * statement's MISPLACED STATEMENT (080050C9, which does not end it; K4P95 line 5). */
    for (k = p->qual_ndiags; k < p->res->ndiags; k++)
    {
        if (p->res->diags[k].severity == PLANC_SEV_ERROR)
        {
            return;
        }
    }
    {
        char buf[160];
        planc_message_put(PLANC_D_QUALIFIER_REQUIRED, buf, sizeof buf, 100, tok_name(t), NULL);
        diag_at(p, t, PLANC_SEV_ERROR, PLANC_D_QUALIFIER_REQUIRED, buf);
    }
}

/*
 * A RECORD TYPE NAME THAT STARTS A STATEMENT, WITH NO "(" BEHIND IT
 *
 * Read in PLANC-500 G (nd500/planc-500-g00.asm) and on the instruction trace of a probe with
 * "r1" alone as a statement in a main body. The value reader 08008D5B sends class 10 (a
 * record) to 08008D85:
 *   1. 0800C67E expects "(" (kind 30H): EXPECTS "(" ILLEGAL SYNTAX "<s>", s put back
 *      (0800C732, 0800C618), no error passed up;
 *   2. 08008D9B: 0800C62C writes the "," entry 08011484 at the WRITE end of the symbol ring
 *      (08008FA8; reads take 08008FA4, recovery-2026-10-15.md), so it comes after s;
 *   3. 08008E50 reads the components in order (list at +28, next at +1C). For the first one
 *      0800C786 is called with kind 0: it reads s, which is not "," (kind 34H), puts it back
 *      and expects kind 0 (0800C7C0): ILLEGAL SYNTAX "<s>", s put back; then 08008C70 reads
 *      the component's value: for an INTEGER component 08008DF0, 0800D60D, the expression
 *      0800E416, whose operand start at s gives ILLEGAL SYNTAX "<s>" through 0800500A
 *      (0800F119). That error goes up through the expression catchers (0800E41E) and the
 *      statement ends (0800D344).
 * The catcher goes past s and on to a symbol of kind 18H-2FH: for s = ":" it skips the ","
 * too ("r1 : x", K4P103 line 12, K4P86 line 13: three messages). For s = the end of the
 * statement nothing is skipped, and the "," is the next statement's first symbol (see
 * parse_statements, ring_comma; K4P103 lines 10, 16).
 * Built for what was measured: s is ":" or the end of the statement, the statement is in a
 * body, the record's first component is an INTEGER. Everything else is refused by name: the
 * flag 20H of byte +9 that makes 08008E50 pass a component over (08008E9A) is not read.
 */
static void record_value_without_paren(parser *p, const fe_type *rec)
{
    const planc_token *s = tk(p);
    const fe_sym *first = rec->fields;
    int colon = s->kind == PLANC_TOK_OP && s->sub == PLANC_OP_COLON;
    int eos = s->kind == PLANC_TOK_EOS;
    if (p->list_nest > 0 || rec->base || !first || !first->type ||
        first->type->kind != TY_INTEGER || !(colon || eos))
    {
        fe_refuse(p->res, s,
                  "a record type name with no \"(\" behind it, here (PLANC-500 G 08008D85, "
                  "08008E50): not measured");
        p->failed = 1;
        return;
    }
    error_expects(p, "(");  /* 0800C67E kind 30H */
    syntax_and_go_on(p);    /* 0800C786, 0800C67E kind 0 */
    error_syntax(p);        /* the component's value: 0800F104 through 0800500A */
    if (colon)
    {
        expression_catcher_skip(p); /* past ":", the "," and on to kind 18H-2FH */
    }
    else
    {
        p->ring_comma = s;
    }
}

/* The record whose body is open, as record_value_without_paren wants it: its first
 * component is the first name declared in the body's scope (the scope keeps the newest name
 * first). A record with no component yet, or whose first name is no data element, is
 * refused by name: not measured. */
static int record_self_view(parser *p, fe_type *view)
{
    fe_sym *f = p->open_self_scope ? p->open_self_scope->syms : NULL;
    while (f && f->next)
    {
        f = f->next;
    }
    if (!f || f->kind != SY_VAR || p->open_self_scope->rec_base)
    {
        fe_refuse(p->res, tk(p),
                  "the name of a record type inside its own body with no \"(\" behind it, "
                  "here (PLANC-500 G 08008D85, 08008E50): not measured");
        p->failed = 1;
        return 0;
    }
    memset(view, 0, sizeof *view);
    view->kind = TY_RECORD;
    view->fields = f;
    return 1;
}

static fe_node *parse_var_operand(parser *p, const planc_token *t, fe_sym *y)
{
    fe_node *n;
    n = node(p, N_NAME);
    n->sym = y;
    n->type = y->type;
    next(p);
    if (y->kind == SY_VAR && open_record_component(p, y))
    {
        /* A component of the record being read, used as an operand: the first one of the
         * expression is kept for the check of the whole expression (qualifiers_said). A
         * component named in a declaration of the record ("BYTES : wa(0:7) = a1", PKR04) is
         * no operand and is not read here. One still kept from before this statement began
         * belongs to an outer expression (a condition) that no code here checks on its own:
         * refused by name. */
        if (p->qual_first && p->stmt && p->qual_first < p->stmt)
        {
            fe_refuse(p->res, t,
                      "a record component in a statement inside a construct whose own "
                      "expression is not checked here (PLANC-500 G walker 080116EF): not read");
            p->failed = 1;
        }
        else if (!p->qual_first)
        {
            p->qual_first = t;
            p->qual_ndiags = p->res->ndiags;
        }
    }
    if (y->kind == SY_VAR && y->type == &p->ty_err && !p->failed && !p->in_addr &&
        p->errtype_stmt != p->stmt)
    {
        /* a data-element whose type is the error marker (it was declared with a name
                 * that is not declared as its type, or taken over by one): the first use in
                 * a statement is ILLEGAL DATA TYPE "<name>", and the statement is read on
                 * (probes UPL02-UPL04; the condition of an IF and its THEN list are two
                 * statements) */
        char buf[160];
        const planc_token *at = p->call_name && !is_punct(p, '.') ? p->call_name : t;
        planc_message_put(PLANC_D_ILLEGAL_DATA_TYPE, buf, sizeof buf, 100, tok_name(at), NULL);
        diag_at(p, at, PLANC_SEV_ERROR, PLANC_D_ILLEGAL_DATA_TYPE, buf);
        p->errtype_stmt = p->stmt;
    }
    if (y->kind == SY_VAR && is_punct(p, '(') && !p->no_postfix &&
        (class_of(y->type) == C_INT || class_of(y->type) == C_BOOL || class_of(y->type) == C_ENUM ||
         class_of(y->type) == C_REC || class_of(y->type) == C_SET || class_of(y->type) == C_REAL))
    {
        /* "name (" is an index list whatever the name is: with a data-element
                 * that is no array, the list is read like any other and then the name
                 * gets ILLEGAL DATA TYPE without a name (probe TYP10, "i(1) =: j"; probe
                 * LEX54: "1 =: a (( 2" gives EXPECTS ")" twice, once for each bracket,
                 * and then the message). */
        fe_node *scratch = node(p, N_BLOCK);
        parse_list(p, scratch, 0);
        if (part_of_no_array(p, t, scratch, y->type))
        {
            return n; /* "n(1:3)": dcl/K4P409 */
        }
        if (p->res->opt.target_machine != 100 && !p->failed)
        {
            /* PLANC-500 G only: a text among the values of that list adds the
                     * warning ILLEGAL DATA TYPE "*ELSTR" (an internal name of the real
                     * compiler) before the error; PLANC-100 F gives the error alone. Any
                     * name that is no array does it, not only OUTPUT (probes STP01-STP10,
                     * STD07, STD11). */
            size_t k;
            for (k = 0; k < scratch->nkids; k++)
            {
                if (scratch->kids[k] &&
                    (scratch->kids[k]->kind == N_STRING || scratch->kids[k]->kind == N_CHAR))
                {
                    diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_ILLEGAL_DATA_TYPE,
                            msg_word(PLANC_D_ILLEGAL_DATA_TYPE, "*ELSTR"));
                    break;
                }
            }
        }
        error_text(p, t, PLANC_D_ILLEGAL_DATA_TYPE,
                   planc_message_head_str(PLANC_D_ILLEGAL_DATA_TYPE));
        return n;
    }
    /* a pointer to a routine, or a routine variable, is called like a routine */
    return parse_postfix(p, n);
}

/* A name that is declared, as an operand, by the kind of its symbol. */
static fe_node *parse_symbol_operand(parser *p, const planc_token *t, fe_sym *y)
{
    fe_node *n;
    switch (y->kind)
    {
    case SY_USING:
    {
        /* a component named alone inside USING: pointer.component (RM 6763) */
        fe_node *via = node(p, N_NAME);
        via->sym = y->using_ptr;
        via->type = y->using_ptr->type;
        n = node(p, N_FIELD);
        n->flags |= NF_USING_NAME; /* see fe_internal.h */
        add(p, n, via);
        n->sym = y->using_field;
        n->type = y->using_field->type;
        next(p);
        return parse_postfix(p, n);
    }
    case SY_TYPE:
        if (y->unknown_type)
        {
            /* the name was read as a type once (an unknown declaration); as an operand it is
                 * not declared (probes NPD01 line 7, UNK02 line 7, MAC01 lines 18-21) */
            error_named(p, t, PLANC_D_NOT_DECLARED);
            n = node(p, N_ERROR);
            next(p);
            return n;
        }
        n = node(p, N_TYPE);
        n->type = parse_type(p);
        if (t == p->stmt && n->type && p->open_self && n->type == p->open_self &&
            !is_punct(p, '(') && !p->failed)
        {
            /* the name of the TYPE whose record body is open: in PLANC-500 G its entry is
             * that record (0800874C), with the components read so far (probes dcl/K4P86
             * line 13, K4P87 line 11) */
            fe_type view;
            if (record_self_view(p, &view))
            {
                record_value_without_paren(p, &view);
            }
            return n;
        }
        if (t == p->stmt && n->type && n->type->kind == TY_RECORD && !is_punct(p, '(') &&
            !p->failed)
        {
            record_value_without_paren(p, n->type);
            return n;
        }
        type_value_operand(p, t, n); /* "day ARRAY : t" (probe FIC06) */
        if (is_punct(p, '('))
        { /* set constant: type ( members ) RM 5755 */
            fe_node *list = node(p, N_LIST);
            add(p, list, n);
            parse_list(p, list, 1);
            list->type = n->type;
            check_set_constant(p, n->type, list, 1, &p->t[n->tok]);
            return list;
        }
        return n;
    case SY_COMPONENT:
        if (peek1(p)->kind == PLANC_TOK_PUNCT && peek1(p)->sub == '(' &&
            class_of(y->type) != C_ARR && class_of(y->type) != C_UNKNOWN &&
            class_of(y->type) != C_PTR)
        {
            /* as "name (" below: the index list is looked at first (probe DCL34) */
            error_text(p, t, PLANC_D_ILLEGAL_DATA_TYPE,
                       planc_message_head_str(PLANC_D_ILLEGAL_DATA_TYPE));
            n = node(p, N_ERROR);
            next(p);
            return n;
        }
        /* the name of a record component standing alone (probes DCL43, DCL58) */
        error_named(p, t, PLANC_D_QUALIFIER_REQUIRED);
        n = node(p, N_ERROR);
        next(p);
        return n;
    case SY_ROUTINE:
        if (y->std && t == p->stmt &&
            (strcmp(y->key, "INSERT") == 0 || strcmp(y->key, "APPEND") == 0 ||
             strcmp(y->key, "REMOVE") == 0 || strcmp(y->key, "CONVERT") == 0 ||
             strcmp(y->key, "FORCE") == 0))
        {
            /* these five infix words as the first word of a statement: ILLEGAL SYNTAX
                 * with the word itself, whatever follows - "w =: n", "w + 1 =: n" and
                 * "w(n) =: n" give one message (probes STJ06-STJ08, STJ12, STJ13, STK06-
                 * STK08, STK12, STK13, STL06-STL08, STL12, STL13; PLANC-500 G and PLANC-100
                 * F alike). The other infix words (OR, AND, XOR, IN, SHIFT, MOD) are read as
                 * an operand there. Not measured further into an expression. */
            error_syntax(p);
            n = node(p, N_ERROR);
            next(p);
            return n;
        }
        if (y->std && y->type->in && y->type->in->kind != TY_VOID &&
            ((peek1(p)->kind == PLANC_TOK_PUNCT && peek1(p)->sub == '(') ||
             peek1(p)->kind == PLANC_TOK_INT))
        {
            /* The same where an operand is wanted anywhere, with "(" or a number behind the
             * word: no value stands on its left, and PLANC-500 G and PLANC-100 F give
             * ILLEGAL DATA TYPE "<word>" (measured; which site in G gives it is not traced,
             * k4-unprobed-sites-2026-12-13.md): a start value "a := MOD 3",
             * "a := OR 3", "a := SHIFT 3", "a := MOD (3)", "a := 1 + MOD 3" (dcl/K4P378,
             * K4P415, K4P416, K4P420, K4P418) and a statement "MOD 3 =: n" (K4P414). With a
             * name behind the word it is not measured. */
            /* the other infix words (OR, XOR, AND, IN, SHIFT, MOD, BLOCKSIZE) first in a
             * statement with brackets behind them have no value on their left: ILLEGAL DATA
             * TYPE with the word (probes STL01-STL03, STL05, STL09, STL11, STL32). Without
             * the bracket they are read as an operand (STJ01-STJ05, STK01-STK05). */
            error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
            n = node(p, N_ERROR);
            next(p);
            return n;
        }
        if (y->type->in && y->type->in->kind != TY_VOID && !y->std)
        {
            /* needs an in-value and none stands before it (probe TYP08, "ri"
                 * alone: ILLEGAL DATA TYPE "RI") */
            error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
            n = node(p, N_ERROR);
            next(p);
            return n;
        }
    {
        fe_node *call = parse_prefix_call(p, y);
        inline_expand(p, y, t, call);
        return call;
    }
    default:
        return parse_var_operand(p, t, y);
    }
}

/* A name where an operand is wanted. */
/* TYPEOF (kind 10) where an operand is wanted. PLANC-500 G: the operand table 0800A55C sends
 * kind 10 to the general operand 0800E63B, which takes kinds 03 and 10 at 0800E6FE: the word
 * is put back (0800E708, 0800C618), the type reader 08008130 reads the type (its TYPEOF part
 * 0800815E: parse_named_type), and 08009377 (called at 0800E72A) reads a VALUE of that type
 * through 08008C70, which goes by the class of the type (08008D5B, jump table 08009E68).
 * When TYPEOF found no data element ("TYPEOF 5": EXPECTS "(", ILLEGAL SYNTAX, EXPECTS ")"),
 * the type is 0. 08008D63 reads the class through it (getbf 4(R) with R = 0); that read traps,
 * the compiler's own trap handler (08003A46, reached through 08021A4B) runs, and the read is
 * done again with R = 08000000 (seen in an nd500x trace of the compile of "TYPEOF 5"): class 0.
 * Class 0 goes to 08008E35: MISPLACED STATEMENT through 0800500A, named by the type entry,
 * which is 0, so the message has no word (08008E40); it is raised after the type was read,
 * so it stands at the word the reader is on, not at TYPEOF. The error goes up; the expression's
 * catcher (0800E732, 0800E41E) skips. Probe dcl/K4P86 line 9, the same on PLANC-100 F.
 * A TYPEOF that did find its type reads a value of it by its class: not built, refused by
 * name (G: "TYPEOF (n)" alone ILLEGAL SYNTAX "END OF STATEMENT", "TYPEOF (n) (n)" UNABLE TO
 * EVALUATE EXPRESSION AT COMPILE-TIME - the start-value reader, 08008DF0 and 0800D60D). */
static fe_node *parse_typeof_operand(parser *p, const planc_token *t)
{
    fe_node *n = node(p, N_ERROR);
    fe_type *ty = parse_named_type(p, t, 0);
    if (p->failed)
    {
        return n;
    }
    if (ty == &p->ty_err)
    {
        error_text(p, tk(p), PLANC_D_MISPLACED, planc_message_head_str(PLANC_D_MISPLACED));
        return n;
    }
    fe_refuse(p->res, t,
              "TYPEOF where an operand is wanted: the value of the type is read by the "
              "start-value reader of PLANC-500 G (08009377, 08008C70), not built");
    p->failed = 1;
    return n;
}

static fe_node *parse_name_operand(parser *p, const planc_token *t)
{
    fe_node *n;
    fe_sym *y = lookup(p, t->text);
    if (!y && predeclared_kind(p, t) == FE_KIND_TYPEOF)
    {
        return parse_typeof_operand(p, t);
    }
    if (!y)
    {
        /* an unknown name where a value is wanted: the real compiler calls it a syntax
             * error and names it (probe DCL20 line 9, ILLEGAL SYNTAX "LATE"; with a '('
             * after the name too: probe MAC15, ILLEGAL SYNTAX "LOC") */
        error_syntax(p);
        n = node(p, N_ERROR);
        next(p);
        return n;
    }
    if (y->kind == SY_VAR && y->unknown_type)
    {
        /* a data element made from the word behind an unknown type ("xx yy"): its type is the
             * error type, and as an operand it is ILLEGAL DATA TYPE (probe UNK02 line 6) */
        error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
        n = node(p, N_ERROR);
        next(p);
        return n;
    }
    return parse_symbol_operand(p, t, y);
}

/* An operator where an operand is wanted: a prefix operator. NULL when it is none. */
static fe_node *parse_operand_op(parser *p, const planc_token *t)
{
    fe_node *n;

    if (t->sub != PLANC_OP_MINUS && fe_operator_kind(t->sub) == 0x04 && binary_strength(t->sub) > 0)
    {
        /* an operator word of kind 4 with no one-operand form in front of an operand
         * (operand table 0800A55C sends kind 4 to the general operand 0800E63B) is ILLEGAL DATA
         * TYPE "<operator>" and ends the statement: "+" (probes UPL01, UPL03; there is no
         * unary plus), "*", "><", "/", "**" (probes dcl/K4P27-K4P31).
         * The operand behind is read FIRST and the message comes only when it was read with
         * no error (BUGS.md B28). Read in PLANC-500 G and followed with nd500x traces of
         * dcl/K4P134 and K4P136: the general operand reads the operator's operand through
         * 0800FC5B (call at 0800E89D, error exit 0800E8A5 to the catcher 0800E41E), which
         * takes the strength from bits 26-29 of the word at +24 of the operator's entry
         * (0800FC90) and passes it through 0800FE10 to the expression reader 0800E416
         * (0800FE4D); only after a normal return does 0800E8B0 call the version selection
         * 0800A1BA, which finds no one-operand form and raises ILLEGAL DATA TYPE "<operator>"
         * (0800A73F, descriptor 0800A740). So "+ x" with x not declared is ILLEGAL SYNTAX "X"
         * (the operand-start table, 0800F119), "+ n" ILLEGAL DATA TYPE "+". The operand takes
         * a stronger operator and stops at one as strong or weaker: "+ n * x", "* n ** x" read
         * x, "+ n + x", "** n * x" stop before it (probes dcl/K4P134-K4P148, equal on
         * PLANC-100 F). */
        fe_node *scratch;
        n = node(p, N_ERROR);
        next(p);
        scratch = node(p, N_BLOCK);
        add(p, scratch, parse_expr(p, binary_strength(t->sub) + 1));
        if (!p->failed)
        {
            error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
        }
        n->type = &p->ty_err;
        return n;
    }
    if (t->sub == PLANC_OP_MINUS || t->sub == PLANC_OP_PLUSPLUS || t->sub == PLANC_OP_MINUSMINUS)
    { /* prefix only: probes EXP05-EXP07 */
        n = node(p, N_UNARY);
        n->op = t->sub;
        next(p);
        add(p, n, parse_expr(p, 10));
        if (n->nkids)
        {
            n->type = n->kids[0]->type;
        }
        check_unary(p, n, t);
        return n;
    }
    return NULL;
}

/* ILLEGAL SYNTAX "<token>" for the token now read, without ending the statement and without
 * taking the token: the real compiler's 0800C67E (expect a symbol of one kind) says this when
 * another kind stands there, puts the symbol back and returns with no error (0800C731,
 * 0800C738), so the caller reads on. Used by type_value_operand. */
static void syntax_and_go_on(parser *p)
{
    char buf[160];
    if (p->failed)
    {
        return;
    }
    planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 100, tok_name(tk(p)), NULL);
    error_text_at_force(p, tk(p), PLANC_D_ILLEGAL_SYNTAX, buf);
}

/*
 * A TYPE WORD WITH ARRAY OR POINTER THAT STARTS A STATEMENT IS READ AS A VALUE OF THAT TYPE
 *
 * Rule (read in PLANC-500 G, nd500/planc-500-g00.asm, and followed with nd500x traces of the
 *   compile; docs/measurements/type-word-value-2026-12-11.md): a type word where an operand
 *   is wanted (operand table 0800A55C, kind 03, 0800E6FE) is put back, the whole type is read
 *   by 08008130 (it stops at the first word that is not ARRAY, POINTER, ... and puts it
 *   back), and then 08009377 / 08008C70 read a VALUE of that type, the same reader a start
 *   value has. What that reader does with "INTEGER ARRAY" and "INTEGER POINTER":
 *   - an array (08008F46): a "(" starts a list of values; anything else is put back and a
 *     string is expected (0800C67E with kind 3CH, 08008FD2): ILLEGAL SYNTAX "<word>", the
 *     word put back, no error. Then the element type must be of class 4 (0800B455 called at
 *     08008FE4): INTEGER, INTEGER1, INTEGER2, INTEGER4 and BYTE pass; BOOLEAN, REAL, REAL8 and
 *     an enumeration give ILLEGAL DATA TYPE "<element type>" and the error goes up (the
 *     catcher 0800E41E skips to the end of the statement). With no error the array value is
 *     the operand and the operator loop (0800F143) reads the word that was put back.
 *   - a pointer (080091EB): a word that is not a constant and not ADDR is put back and a
 *     data-element is expected (0800C67E with kind 4, 08009194): ILLEGAL SYNTAX "<word>";
 *     the word's type is then compared with the pointer's (0800AE7A) and, not fitting,
 *     INCOMPATIBLE DATA TYPES "<word>" (080091DD); the error goes up.
 * Why: "INTEGER ARRAY : t" in an inner block gave ILLEGAL SYNTAX ":" and then ILLEGAL
 *   SYNTAX "T" on the same line on both real compilers; ours stopped after the first message
 *   (BUGS.md B4).
 * Evidence: probes FIB13, FIB15 to FIB21, FIB26 to FIB31 (tests/oracle100-fe, PLANC-100 F)
 *   and FB13, FB15 to FB21, FB26 to FB31 (tests/oracle/dcl, PLANC-500 G, the same messages);
 *   the element classes: tests/oracle/dcl FIC01 to FIC07.
 * Taken only where it was measured: the type word is the first word of the statement and is
 *   followed by ARRAY or POINTER alone; for an array the next word is ":", an identifier,
 *   the end of the statement, ")" (FIC12) or "," before an unknown name (FIC11, see
 *   array_value_comma); for a pointer ":" or ",", and the end of the statement or an unknown
 *   name (FB22, FB23: PLANC-500 G stops, see below; FIB22 on PLANC-100 F). An unknown name after
 *   a pointer on PLANC-100 F: FIB23, see below. Not copied: an array followed by a string
 *   or "(".
 */
static void type_value_operand(parser *p, const planc_token *t, fe_node *n)
{
    const planc_token *w = t + 1; /* ARRAY or POINTER */
    const planc_token *s = tk(p);
    fe_type *base;

    if (t != p->stmt || !n->type || p->failed || w->kind != PLANC_TOK_KEYWORD || w + 1 != s)
    {
        return;
    }
    if (n->type->kind == TY_ARRAY && w->sub == PLANC_KW_ARRAY && n->type->base)
    {
        base = n->type->base;
        /* "," before an unknown name: probe FIC11 (the "," is then a binary operator, see
         * array_value_comma); "," before anything else was not measured */
        int comma = s->kind == PLANC_TOK_PUNCT && s->sub == ',' && s[1].kind == PLANC_TOK_IDENT &&
                    !lookup(p, s[1].text);
        if (!((s->kind == PLANC_TOK_OP && s->sub == PLANC_OP_COLON) || s->kind == PLANC_TOK_IDENT ||
              s->kind == PLANC_TOK_EOS || comma || (s->kind == PLANC_TOK_PUNCT && s->sub == ')')))
        {
            return;
        }
        if (base->kind == TY_INTEGER || base->kind == TY_BYTE)
        {
            syntax_and_go_on(p);
            n->ivalue = 1; /* an array value: an operand for the operator loop */
            return;
        }
        if (base->kind == TY_BOOLEAN || base->kind == TY_REAL || base->kind == TY_ENUM)
        {
            syntax_and_go_on(p);
            error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
        }
        return;
    }
    if (n->type->kind == TY_POINTER && w->sub == PLANC_KW_POINTER)
    {
        int nd100 = p->res->opt.target_machine == 100;
        int eos = s->kind == PLANC_TOK_EOS;
        if ((s->kind == PLANC_TOK_OP && s->sub == PLANC_OP_COLON) ||
            (s->kind == PLANC_TOK_PUNCT && s->sub == ',') || (eos && nd100))
        {
            /* ":" and "," on both machines; the end of the statement on PLANC-100 F (probe
             * FIB22: INCOMPATIBLE DATA TYPES "END OF STATEMENT") */
            syntax_and_go_on(p);
            error_named(p, s, PLANC_D_INCOMPATIBLE_TYPES);
        }
        else if (nd100 && s->kind == PLANC_TOK_IDENT && !lookup(p, s->text))
        {
            /* An unknown name on PLANC-100 F (probe FIB23), read in PLANC-100-F00 (word
             * addresses of the program) and measured with breakpoints under nd100x
             * (docs/measurements/type-word-value-2026-12-11.md section 3b): the pointer value
             * reader 3D68 asks for a data-element (3D6E, call of 54E8: ILLEGAL SYNTAX "T",
             * the word put back), then calls the class check 4C24 (3D70-3D75) with the type
             * word of the word's entry (+9) and the class from its word 1. For T the entry
             * (2EE1) has class 1 and type word 0. 4C24 reads the class through the type word
             * (4C2A: word 1 of address 0, which is 0 and does not trap on the ND-100), finds
             * 0, not 1, and raises ILLEGAL DATA TYPE (4C2F-4C35, text 1C76) named by the
             * entry at address 0, which has no name: the message has no name. The error goes
             * up and the statement ends. */
            char head[160];
            syntax_and_go_on(p);
            planc_message_head(PLANC_D_ILLEGAL_DATA_TYPE, head, sizeof head);
            error_text(p, s, PLANC_D_ILLEGAL_DATA_TYPE, head);
        }
        else if (!nd100 && (eos || (s->kind == PLANC_TOK_IDENT && !lookup(p, s->text))))
        {
            /* The end of the statement or an unknown name on PLANC-500 G (probes FB22, FB23):
             * ILLEGAL SYNTAX "<word>", then 080091A9 takes the word's type word from its
             * entry (+14H) - 0 for the end of the statement (entry 0801486A) and for an
             * unknown name (entry 08011608) - and 0800B455 reads the class through it
             * (0800B45F: getbf 4(R1) with R1 = 0), a read of address 4 in segment 0. Under
             * nd500x that read traps (No data capability, segment 0, address 4), the
             * compiler's own trap handler (08021A4B) runs and the compile ends with no
             * further message and no summary line; seen in the instruction traces of both
             * probes. SINTRAN III on nd100x with its ND-5000 traps on the same reads
             * (PROTECT VIOLATION, BUGS.md H18). Copied for the compiler: the compile stops
             * here. The linter and the language server read on after the first message. */
            syntax_and_go_on(p);
            (void)stop_as_the_real_compiler(p, s,
                                      "PLANC-500 G stops here with no summary line: it reads "
                                      "the type of this word through a type word that is 0 "
                                      "(address 4), which traps");
        }
    }
}

/*
 * A PLAIN TYPE WORD THAT STARTS A STATEMENT IS READ AS A CONSTANT VALUE OF THAT TYPE
 *
 * Read in PLANC-500 G (nd500/planc-500-g00.asm): the statement tables (08009344 in parse state
 * 4, 080094E4 in the inner lists) send a type word (kind 03) to the expression statement, the
 * operand table (0800A55C) to 0800E6FE: the word is put back, 08008130 reads the type, and
 * 08009377 / 08008C70 read a value of it. 08008D5B jumps on the class of the type through the
 * table at 08009E68; classes 4 to 7 go to 08008DF0, which calls 0800D60D: the expression
 * routine 0800E416 with strength 7 (0800D620), so only operators of priority above 7 are read
 * (the operator loop goes on while the priority is above it, 0800F1B5-0800F1BC): "+", "-",
 * "*", "/", "**", not the store. A value that is no constant (kind 2, 0800D635-0800D63C)
 * gives ERROR UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME (descriptor 0800A468, raiser
 * 0800500A); the error goes up and the expression's catcher skips the statement. The value
 * is then the operand, and the statement's own operator loop reads on: "=: n" stores it.
 * Measured on PLANC-500 G (probe dcl/K4P97): INTEGER alone ILLEGAL SYNTAX "END OF
 * STATEMENT"; INTEGER (n) UNABLE TO EVALUATE; INTEGER (5), INTEGER 5, REAL (1.5), BOOLEAN
 * (TRUE) the warning EXPRESSION DOES NOT STORE A VALUE; INTEGER (5) =: n nothing; INTEGER =: n
 * ILLEGAL SYNTAX "=:".
 * Taken only for INTEGER, REAL and BOOLEAN with a value of the same type, a value of another
 * class (ILLEGAL DATA TYPE, K4P108), a constant value of the same class (K4P113), and a name
 * that is a data-element as the value that is no constant; everything else is refused by
 * name.
 */
/* A value made only of numbers, TRUE, FALSE, named constants and operators between them (the
 * value forms of probe dcl/K4P113). */
static int constant_tree(const fe_node *v)
{
    uint32_t i;
    if (!v)
    {
        return 0;
    }
    switch (v->kind)
    {
    case N_INT:
    case N_REAL:
    case N_BOOL:
        return 1;
    case N_NAME:
        return v->sym && v->sym->kind == SY_CONST;
    case N_CALL:
        /* an operator word (NOT, ABS, MOD, AND, OR, SHIFT measured in K4P113) */
        if (!v->sym || v->sym->kind != SY_ROUTINE || !v->sym->std ||
            !fe_word_operator(v->sym->key))
        {
            return 0;
        }
        /* fall through */
    case N_BINARY:
    case N_UNARY:
        for (i = 0; i < v->nkids; i++)
        {
            if (!constant_tree(v->kids[i]))
            {
                return 0;
            }
        }
        return v->nkids > 0;
    default:
        return 0;
    }
}

static fe_node *type_constant_operand(parser *p, const planc_token *t, fe_node *n)
{
    fe_node *v;
    const planc_token *at = tk(p);
    int32_t ival = 0;
    int same;
    if (t->sub != PLANC_KW_INTEGER && t->sub != PLANC_KW_REAL && t->sub != PLANC_KW_BOOLEAN)
    {
        fe_refuse(p->res, t,
                  "a type word other than INTEGER, REAL or BOOLEAN read as a constant value "
                  "(PLANC-500 G 08008DF0): not measured");
        p->failed = 1;
        return n;
    }
    v = parse_expr(p, 8); /* G strength 7: priorities above 7 (0800D620) */
    if (!v || p->failed)
    {
        return n; /* the expression gave its own error (ILLEGAL SYNTAX) */
    }
    if (v->kind == N_NAME && v->sym && v->sym->kind == SY_VAR)
    {
        error_text(p, at, PLANC_D_UNABLE_TO_EVALUATE,
                   planc_message_text(PLANC_D_UNABLE_TO_EVALUATE));
        return n;
    }
    same = (t->sub == PLANC_KW_INTEGER && eval(p->lay, v, &ival) == 1) ||
           (t->sub == PLANC_KW_REAL && v->kind == N_REAL) ||
           (t->sub == PLANC_KW_BOOLEAN && v->kind == N_BOOL);
    if (!same && v->type && class_of(v->type) != C_UNKNOWN &&
        class_of(v->type) != class_of(n->type))
    {
        /* 08008DF0 passes the class of the value's type (bits 28-31 of +4, 08008DF9) to the
         * class check 0800B455 with the type of the word: a class that is not the type's is
         * ILLEGAL DATA TYPE "<type word>" (descriptor 0800A21C, through 0800500A), and the
         * statement is given up (probe dcl/K4P108: INTEGER (1.5), INTEGER (TRUE), REAL (5),
         * REAL (TRUE), BOOLEAN (5), BOOLEAN (1.5), REAL (2) =: n; PLANC-500 G). */
        error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
        return n;
    }
    if (!same && class_of(v->type) != C_UNKNOWN && class_of(v->type) == class_of(n->type) &&
        constant_tree(v))
    {
        /* The same class with another constant value (a sum, a sign, a named constant, NOT,
         * a comparison in brackets): the class check 0800B455 (called at 08008E05) finds
         * the class right, and 0800CAC0 (called at 08008E16) writes the value for the type,
         * one call of itself per component (0800CB55); it calls no message raiser of its own
         * (no call of 0800500A between 0800CAC0 and its RET at 0800CCD3). The value is the
         * operand, as a plain number is: REAL (1.5 + 2.5), REAL (-1.5), REAL (rc),
         * REAL (1.5 * 2.0), BOOLEAN (NOT TRUE), BOOLEAN (1 > 2), INTEGER (ic) give only the
         * warning EXPRESSION DOES NOT STORE A VALUE, and with "=: x" nothing (probe
         * dcl/K4P113, equal on PLANC-500 G and PLANC-100 F). */
        same = 1;
    }
    if (!same)
    {
        /* the same class with a value that is not made only of constants (a call, an
         * index, a component): not measured */
        fe_refuse(p->res, at,
                  "this value of a type word (PLANC-500 G 0800D60D, class check 0800B455): "
                  "not measured");
        p->failed = 1;
        return n;
    }
    v->type = n->type;
    return v;
}

/* A keyword where an operand is wanted: TRUE, FALSE, NIL, ERRCODE or a type. NULL when it is
 * none of them. */
static fe_node *parse_operand_keyword(parser *p, const planc_token *t)
{
    fe_node *n;

    switch ((planc_keyword)t->sub)
    {
    case PLANC_KW_TRUE:
    case PLANC_KW_FALSE:
        n = node(p, N_BOOL);
        n->ivalue = t->sub == PLANC_KW_TRUE;
        n->type = &p->ty_bool;
        next(p);
        return n;
    case PLANC_KW_NIL:
        n = node(p, N_NIL);
        next(p);
        return n;
    case PLANC_KW_ERRCODE:
        n = node(p, N_ERRCODE);
        n->type = &p->ty_int;
        next(p);
        return n;
    default:
        if (starts_type(p))
        {
            n = node(p, N_TYPE);
            n->type = parse_type(p);
            if (t == p->stmt && t + 1 == tk(p) && !p->failed)
            {
                return type_constant_operand(p, t, n);
            }
            type_value_operand(p, t, n);
            return n;
        }
        break;
    }
    return NULL;
}

/* A compiler command where an operand is wanted: $TARGET-MACHINE or $DATE. NULL when it is
 * none of them. */
static fe_node *parse_operand_directive(parser *p, const planc_token *t)
{
    fe_node *n;

    if (t->sub == PLANC_CMD_TARGET_MACHINE)
    { /* RM 11180; probe PRE03 */
        n = node(p, N_INT);
        n->ivalue = (uint32_t)(p->res->opt.target_machine ? p->res->opt.target_machine : 500);
        n->type = &p->ty_int;
        next(p);
        return n;
    }
    if (t->sub == PLANC_CMD_DATE)
    {
        /* $DATE is a string token from the lexer (lexer.c, date_text); it is still a
         * command only when no date could be read (BUGS.md B6) */
        fe_refuse(p->res, t, "$DATE with no date");
        n = node(p, N_ERROR);
        next(p);
        return n;
    }
    return NULL;
}

static fe_node *parse_operand(parser *p)
{
    const planc_token *t = tk(p);
    fe_node *n;

    switch (t->kind)
    {
    case PLANC_TOK_INT:
        n = node(p, N_INT);
        n->ivalue = t->ivalue;
        n->type = &p->ty_int;
        next(p);
        if (is_punct(p, '.') && peek1(p)->kind != PLANC_TOK_IDENT)
        {
            /* "7B." : the number ends at the B and the dot is the record dot; what is not
             * a component name behind it is ILLEGAL SYNTAX (probe LEX78) */
            next(p);
            error_syntax(p);
        }
        else if (is_punct(p, '(') && peek1(p)->kind == PLANC_TOK_EOS)
        {
            /* Probe QF07, "1 (% inside %) =: a" (the % starts a comment to the end of the
             * line, so the statement is "1 ("): PLANC-500 G gives ILLEGAL SYNTAX "END OF
             * STATEMENT" only. A "(" after any operand goes on (operator loop `0800F143`,
             * after-operand table `0800A758`: `0800F20C` reads the list with `0800E416`),
             * and the end of statement where the first operand of the list should be is
             * ILLEGAL SYNTAX (`0800F104`). What follows "(" after a number when the list is
             * not empty was not measured and is left as it was. */
            next(p);
            error_syntax(p);
        }
        return n;
    case PLANC_TOK_REAL:
        /* the literal stays text: no value is worked out (BUGS.md B3, see parse_type) */
        n = node(p, N_REAL);
        n->type = p->real_double ? &p->ty_real8 : &p->ty_real;
        next(p);
        return n;
    case PLANC_TOK_CHAR:
        n = node(p, N_CHAR);
        n->ivalue = t->ivalue;
        n->type = &p->ty_byte;
        next(p);
        return n;
    case PLANC_TOK_STRING:
        n = node(p, N_STRING);
        n->type = &p->ty_string;
        next(p);
        return n;
    case PLANC_TOK_PUNCT:
        if (t->sub == '(')
        {
            return parse_paren_operand(p, t);
        }
        if (t->sub == '@')
        { /* the in-value (R-039) */
            n = node(p, N_INVALUE);
            /* outside any routine there is no in-value: "@ + 1" at the outer level of a
             * module is ILLEGAL DATA TYPE "+" after its MISPLACED STATEMENT "@" (PLANC-500 G,
             * a probe of 2026-12-11; probes QK21 and QK25 line 4) */
            n->type = p->in_type ? p->in_type : &p->ty_void;
            next(p);
            return parse_postfix(p, n);
        }
        break;
    case PLANC_TOK_OP:
        n = parse_operand_op(p, t);
        if (n)
        {
            return n;
        }
        break;
    case PLANC_TOK_KEYWORD:
        n = parse_operand_keyword(p, t);
        if (n)
        {
            return n;
        }
        break;
    case PLANC_TOK_DIRECTIVE:
        n = parse_operand_directive(p, t);
        if (n)
        {
            return n;
        }
        break;
    case PLANC_TOK_IDENT:
        return parse_name_operand(p, t);
    default:
        break;
    }
    error_syntax(p);
    return NULL;
}

/* The routine a token names when it stands after a value: a name, or a run of special
 * characters that was declared as a routine name (R-011: "+!", "+++"). */
static fe_sym *infix_routine(parser *p)
{
    const planc_token *t = tk(p);
    fe_sym *y;
    if (t->kind != PLANC_TOK_IDENT && t->kind != PLANC_TOK_OP)
    {
        return NULL;
    }
    y = lookup(p, t->text);
    if (!y || y->kind != SY_ROUTINE || !y->type->in || y->type->in->kind == TY_VOID)
    {
        return NULL;
    }
    return y;
}

/* The strength of an operator: the field of bits 26-29 of the word at +24 of its symbol
 * entry in PLANC-500 G (nd500/planc-500-g00.dom, entry address = address of the kind word
 * - 4; read at 0800FC90). Read 2026-12-12: ":" 08014934 1EF00000 = 7, "=" 08015D46 and
 * 08015E06 19100000 = 6, ">" 189..., "<" 190..., ">=" 192..., "<=" 193..., "><" 194... = 6,
 * "+" 20300000 and "-" 20400000 = 8, "*" 24500000 and "/" 24600000 = 9, "**" 2F400000 = 11.
 * The operator words in predeclare's table have their strength from the same field: OR 2,
 * XOR 2, AND 3, NOT 4, IN 5, SHIFT 8, ABS 11, MOD 11. Bits 20-25 of the same word differ per
 * operator ("+" 03, "-" 04, "*" 05, "/" 06, MOD 08, ABS 09, SHIFT 0A, XOR 0B, AND 0C, OR 0D,
 * NOT 0E, ">" 0F, "<" 10, "=" 11, ">=" 12, "<=" 13, "><" 14, IN 17, ":" 2F, "**" 34); what
 * reads them is not read, so nothing here uses them. */
static int binary_strength(int op)
{
    switch (op)
    {
    case PLANC_OP_COLON:
        return 7;
    case PLANC_OP_EQ:
    case PLANC_OP_NE:
    case PLANC_OP_GT:
    case PLANC_OP_LT:
    case PLANC_OP_GE:
    case PLANC_OP_LE:
        return 6;
    case PLANC_OP_PLUS:
    case PLANC_OP_MINUS:
        return 8;
    case PLANC_OP_STAR:
    case PLANC_OP_SLASH:
        return 9;
    case PLANC_OP_POWER:
        return 11;
    default:
        return 0;
    }
}

/* The checks on a store that are already measured. The message names the TARGET.
 *   - the target is READ only                         (probe DCL08, ILLEGAL DATA TYPE "RW")
 *   - a real value into an integer data-element        (probe LEX53, ILLEGAL DATA TYPE "B")
 *   - the target is a parameter that is not WRITE      (probe BE25, ILLEGAL DATA TYPE "V")
 * and, beside these three, the full table of what may be stored into what: value_fits in
 * types.inc (docs/measurements/types-2026-10-12.md section 4). This comment used to end
 * "The full type rules belong to the checker phase"; there is no such phase, the rules
 * are checked here while the tree is built.
 *
 * The parameter rule holds in a STANDARD routine too (probe BE24: "9 =: d" is ILLEGAL
 * DATA TYPE "D"; docs/measurements/backend-2026-10-11.md 1.12, 1.16).
 *
 * Not built (docs/tutorial/new-findings.md B.1, measured after this was written): a
 * number as the target ("b =: 7") and a CONSTANT as the target are ILLEGAL OPERAND FOR
 * STORE OPERATOR "" / "<name>" in the real compiler. That message is given by parse_expr,
 * before the target is read as an expression, for every kind of target that was probed
 * (the list is there); a statement with one of them never gets to this function.
 * (Until 2026-10-12 only an unknown name got it.) */
static void check_store(parser *p, fe_node *st)
{
    fe_node *value;
    fe_node *target;
    const planc_token *tt;
    if (st->nkids < 2 || !st->kids[1])
    {
        return;
    }
    value = st->kids[0];
    target = st->kids[1];
    if (target->kind == N_ERROR)
    {
        return;
    }
    tt = expr_token(p, target); /* probe TYP10 */
    if (target->kind == N_INVALUE)
    {
        /* the in-value "@" cannot be stored into: ILLEGAL DATA TYPE "@", with a VOID in-value
         * (probe QR12) and with an INTEGER in-value (probe QR15), PLANC-500 G */
        error_named(p, tt, PLANC_D_ILLEGAL_DATA_TYPE);
        return;
    }
    if (!target->type)
    {
        return;
    }
    if (target->type->access == ACC_READ ||
        (p->lay->machine != 100 && value->type && value->type->kind == TY_REAL &&
         target->type->kind == TY_INTEGER) || /* PLANC-100 F takes a REAL into an INTEGER */
        (st->kind == N_CHANGE && p->lay->machine != 100 && target->type->kind == TY_REAL &&
         target->type->bits == 64) || /* ":=:" into a REAL8: probes R8X06 to R8X09, RD61 */
        (st->kind == N_CHANGE && p->lay->machine != 100 && target->type->kind == TY_ARRAY))
        /* ":=:" with an array: ILLEGAL DATA TYPE with the name of the target (probe QE03,
         * two INTEGER ARRAYs, PLANC-500 G; records and PLANC-100 F not measured) */
    {
        error_named(p, tt, PLANC_D_ILLEGAL_DATA_TYPE);
    }
    else if (value->kind == N_CALL && value->sym && !value->sym->std && value->type &&
             value->type->kind == TY_VOID)
    {
        /* a routine without an out-value where a value is wanted: the message names the
         * routine (probe TYP08, "pv =: i") */
        error_named(p, &p->t[value->tok], PLANC_D_ILLEGAL_DATA_TYPE);
    }
    else if (value->kind == N_INVALUE && value->type && value->type->kind == TY_VOID)
    {
        /* "@ =: n" in a routine with no in-value (PROGRAM): ILLEGAL DATA TYPE "@" (PLANC-500
         * G, a probe of 2026-12-11 with "@ =: n" and "5 @ =: n" in PROGRAM : main; probe
         * QK21 line 9) */
        error_named(p, &p->t[value->tok], PLANC_D_ILLEGAL_DATA_TYPE);
    }
    else if (value->kind == N_CALL && value->sym && value->sym->std && value->sym->type &&
             value->sym->type->out == &p->ty_void)
    {
        /* A standard routine with no out-value (OPEN, CLOSE, DISPOSE, BLOCKSIZE: the out-type
         * of their entries, predeclare): as the source of a store ILLEGAL DATA TYPE with the
         * word (probes STL24, STL28, exp/QO08), and CLOSE(f) as a statement is taken (probes
         * file/FI02, FI07). */
        error_named(p, &p->t[value->tok], PLANC_D_ILLEGAL_DATA_TYPE);
    }
    else if (value_fits(p->lay, value, target->type, 0))
    {
        misfit(p, value_fits(p->lay, value, target->type, 0), tt);
    }
    else if (target->kind == N_NAME && target->sym && target->sym->formal &&
             !(target->type->access & ACC_WRITE) &&
             (target->type->kind == TY_INTEGER || target->type->kind == TY_BOOLEAN ||
              target->type->kind == TY_ENUM || target->type->kind == TY_POINTER))
    {
        /* a parameter that is not WRITE cannot be stored into, with =: or with :=:
         * (probe BE25: INTEGER, INTEGER1, BOOLEAN and enumeration parameters; probe BE18:
         * a pointer parameter; an element of an array parameter is taken) */
        error_named(p, tt, PLANC_D_ILLEGAL_DATA_TYPE);
    }
    else if (target->kind == N_NAME && target->sym && target->sym->formal &&
             !(target->type->access & ACC_WRITE) && target->type->kind == TY_ARRAY &&
             (p->lay->machine == 100 ||
              (target->type->base && target->type->base->kind == TY_BYTE)))
    {
        /* a BYTES parameter that is not WRITE cannot be stored into either: a text, another
         * BYTES or one value, ILLEGAL DATA TYPE with the name of the parameter (PLANC-500 G
         * and PLANC-100 F: probes TM10, TM20, TM22, TM23, XB03; PLANC-100 F also for an INTEGER
         * ARRAY parameter, TM21 - not measured on PLANC-500 G, so not given there) */
        error_named(p, tt, PLANC_D_ILLEGAL_DATA_TYPE);
    }
}

/* FORCE takes the stored value as it is, so the two types must have the same size (RM
 * 6683). When they have not, the real compiler warns and goes on (probe DCL36: INTEGER
 * FORCE INTEGER1, INTEGER1 FORCE INTEGER, INTEGER FORCE INTEGER2; a pointer FORCE
 * INTEGER and INTEGER FORCE INTEGER4 are taken). The simple types are looked at, and a
 * record on the left (check_force); FORCE between arrays is not measured. */
static int force_size(const target_layout *L, const fe_type *t, uint32_t *size)
{
    uint32_t align;
    if (!t)
    {
        return 0;
    }
    switch (t->kind)
    {
    case TY_INTEGER:
    case TY_BOOLEAN:
    case TY_ENUM:
    case TY_BYTE:
    case TY_REAL:
        return type_size(L, t, size, &align);
    case TY_POINTER:
        return t->base && t->base->kind != TY_ARRAY && type_size(L, t, size, &align);
    default:
        return 0;
    }
}

static void check_force(parser *p, const planc_token *at, const fe_type *from, const fe_type *to)
{
    uint32_t a;
    uint32_t b;
    uint32_t align;
    /* A record on the left is looked at by its size too: a record of two INTEGERs FORCE
     * INTEGER warns (probe QG03), a record of one INTEGER FORCE INTEGER is taken (QG26).
     * A record behind FORCE (on the right) is not measured. */
    int from_ok = from && from->kind == TY_RECORD ? type_size(p->lay, from, &a, &align)
                                                  : force_size(p->lay, from, &a);
    if (from_ok && force_size(p->lay, to, &b) && a != b)
    {
        diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_ILLEGAL_CONVERT,
                planc_message_text(PLANC_D_ILLEGAL_CONVERT));
    }
}

/* How one pass of the operator loop of parse_expr ends. */
typedef enum
{
    ES_CONTINUE, /* *left has grown: read on */
    ES_BREAK,    /* the operator belongs to the caller: stop */
    ES_RETURN    /* a store target was refused: return *left as it stands */
} expr_step;

/* The data type behind CONVERT or FORCE (R-094). */
static void infix_type_operand(parser *p, const planc_token *t, const fe_sym *y, fe_node *call,
                               const fe_node *left)
{
    fe_node *tn = node(p, N_TYPE);
    tn->type = parse_type(p);
    add(p, call, tn);
    call->type = tn->type;
    if (strcmp(y->key, "FORCE") == 0 && !p->failed)
    {
        check_force(p, t, left->type, tn->type);
    }
    if (strcmp(y->key, "CONVERT") == 0 && !p->failed && tn->type == &p->ty_err)
    {
        /* the type was a name that is not declared (its message is out already) and
         * the type parser returned the error marker: CONVERT goes on, warns, and the
         * call is ILLEGAL DATA TYPE (probe TYN11) */
        diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_ILLEGAL_CONVERT,
                planc_message_text(PLANC_D_ILLEGAL_CONVERT));
        error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
        p->failed = 0;
    }
}

/* The right operand of IN with no brackets, once read (`e`: the operand, or the N_LIST of a ","
 * tree). PLANC-500 G, the IN routine 08011249 (from 0800F401, code 17H, when the IN node is
 * made): it goes into both operands of a "," node (code 2EH, 08011263-080112BE), takes a ":"
 * node as a range (code 2FH, 080112F4), and an operand whose type is an array (class 9,
 * 080113D6) with a dimension count +28 other than 1 gives MULTIDIMENSIONAL ARRAY NOT ALLOWED
 * HERE "<name>" (080113EA-080113FF, descriptor 0800AE6C, through 0800500A). Ours: a name whose
 * type is an array of arrays (INTEGER ARRAY ARRAY), the first one met left to right. The error
 * goes to the expression's catcher (0800E41E): symbols to one of kind 18H-2FH, so an IF goes on
 * at THEN and a statement ends at its end, nothing more said (probes dcl/K4P161, K4P163,
 * K4P164, K4P166; an element m(1) is a one-dimension array and is taken, K4P165; PLANC-100 F
 * the same for all six, tests/oracle100-fe). A name of an
 * array of arrays in brackets, i IN (1, m), is not measured and not checked. */
static void in_operand_check(parser *p, fe_node *e)
{
    uint32_t k;
    fe_node *bad = NULL;
    if (!e || p->failed)
    {
        return;
    }
    if (e->kind == N_LIST)
    {
        for (k = 0; k < e->nkids && !bad; k++)
        {
            fe_node *x = e->kids[k];
            if (x && x->kind == N_NAME && x->type && x->type->kind == TY_ARRAY && x->type->base &&
                x->type->base->kind == TY_ARRAY)
            {
                bad = x;
            }
        }
    }
    else if (e->kind == N_NAME && e->type && e->type->kind == TY_ARRAY && e->type->base &&
             e->type->base->kind == TY_ARRAY)
    {
        bad = e;
    }
    if (!bad)
    {
        return;
    }
    error_named(p, &p->t[bad->tok], PLANC_D_MULTIDIM_ARRAY);
    while (tk(p)->kind != PLANC_TOK_EOS && tk(p)->kind != PLANC_TOK_EOF && !stops_catcher(tk(p)))
    {
        next(p);
    }
    p->failed = 1;
}

/* The one operand of an infix routine that takes a single parameter. */
static void infix_param_operand(parser *p, const fe_sym *y, fe_node *call)
{
    /* the right side of IN is a set, a list or an implied range (RM 5645) */
    int saved = p->ranges;
    /* ... and the right side of INSERT, APPEND and REMOVE is a set or the
     * pointer implied range of a linked list, head:link (RM 5999-6006) */
    if (y->std && (strcmp(y->key, "IN") == 0 || strcmp(y->key, "INSERT") == 0 ||
                   strcmp(y->key, "APPEND") == 0 || strcmp(y->key, "REMOVE") == 0))
    {
        p->ranges = 1;
    }
    if (y->std && strcmp(y->key, "IN") == 0 && is_punct(p, '('))
    {
        /* a list of values in parentheses: i IN (1, 5, 9) (RM 5645; probe
         * BE22). One value in parentheses is just that value. */
        fe_node *list = node(p, N_LIST);
        parse_list(p, list, 1);
        if (list->nkids == 1 && list->kids[0])
        {
            add(p, call, parse_postfix(p, list->kids[0]));
        }
        else
        {
            add(p, call, list);
        }
    }
    else if (y->std && strcmp(y->key, "IN") == 0)
    {
        /* "," is an operator of strength 6 in PLANC-500 G (its entry 08013C74, kind 34, word
         * at +24 1AE00000: strength 6 in bits 26-29, operation code 2EH), ":" 7, "+" 8 and IN 5.
         * So the right operand of IN, read above strength 5, takes "a:b, c" as one "," tree,
         * and the IN routine (code 17H, 0800F401 -> 080111E7) walks it: 08011249 goes into
         * both operands of a node whose operator code is 2EH (08011263-080112BE). "IF n IN
         * 1:2, 5", "n IN 1, 3+2" and "n IN 9, 4:6" are taken and TRUE for n = 5 (probe
         * exp/QO02, PLANC-500 G and PLANC-100 F). Each operand behind a "," is read above
         * strength 6 (left to right). Kept as the list IN takes in brackets. Where else a ","
         * tree is read (INSERT, APPEND, REMOVE, a statement) is not read here. */
        fe_node *first = parse_expr(p, y->prio + 1);
        if (is_punct(p, ',') && !p->failed)
        {
            fe_node *list = node(p, N_LIST);
            add(p, list, first);
            while (!p->failed && accept_punct(p, ','))
            {
                add(p, list, parse_expr(p, 7));
            }
            add(p, call, list);
            in_operand_check(p, list);
        }
        else
        {
            add(p, call, first);
            in_operand_check(p, first);
        }
    }
    else
    {
        add(p, call, parse_expr(p, y->prio + 1));
    }
    p->ranges = saved;
}

/* A value routine written between operands: value routine [parameters]. */
static expr_step infix_call_step(parser *p, int min, const planc_token *t, fe_sym *y,
                                 fe_node **left)
{
    fe_node *call;
    if (y->prio < min)
    {
        return ES_BREAK;
    }
    call = node(p, N_CALL);
    call->sym = y;
    call->type = y->type->out;
    add(p, call, *left);
    next(p);
    if (y->infix_type)
    { /* CONVERT, FORCE: a data type (R-094) */
        infix_type_operand(p, t, y, call, *left);
    }
    else if (y->type->nparams == 1)
    {
        infix_param_operand(p, y, call);
    }
    else if (y->type->nparams != 0)
    {
        parse_args(p, call);
    }
    else if (y->type->params_dropped && is_punct(p, '('))
    {
        /* a call with arguments of a STANDARD routine whose parameter list was dropped
         * (parse_routine_type): ILLEGAL DATA TYPE "<routine>", one message for the
         * statement (RS34 line 14, RS36 line 11). The same message as for a routine
         * without parameters written with "(" in front of a value (TYP08); the infix form of
         * an ordinary routine without parameters is not measured. */
        error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
        return ES_BREAK;
    }
    if (y->std && strcmp(y->key, "IN") == 0)
    {
        call->type = &p->ty_bool; /* RM 6565: IN gives a BOOLEAN */
    }
    if (y->std)
    {
        check_std(p, call, t);
    }
    else
    {
        check_user_call(p, call, t, 1);
    }
    *left = call;
    inline_expand(p, y, t, call);
    return ES_CONTINUE;
}

/* A routine name written after a value is a call with that value as in-value even
 * when the routine takes none; the real compiler then complains about the type and
 * names the routine (probe DCL28: OUTPUT(...) OUTPUT(...) on one line). */
/* One of the infix words MOD, SHIFT, AND, OR, XOR, IN that the program declared as its own
 * data-element (the word then names the program's variable, BUGS.md A6). */
static int infix_word_declared(parser *p, const planc_token *t)
{
    static const char *const words[] = {"MOD", "SHIFT", "AND", "OR", "XOR", "IN"};
    const fe_sym *y = lookup(p, t->text);
    size_t i;
    if (!y || y->std || y->kind == SY_ROUTINE)
    {
        return 0;
    }
    for (i = 0; i < sizeof words / sizeof words[0]; i++)
    {
        if (strcmp(y->key, words[i]) == 0)
        {
            return 1;
        }
    }
    return 0;
}

/* Such a word behind a value: PLANC-500 G reads it as a call that needs a parameter list in
 * brackets and refuses the list (probes tests/oracle/dcl/SMD01-SMD08, SMD14, SMD16-SMD25,
 * STD06; the same for a module and a routine declaration, for all six words):
 *   "2 mod (3) =: n"  INVALID PARAMETER LIST "MOD" (also with "(3, 4)" and "(3) + 1")
 *   "2 mod 3 =: n"    EXPECTS "(" ILLEGAL SYNTAX "" and INVALID PARAMETER LIST "MOD": it goes on
 *                     as if the "(" had been there and reads the operand behind (a name, a
 *                     number, "-3", "ABS 3" alike); an operand it cannot read gives that
 *                     operand's message instead ("=:" and the end of the statement ILLEGAL
 *                     SYNTAX, "*" ILLEGAL DATA TYPE "*"). The rest of the statement is not read.
 * A plain variable behind a value (SMD06) gives two NO STORE warnings instead, as before. */
static void infix_word_variable_step(parser *p, const planc_token *t)
{
    fe_node *scratch = node(p, N_BLOCK);
    next(p);
    if (is_punct(p, '('))
    {
        parse_list(p, scratch, 0);
    }
    else
    {
        error_expects(p, "(");
        add(p, scratch, parse_expr(p, 2));
    }
    error_named(p, t, PLANC_D_INVALID_PARAMETER_LIST);
}

static void routine_name_after_value(parser *p, const planc_token *t)
{
    /* keys, cut to ten characters: "BIT_POSITI" is BIT_POSITION */
    static const char *const ends_value[] = {"SIZE", "ADDR",     "BIT_SIZE", "BIT_POSITI",
                                             "NEW",  "INISTACK", "MININDEX", "MAXINDEX"};
    fe_sym *r = lookup(p, t->text);
    size_t i;
    for (i = 0; r && r->kind == SY_ROUTINE && r->std && i < sizeof ends_value / sizeof ends_value[0];
         i++)
    {
        if (strcmp(r->key, ends_value[i]) == 0)
        {
            /* "i SIZE": the loop after an operand (0800F143) gets symbol kind 47H for SIZE
             * (0800F156), which is none of its operator kinds, so the expression ends at "i"
             * (0800F1B0, 0800FBE2), the statement gets the warning EXPRESSION DOES NOT STORE A
             * VALUE (0800D45C, 0800D467), and SIZE starts the next statement (0800D33C): its
             * operand is the end of the statement, ILLEGAL SYNTAX "END OF STATEMENT"
             * (0800F119). Trace of "i SIZE". The same messages for these eight words, each
             * then read as a statement (probe exp/QJ02: INISTACK gives MISPLACED STATEMENT,
             * MININDEX and MAXINDEX EXPECTS "("). Nothing is read here; the word is left for
             * the next statement. CONVERT, FORCE, INSERT, APPEND, REMOVE and MONITOR_CALL go
             * the other way (0800F1B3, measured: they give no warning first). */
            return;
        }
    }
    if (r && r->kind == SY_ROUTINE && r->std && peek1(p)->kind == PLANC_TOK_EOS &&
        r->type->nparams == 1 && !r->store_operand)
    {
        /* a predeclared word that takes one parameter: the parameter list reader (0800FC5B)
         * sees a count other than FFH in the routine's entry (0800FC9A) and, for a count of 1,
         * reads the operand with no "(" (0800FD56, call of 0800FE10): only ILLEGAL SYNTAX "END
         * OF STATEMENT". Trace of probe exp/QH04 ("q DISPOSE"); the same message for CLOSE,
         * ABS, IND, PRED, SUCC, FILESIZE and NOT (probe exp/QJ01). The one-parameter words
         * that give the warning EXPRESSION DOES NOT STORE A VALUE first (SIZE, ADDR, NEW, ...;
         * probe exp/QJ02) are not built and keep the message below. */
        next(p);
        error_syntax(p);
        return;
    }
    if (r && r->kind == SY_ROUTINE && r->std && peek1(p)->kind == PLANC_TOK_EOS)
    {
        /* a predeclared routine word behind a value with the end of the statement after it:
         * the reader of its parameter list (0800FC5B, called at 0800F3D0) expects "(" and
         * then reads an operand: EXPECTS "(" ILLEGAL SYNTAX "END OF STATEMENT", then ILLEGAL
         * SYNTAX "END OF STATEMENT" from the operand reader (0800F104); the version check
         * is not reached. Trace of probe pre/CSX28 ("7 OUTPUT"). Other words behind the
         * routine word are not measured and keep the message below. */
        next(p);
        error_expects(p, "(");
        p->failed = 0;
        error_syntax(p);
        return;
    }
    if (r && r->kind == SY_ROUTINE)
    {
        error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
        /* the call is read all the same, its parameters with it: the IF of tutorial
         * T0503 line 9 ("IF n = 5 OUTPUT(1,'A','d$') ENDIF") expects THEN at the
         * ENDIF behind them */
        next(p);
        if (is_punct(p, '('))
        {
            fe_node *scratch = node(p, N_BLOCK);
            parse_list(p, scratch, 0);
        }
    }
}

/* THE "," IS STRONGER THAN NOT, AND, OR AND XOR, WEAKER THAN IN AND THE
 * RELATIONS (probes XN03-XN44, PLANC-100 F and PLANC-500 G give the same):
 * the operand of a word of strength 4 and below, read at 3 to 5, takes the
 * list behind it. "r2(NOT i, j)" is NOT (i, j): one parameter, so INVALID
 * PARAMETER LIST "R2"; "r2(i AND j, 3)" is i AND (j, 3), ILLEGAL DATA TYPE
 * "AND". A list of a BOOLEAN and an integer is ILLEGAL DATA TYPE "," (XN33).
 * Read at the strength of a relation or above, the comma ends the operand. */
static void comma_list_step(parser *p, fe_node **left)
{
    fe_node *list = node(p, N_LIST);
    ty_class first = class_of((*left)->type);
    int mixed = 0;
    list->tok = (*left)->tok;
    list->ivalue = 1; /* a list made from a comma behind a weak word */
    add(p, list, *left);
    while (!p->failed && is_punct(p, ','))
    {
        const planc_token *comma = tk(p);
        fe_node *item;
        next(p);
        item = parse_expr(p, 6);
        add(p, list, item);
        if (item && first != C_UNKNOWN && class_of(item->type) != C_UNKNOWN &&
            class_of(item->type) != first && !mixed)
        {
            mixed = 1;
            error_named(p, comma, PLANC_D_ILLEGAL_DATA_TYPE);
        }
    }
    *left = list;
}

/* "5 =: -a": the real compiler's store reads an operator word as its
 * target, and the store becomes a call of that operator with the stored
 * value as its first operand (0800F49F, 0800F52A); its second is read above
 * the operator's own strength (0800FE10). So "5 =: -a" is "5 - a", which
 * stores nothing: the warning EXPRESSION DOES NOT STORE A VALUE (probe
 * STO05). Measured for "-", "*" and "><" (dcl/STQ08, STQ10); the other binary
 * operators are entries of the same kind and class in the real compiler's table. */
static void store_as_binary(parser *p, fe_node **left)
{
    const planc_token *opt;
    fe_node *bin = node(p, N_BINARY);
    next(p);
    opt = tk(p);
    bin->op = opt->sub;
    next(p);
    add(p, bin, *left);
    add(p, bin, parse_expr(p, binary_strength(opt->sub) + 1));
    bin->type = check_binary(p, bin, opt);
    *left = bin;
}

/* Checks the token after "=:" or ":=:". Returns 1 when it cannot be stored into (the
 * message is out and the rest of the statement is given up), 0 when the target is read on. */
static int shadow_kind(parser *p, const planc_token *t, int *klass);

/*
 * A ROUTINE AS THE TARGET OF A STORE: "a =: rtn" CALLS rtn WITH a AS ITS IN-VALUE
 *
 * Rule: "value =: rtn", with rtn a routine of the program that has an in-value, is a call
 *   of rtn with the value as its in-value; the out-value is dropped. In "i =: rtn =: j"
 *   the value that goes on to j is i, not the out-value of rtn (RM ND-60.117.5 section
 *   7.3, p.183: "then the value of i will be the value stored in j, not the out-value of
 *   the routine invocation").
 * Evidence: PLANC-500 G, tests/oracle dcl/QR24 "a =: rtn" (W1 := a; CALL rtn,0B; IF K
 *   RET), exp/QE30 and exp/QF05 "i =: rtn =: j" (the same call, then W2 := i; W2 =: j);
 *   docs/measurements/cross-compiler-gaps-2026-12-17.md row 19.
 * Limit: "=:" (not ":=:"), a routine of the program (not a standard one, not a family)
 *   with an in-value and no parameters - the shape of the three probes. A routine with a
 *   VOID in-value keeps ILLEGAL DATA TYPE "<routine>" (probes dcl/STO02, STO09); a
 *   routine with parameters was not measured and keeps it too. The lowering takes it
 *   further only where it was measured (lower.c, store_into_routine_call).
 */
static int store_into_routine(int op, const fe_sym *r)
{
    return op == PLANC_OP_STORE && r->type && r->type->kind == TY_ROUTINE && r->type->in &&
           r->type->in->kind != TY_VOID && r->type->nparams == 0 && !r->family;
}

/* `op` is the store operator in front of the target (PLANC_OP_STORE or the :=: one) */
static int store_target_refused(parser *p, int op)
{
    if (tk(p)->kind == PLANC_TOK_IDENT && !lookup(p, tk(p)->text))
    {
        /* probe LEX08: an unknown name as the target has its own message (also
         * program ch02/T0208 of docs/tutorial/new-findings.md B.1, "30 =: pears",
         * and the name of the module itself, probe MOD05). */
        error_named(p, tk(p), PLANC_D_ILLEGAL_STORE_OPERAND);
        next(p);
        return 1;
    }
    {
        /* WHAT CANNOT BE STORED INTO (BUGS.md A6, closed 2026-10-12;
         * docs/measurements/frontend-2026-10-12.md section 4). The token after
         * "=:" or ":=:" is named in ILLEGAL OPERAND FOR STORE OPERATOR "<token>"
         * when it is
         *   a number, a character or a text       ""        STO01, STO04, STO03,
         *                                                   ch03/T0312, STO06
         *   TRUE, NIL, a type word                "TRUE"    STO04, STO07, STO09
         *   "("                                   "("       STO05
         *   a CONSTANT, an enumeration value,     "KC"      STO01, STO07, STO02,
         *   a type name                                     STO03, ch07/T0707
         * and the rest of the statement is given up (one message each). A
         * routine name there is ILLEGAL DATA TYPE "<name>" (STO02 "5 =: r1",
         * STO09 "5 =: main"). FALSE and the type words other than INTEGER are in
         * the list as the same kind of word as the ones probed.
         * Believed before: only an unknown name gets the message, "a number or a
         * constant gets none" - they went on to the lowering and were refused
         * there with a text of ours.
         * A standard word of the list `nostore` (SIZE, NEW, ADDR, ...) is this message too,
         * declared again or not (STG01, STH01-STH21; ch15/T1508). "5 =: -a" is above
         * (STO05). */
        const planc_token *tt = tk(p);
        fe_sym *tsym = tt->kind == PLANC_TOK_IDENT ? lookup(p, tt->text) : NULL;
        int literal =
            tt->kind == PLANC_TOK_INT || tt->kind == PLANC_TOK_CHAR || tt->kind == PLANC_TOK_STRING;
        int bad = (tt->kind == PLANC_TOK_PUNCT && tt->sub == '(') ||
                  (tt->kind == PLANC_TOK_KEYWORD &&
                   (tt->sub == PLANC_KW_TRUE || tt->sub == PLANC_KW_FALSE ||
                    tt->sub == PLANC_KW_NIL || starts_type(p))) ||
                  (tsym && (tsym->kind == SY_CONST || tsym->kind == SY_ENUMLIT ||
                            tsym->kind == SY_TYPE || tsym->store_operand));
        if (tt->kind == PLANC_TOK_OP && fe_operator_kind(tt->sub) != 0 &&
            fe_operator_kind(tt->sub) != 0x04)
        {
            /* The store reads its target (0800F457) and takes kind 3FH (0800F46C) or kind 4
             * (0800F49B); any other kind goes to 0800F500: ILLEGAL OPERAND FOR STORE OPERATOR
             * "<word>" and the statement is given up. The operator kinds are the real entries
             * (stmt.c, fe_operator_kind): "=:", ":=:", ":=", "=", "++", "--", ":", "?" and a run
             * that is no operator ("[") - probes dcl/STQ01-STQ07, STQ09, STQ12, STQ13, K4P17. */
            error_named(p, tt, PLANC_D_ILLEGAL_STORE_OPERAND);
            next(p);
            return 1;
        }
        if (tt->kind == PLANC_TOK_PUNCT && tt->sub != '(')
        {
            /* A sign: the same check (0800F46C, 0800F49B) on the sign's symbol kind
             * (shadow_kind): ")" is 31H, "," 34H, "?" 32H, "." 35H - not 3FH or 4, so ILLEGAL
             * OPERAND FOR STORE OPERATOR "<sign>" (0800F500) and the expression's catcher goes
             * on from it: the rest of the line is gone (probe dcl/K4P107: "a + 1 =: )",
             * "a + 1 =: ) b", "3 =: , b", "b =: ) =: a"). "@" is kind 4 and is read as the
             * operand; "(" is above (bad). */
            int klass;
            int kind = shadow_kind(p, tt, &klass);
            if (kind != 0x3F && kind != FE_KIND_VALUE)
            {
                error_named(p, tt, PLANC_D_ILLEGAL_STORE_OPERAND);
                next(p);
                return 1;
            }
        }
        if (stops_catcher(tt))
        {
            /* A word of symbol kind 18H to 2EH (stops_catcher). The store reads its target
             * (nd500/planc-500-g00.asm 0800F457); a kind that is not 3FH or 4 is ILLEGAL OPERAND
             * FOR STORE OPERATOR "<word>" (0800F500, descriptor 0800A6F8, through 0800500A).
             * The expression's catcher (0800E41E) stops at once at a kind of 18H to 2FH and puts
             * the word back; the statement's catcher (0800D344) ends the statement normally, and
             * the word starts the next statement. Probes LEX114 and tests/oracle100-fe FLEX101:
             * "1 =: assertfalsex" gives ILLEGAL OPERAND FOR STORE OPERATOR "ASSERTFALS" and then
             * ILLEGAL SYNTAX "ASSERTFALS". Only ASSERTFALSE is measured; the other words are the
             * same path in the code. */
            error_named(p, tt, PLANC_D_ILLEGAL_STORE_OPERAND);
            p->failed = 0;
            return 1;
        }
        if (literal)
        { /* no name: two quotes, also for a text (STO03) */
            error_text(p, tt, PLANC_D_ILLEGAL_STORE_OPERAND,
                       msg_word(PLANC_D_ILLEGAL_STORE_OPERAND, ""));
            next(p);
            return 1;
        }
        if (bad && tsym && tsym->store_operand)
        {
            /* a standard word is named as the real compiler's table has it, cut to
             * ten characters: "BIT_POSITI" (probe STF05) */
            char buf[300];
            planc_message_put(PLANC_D_ILLEGAL_STORE_OPERAND, buf, sizeof buf, 100, tsym->key,
                              NULL);
            error_text(p, tt, PLANC_D_ILLEGAL_STORE_OPERAND, buf);
            next(p);
            return 1;
        }
        if (bad)
        {
            error_named(p, tt, PLANC_D_ILLEGAL_STORE_OPERAND);
            next(p);
            return 1;
        }
        if (tsym && tsym->kind == SY_ROUTINE && !tsym->std && !store_into_routine(op, tsym))
        {
            error_named(p, tt, PLANC_D_ILLEGAL_DATA_TYPE);
            next(p);
            return 1;
        }
    }
    return 0;
}

/* =: and :=: (left strength 1; the target is ONE operand, strength 12); the result goes on
 * as the left operand of what follows (probe EXP01). */
static expr_step store_step(parser *p, int min, const planc_token *t, fe_node **left)
{
    fe_node *st;
    if (1 < min)
    {
        return ES_BREAK;
    }
    /* the target is an operator of kind 4 (fe_operator_kind; 0800F49B, class B at 0800F4A1):
     * the store becomes a call of the operator. Taken for the binary operators of
     * binary_strength: probes STO05 ("-"), dcl/STQ08 ("*"), STQ10 ("><"). */
    if (t->sub == PLANC_OP_STORE && peek1(p)->kind == PLANC_TOK_OP &&
        fe_operator_kind(peek1(p)->sub) == 0x04 && binary_strength(peek1(p)->sub) > 0)
    {
        store_as_binary(p, left);
        return ES_CONTINUE;
    }
    if (t->sub == PLANC_OP_STORE && peek1(p)->kind == PLANC_TOK_IDENT)
    {
        /* The same for an operator word found as its predeclared entry (fe_word_operator:
         * kind 4 class B, 0800F49B, 0800F4A1): the call of the operator is made with the stored
         * value as its first operand (080114DE) and its form is chosen with the operand behind
         * (0800FC17). AND, OR, SHIFT: "2 =: AND n" is "2 AND n", EXPRESSION DOES NOT STORE A
         * VALUE (probes dcl/K4P32, K4P36, K4P37, K4P46-K4P48). NOT and ABS have no form with
         * a first operand (they take no in-value, predeclare): the operand behind is read
         * first, so the end of the statement there is ILLEGAL SYNTAX "END OF STATEMENT"
         * (probes dcl/STH01, STH02), and a good operand gives ILLEGAL DATA TYPE "<word>"
         * (probes dcl/K4P34, K4P35). The operand is read at the word's own strength, the field of
         * bits 26-29 of the word at +24 of its symbol entry (read at 0800FC90, passed through
         * 0800FE10 to the expression reader 0800E416): NOT 4 (entry 08015776, word 10E00000),
         * ABS 11 (08015386, 2C900000), the prio of the std table in predeclare. The operand
         * takes a stronger operator and stops at one as strong or weaker: "NOT n + q" and
         * "NOT n > q" read q (ILLEGAL SYNTAX "Q"), "NOT n AND q", "ABS n + q", "ABS n * q",
         * "ABS n ** q" stop before it (ILLEGAL DATA TYPE; probes dcl/K4P56-K4P61). Same on
         * PLANC-100 F. */
        fe_sym *w = lookup(p, peek1(p)->text);
        if (w && w->std && w->kind == SY_ROUTINE &&
            fe_operator_kind(fe_word_operator(w->key)) == 0x04)
        {
            const planc_token *wt;
            fe_node *scratch;
            next(p);
            wt = tk(p);
            if (w->type->in && w->type->in->kind != TY_VOID)
            {
                return infix_call_step(p, 0, wt, w, left);
            }
            next(p);
            scratch = node(p, N_BLOCK);
            add(p, scratch, parse_expr(p, w->prio + 1));
            if (!p->failed)
            {
                error_named(p, wt, PLANC_D_ILLEGAL_DATA_TYPE);
            }
            return ES_RETURN;
        }
    }
    st = node(p,t->sub == PLANC_OP_STORE ? N_STORE : N_CHANGE);
    next(p);
    add(p, st, *left);
    if (store_target_refused(p, t->sub))
    {
        *left = st;
        return ES_RETURN;
    }
    if (tk(p)->kind == PLANC_TOK_IDENT && lookup(p, tk(p)->text) &&
        lookup(p, tk(p)->text)->kind == SY_ROUTINE && !lookup(p, tk(p)->text)->std)
    {
        /* "value =: rtn" (store_into_routine, RM p.183): a call of rtn with the value as
         * in-value, marked NF_STORE_INTO; the N_STORE node made above is not used. The
         * value that goes on is the in-value, so the call has its type. */
        const planc_token *rt = tk(p);
        fe_node *call = node(p, N_CALL);
        call->sym = lookup(p, rt->text);
        sym_bind(p, rt, call->sym, 0);
        call->type = (*left)->type;
        call->flags |= NF_STORE_INTO;
        add(p, call, *left);
        next(p);
        check_user_call(p, call, rt, 1);
        *left = call;
        return ES_CONTINUE;
    }
    add(p, st, parse_expr(p, 12));
    if (!p->failed && (*left)->kind == N_RANGE &&
        (*left)->op == PLANC_OP_COLON)
    {
        /* "n : 1 =: n" and "n : 1 :=: n" (probes dcl/K4P237, K4P246-K4P249, PLANC-500 G and
         * PLANC-100 F alike; also in brackets, "(n : 1) =: n"): the store reads its
         * target, a data element (kind 4, class not B: 0800F49B, 0800F4A1), as an expression of
         * strength 12 (0800F4D7-0800F4FC); then (0800F5F8-0800F62F) a left operand that is an
         * operator node (class 1 in bits 24-27 of +4) whose operator has operation code 2EH
         * (",") or 2FH (":") gives ILLEGAL SYNTAX "<operator>" (descriptor 0800A704, through
         * 0800500A) and the expression's catcher (0800E41E) gives up the statement. Read in an
         * nd500x trace of the compile of "=:"; for ":=:" only the messages are measured. Built
         * for ":" here. "n , 1 =: n" gives ILLEGAL SYNTAX "," on G and F (dcl/K4P272); ours
         * gives the same message by another path, not through this test (not traced; the
         * G path for "," is read only as far as the operation code 2EH above). */
        error_named(p, &p->t[(*left)->tok], PLANC_D_ILLEGAL_SYNTAX);
    }
    st->type = (*left)->type;
    check_store(p, st);
    *left = st;
    return ES_CONTINUE;
}

/* A binary operator or the range colon.
 * ":" is a binary operator wherever an expression is read (in the real
 * compiler kind 33H, priority 7, taken by the operator loop 0800F18A): "3 :"
 * in a statement is read without a message and its operand follows (probe
 * LEX40: "3 : =: b" gives only ILLEGAL SYNTAX "=:"). Until 2026-10-15 ours took
 * it only inside a range. Not after a type: "INTEGER : late" or "mychar : x"
 * behind a statement is ILLEGAL SYNTAX ":" (probes DCL20, DCL26, DCL27) - a
 * type is no operand there. */
static expr_step binary_step(parser *p, int min, const planc_token *t, fe_node **left)
{
    /* an array value read from a type word (type_value_operand, ivalue 1) is an operand */
    int s = (t->sub == PLANC_OP_COLON && !p->ranges && (*left)->kind == N_TYPE &&
             !(*left)->ivalue)
                ? 0
                : binary_strength(t->sub);
    fe_node *bin;
    int range_how;
    if (s == 0 || s < min)
    {
        return ES_BREAK;
    }
    bin = node(p, t->sub == PLANC_OP_COLON ? N_RANGE : N_BINARY);
    bin->op = t->sub;
    next(p);
    add(p, bin, *left);
    if (t->sub == PLANC_OP_COLON && (*left)->type && (*left)->type->kind == TY_POINTER &&
        (*left)->type->base && (*left)->type->base->kind == TY_RECORD &&
        tk(p)->kind == PLANC_TOK_IDENT && find_in((*left)->type->base->fields, tk(p)->text))
    {
        /* a pointer implied range, first:link - after the colon stands the name of
         * the component that links the records (RM 3332, 4281; probe BE19) */
        fe_node *link = node(p, N_NAME);
        link->sym = find_in((*left)->type->base->fields, tk(p)->text);
        sym_bind(p, tk(p), link->sym, 0);
        link->type = link->sym->type;
        next(p);
        add(p, bin, link);
    }
    else if (t->sub == PLANC_OP_COLON && tk(p)->kind == PLANC_TOK_IDENT &&
             !(peek1(p)->kind == PLANC_TOK_PUNCT && peek1(p)->sub == '(') &&
             lookup(p, tk(p)->text) && lookup(p, tk(p)->text)->kind == SY_COMPONENT)
    {
        /* the name of a record component of another record as the right operand of ":":
         * PLANC-500 G and PLANC-100 F take it as an operand with its type, not as QUALIFIER
         * REQUIRED (the checks below then name it): "pp : q" with q a component of the record
         * pp points at, and a pointer to INTEGER, NOT A RECORD "Q" (dcl/K4P336, K4P337,
         * K4P340), "ip : q" the same (K4P339), "op : q" with q a component of op's record
         * pointing at a record with no q, NOT A RECORD COMPONENT "Q" (K4P341-K4P344), "i : q"
         * ILLEGAL DATA TYPE ":" (K4P356). Not measured with "(" behind the name. */
        fe_node *comp = node(p, N_NAME);
        comp->sym = lookup(p, tk(p)->text);
        sym_bind(p, tk(p), comp->sym, 0);
        comp->type = comp->sym->type;
        next(p);
        add(p, bin, comp);
    }
    else
    {
        add(p, bin, parse_expr(p, s + 1)); /* same strength: left to right */
    }
    if (bin->kind == N_RANGE && bin->kids[0]->kind == N_TYPE && bin->kids[0]->ivalue &&
        !p->failed)
    {
        /* ":" after an array value read from a type word, with a right operand that was read
         * (a number, a data-element, "5 + 1"): ILLEGAL DATA TYPE "" - the version check of
         * ":" (0800A1BA, called at 0800F3E3) wants a pointer on the left (0800B455 with class
         * 8 at 0800AC2F) and names the left operand's type, an array type with no name.
         * Probes FIB28, FIB29, FB28, FB29, FIC08. */
        char buf[200];
        planc_message_put(PLANC_D_ILLEGAL_DATA_TYPE, buf, sizeof buf, 0, "", NULL);
        error_text(p, t, PLANC_D_ILLEGAL_DATA_TYPE, buf);
    }
    if (bin->kind == N_RANGE && bin->nkids == 2 && !p->failed &&
        (range_how = range_types_refused(p, bin)) != RANGE_OK)
    {
        /* PLANC-500 G 0800AA14 for operation code 2FH (":"), the rules at range_types_refused
         * (types.inc). The error goes to the expression's catcher. Anywhere ":" is read:
         * "c IN (red:pear)", "i IN (1:red)", "i IN (1:x)", "i : red =: i", "IF i IN (1:red)
         * THEN", "x IN (1.0:2.0)", "ip : 1" (probes dcl/K4P297, K4P298, K4P300, K4P301,
         * K4P306, K4P307, K4P313-K4P316, K4P318, K4P319; G and F alike, traced on G). */
        if (range_how == RANGE_COLON)
        {
            error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
        }
        else if (range_how == RANGE_DOT_RECORD || range_how == RANGE_DOT_COMPONENT)
        {
            /* two pointers whose link does not fit (0800B32E, types.inc), named by the
             * right operand: dcl/K4P317, K4P324-K4P333, K4P335-K4P337, K4P339-K4P344,
             * K4P346, G and F alike */
            error_named(p, &p->t[bin->kids[1]->tok],
                        range_how == RANGE_DOT_RECORD ? PLANC_D_DOT_NOT_RECORD
                                                      : PLANC_D_DOT_NOT_COMPONENT);
        }
        else if (range_how == RANGE_DOT_UNREAD)
        {
            fe_refuse(p->res, &p->t[bin->kids[1]->tok],
                      "\":\" with two pointers and a right operand that is not a plain name "
                      "(not measured on the real compiler)");
        }
        else
        {
            const fe_node *named = bin->kids[range_how == RANGE_LEFT ? 0 : 1];
            type_named_message(p, t, PLANC_SEV_ERROR, named, named->type);
        }
        while (tk(p)->kind != PLANC_TOK_EOS && tk(p)->kind != PLANC_TOK_EOF &&
               !stops_catcher(tk(p)))
        {
            next(p);
        }
        p->failed = 1;
        bin->type = (*left)->type;
        *left = bin;
        return ES_CONTINUE;
    }
    if (bin->kind == N_BINARY && t->sub < PLANC_OP_COUNT && p->op_overwritten[t->sub])
    {
        error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
        bin->type = &p->ty_err;
    }
    else if (bin->kind == N_BINARY)
    {
        bin->type = check_binary(p, bin, t);
    }
    else
    {
        bin->type = (*left)->type;
    }
    *left = bin;
    return ES_CONTINUE;
}

/* "INTEGER ARRAY , t" (probe FIC11, PLANC-500 G): in a statement the operator loop of the real
 * compiler takes "," (symbol kind 34) as a binary operator when the flag at b.0x18 is 0
 * (0800F158, 0800F15D, then 0800F185 to the binary operator at 0800F1B3); the right operand
 * is read and an unknown name there is ILLEGAL SYNTAX "T" (the operand table's default,
 * 0800F104, 0800F119), the error goes up and the rest of the statement is skipped. Taken only
 * after an array value read from a type word (type_value_operand) with an unknown name behind
 * the ","; what the version check of "," does with a right operand that is read was not
 * measured. */
static void array_value_comma(parser *p, fe_node **left)
{
    fe_node *bin = node(p, N_BINARY);
    bin->op = ',';
    next(p);
    add(p, bin, *left);
    add(p, bin, parse_expr(p, 6));
    *left = bin;
}

static fe_node *parse_expr(parser *p, int min)
{
    fe_node *left = parse_operand(p);

    while (left && !p->failed)
    {
        const planc_token *t = tk(p);
        fe_sym *y = infix_routine(p);
        expr_step step = ES_CONTINUE;

        if (y)
        { /* value routine [parameters] */
            step = infix_call_step(p, min, t, y, &left);
        }
        else if (t->kind == PLANC_TOK_IDENT && infix_word_declared(p, t))
        {
            infix_word_variable_step(p, t);
            break;
        }
        else if (t->kind == PLANC_TOK_IDENT)
        {
            routine_name_after_value(p, t);
            break;
        }
        else if (p->comma_list && min >= 3 && min <= 5 && t->kind == PLANC_TOK_PUNCT &&
                 t->sub == ',')
        {
            comma_list_step(p, &left);
        }
        else if (t->kind == PLANC_TOK_PUNCT && t->sub == ',' && left->kind == N_TYPE &&
                 left->ivalue && !p->comma_list)
        {
            array_value_comma(p, &left);
        }
        else if (t->kind != PLANC_TOK_OP)
        {
            break;
        }
        else if (t->sub == PLANC_OP_STORE || t->sub == PLANC_OP_CHANGE)
        {
            step = store_step(p, min, t, &left);
        }
        else
        {
            step = binary_step(p, min, t, &left);
        }
        if (step == ES_BREAK)
        {
            break;
        }
        if (step == ES_RETURN)
        {
            return left;
        }
    }
    return left;
}

static void define_macro(parser *p); /* macros.inc */
static void misplaced_endmacro(parser *p);

#include "directives.inc"
#include "macros.inc"

/* ---- declarations ------------------------------------------------------------------ */

/* name ? [ , name ? ... ]: the "?" of the first name has been read. */
static void predeclare_routines(parser *p, fe_node *r, fe_type *rt, const planc_token *name)
{
    fe_sym *y = declare(p, name, SY_ROUTINE, rt);
    if (!y)
    {
        return;
    }
    y->pending = 1;
    if (sym_rec_of(p, y))
    {
        sym_rec_of(p, y)->info.predeclared = 1;
    }
    r->sym = y;
    int several = 0;
    while (accept_punct(p, ','))
    { /* name? , name? ... (RM 14480) */
        several = 1;
        if (tk(p)->kind == PLANC_TOK_IDENT)
        {
            fe_sym *more = declare(p, tk(p), SY_ROUTINE, rt);
            if (!more)
            {
                return;
            }
            more->pending = 1;
            if (sym_rec_of(p, more))
            {
                sym_rec_of(p, more)->info.predeclared = 1;
            }
            next(p);
        }
        accept_op(p, PLANC_OP_QUESTION);
    }
    if (is_kw(p, PLANC_KW_ALIAS) && peek1(p)->kind == PLANC_TOK_STRING)
    {
        /* "ROUTINE VOID,VOID : r1? ALIAS 'XR1'": PLANC-500 G takes it with no message and the
         * program runs (probe exp/QJ10, routines D-42). Read in G's object (row 17 of
         * docs/measurements/cross-compiler-gaps-2026-12-17.md): for a routine that is not
         * exported the text goes nowhere - no DEF, the call by offset - so it is read and
         * dropped. Which name an exported routine would get from it is not measured: that
         * is refused (lower.c, the routine headings). */
        size_t i;
        int exported = 0;
        for (i = 0; i < p->res->nexports; i++)
        {
            if (p->res->exports[i].module == p->sym_module &&
                strcmp(p->res->exports[i].key, y->key) == 0)
            {
                exported = 1;
            }
        }
        if (exported || several || (rt->mods & MOD_MAIN))
        {
            fe_refuse(p->res, tk(p),
                      "ALIAS on a predeclaration of an exported routine, a main program or "
                      "a list of routines");
        }
        p->res->predecl_alias = 1;
        next(p);
        next(p);
    }
}

/* The list of formal names behind the routine name, or the refusal of one on a main program.
 * Up to 64 names are kept in formals (our own limit, as in parse_routine_type: a formal name
 * after the 64th is dropped silently). *extra_comma is the first "," of names that have no
 * type. */
static void formal_name_list(parser *p, const fe_type *rt, const planc_token **formals,
                             int *nformals, const planc_token **extra_comma);

static void routine_formal_names(parser *p, const fe_type *rt, const planc_token **formals,
                                 int *nformals, const planc_token **extra_comma)
{
    if ((rt->mods & MOD_MAIN) && is_punct(p, '('))
    {
        /* A main program has no parameters and no values, and no way to write any
         * (BUGS.md A4, closed 2026-10-12): "PROGRAM : main(k)" is ILLEGAL SYNTAX "("
         * (probe MPG01), and a type between PROGRAM and the colon is EXPECTS ":" ILLEGAL
         * SYNTAX "<word>" (probes MPG02-MPG05; given by the caller). The rest of the
         * heading line is dropped and the body is compiled: the real compiler reports
         * nothing in the lines after it. It gives one more message on the heading line,
         * INISTACK INVOCATION MISSING - also when the body's first statement is the
         * INISTACK (MPG01 has it on line 5) - and so does ours since 2026-10-14 (BUGS.md
         * B2). Until this was built the list was read as formal names without a type and
         * the program was compiled with it. */
        if (!p->failed)
        {
            char buf[40];
            planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 0, tok_name(tk(p)), NULL);
            diag_at(p, tk(p), PLANC_SEV_ERROR, PLANC_D_ILLEGAL_SYNTAX, buf);
            diag_at(p, tk(p), PLANC_SEV_ERROR, PLANC_D_INISTACK_MISSING,
                    planc_message_text(PLANC_D_INISTACK_MISSING));
        }
        while (!is_eos(p))
        {
            next(p);
        }
    }
    else if (rt->params_dropped && is_punct(p, '('))
    {
        /* A STANDARD routine with an in-value has no parameters (parse_routine_type): its
         * list of names is ILLEGAL SYNTAX "(" and ILLEGAL SYNTAX "<first name>", whatever
         * the number of names, and the rest of the heading line is dropped. The names are
         * not declared. PLANC-500 G, probes RS34 line 8 (one name), RS36 (two names: only
         * the first is named), RS37. */
        int k;
        for (k = 0; k < 2 && !is_eos(p); k++)
        {
            char buf[160];
            planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 0, tok_name(tk(p)), NULL);
            diag_at(p, tk(p), PLANC_SEV_ERROR, PLANC_D_ILLEGAL_SYNTAX, buf);
            next(p);
        }
        while (!is_eos(p))
        {
            next(p);
        }
    }
    else if (accept_punct(p, '('))
    {
        formal_name_list(p, rt, formals, nformals, extra_comma);
    }
}

/* The formal names after "(" up to and including the ")". */
static void formal_name_list(parser *p, const fe_type *rt, const planc_token **formals,
                             int *nformals, const planc_token **extra_comma)
{
    {
        do
        {
            if (!name_token(p, tk(p)))
            {
                error_syntax(p);
                break;
            }
            if (*nformals < 64)
            {
                formals[(*nformals)++] = tk(p);
            }
            next(p);
            if (rt->nparams > 0 && *nformals == rt->nparams && is_punct(p, ','))
            {
                /* more names than parameter types: see extra_comma in parse_routine */
                *extra_comma = tk(p);
                while (!is_eos(p) && !is_punct(p, ')'))
                {
                    next(p);
                }
                break;
            }
        } while (accept_punct(p, ','));
        expect_punct(p, ')');
    }
}

/* MORE PARAMETER NAMES THAN PARAMETER TYPES
 *
 * Rule: three errors on the heading line, whatever the number of names that are
 *   too many - EXPECTS ")" ILLEGAL SYNTAX "," and twice ILLEGAL SYNTAX "," - and
 *   the routine is read on with the names that have a type; its body gets no
 *   message.
 * Evidence: PLANC-500 G, tests/oracle/dcl MS09 (one type, two names), MS11 (one
 *   type, three names), MS12 (two types, three names): the same three messages
 *   each time (BUGS.md B8 row 46). Until 2026-10-14 ours said nothing.
 */
static void report_extra_names(parser *p, const planc_token *extra_comma)
{
    char msg[200];
    expects_text(msg, sizeof msg, ")", ",");
    diag_at(p, extra_comma, PLANC_SEV_ERROR, PLANC_D_EXPECTS, msg);
    diag_at(p, extra_comma, PLANC_SEV_ERROR, PLANC_D_ILLEGAL_SYNTAX,
            msg_word(PLANC_D_ILLEGAL_SYNTAX, ","));
    diag_at(p, extra_comma, PLANC_SEV_ERROR, PLANC_D_ILLEGAL_SYNTAX,
            msg_word(PLANC_D_ILLEGAL_SYNTAX, ","));
}

/* The node keeps the formal parameters: the lowering needs to know which symbol is
 * parameter number i. */
static void declare_formals(parser *p, fe_node *r, const fe_type *rt,
                            const planc_token **formals, int nformals)
{
    int i;
    r->nformals = (uint32_t)nformals;
    r->formals = fe_alloc(p->res, (size_t)(nformals ? nformals : 1) * sizeof *r->formals);
    for (i = 0; i < nformals; i++)
    {
        fe_type *ft = i < rt->nparams ? rt->params[i] : &p->ty_err;
        r->formals[i] = declare_how(p, formals[i], SY_VAR, ft, 1);
        if (!r->formals[i])
        {
            /* the name is taken: an error, and in the body the name keeps the meaning it
             * had (probes DCL46, DCL62). The parameter itself still has its place. */
            r->formals[i] = new_sym(p, formals[i]->text, SY_VAR, ft);
            p->failed = 0;
        }
        r->formals[i]->formal = 1;
    }
}

/* The body of a routine up to and including its ENDROUTINE, and the checks on its end.
 * sym_index is the routine's symbol record, or -1. */
static void routine_body_and_end(parser *p, fe_node *r, const fe_type *rt, int32_t sym_index)
{
    p->main_pending = (rt->mods & MOD_MAIN) != 0; /* parse_statements: INISTACK */
    p->body_pending = 1;                          /* parse_statements: "type (" */
    int my_depth;
    int saved_lost = p->body_lost;
    p->shadow.depth++;
    my_depth = p->shadow.depth;
    p->body_lost = 0;
    p->shadow_entered++;
    add(p, r, parse_statements(p));
    if (!p->escape && p->orphan_open > 0 && is_kw(p, PLANC_KW_ENDROUTINE) &&
        p->orphan_end_tok != p->i + 1)
    {
        /* the body's list ended at this ENDROUTINE by another way than its ends_block
         * (stmt_list_closers): it is G's list meeting the word all the same */
        (void)orphan_end_run(p, 1, 0);
    }
    while (!p->escape && p->orphan_ptr != 0 && is_kw(p, PLANC_KW_ENDROUTINE))
    {
        /* The body's list met this ENDROUTINE while G still had a routine refused inside a
         * record entered (orphan_heading): G's list ran the routine end of that routine, not
         * of this one, and returned (orphan_routine_end). The declaration 08006EFA takes the
         * ENDROUTINE and puts back the routine it had kept, 0 at the outer level of the
         * module (08007561), and returns; G's 08008E38 still counts this routine, so the
         * statements behind it are read in it, by the module's list 08004620 (08004616),
         * the same list with the same table as a body's: in state 3 (08004E37), with no
         * routine name in the messages, until the next ENDROUTINE ends it (probe dcl/K4P256
         * lines 11-17; K4P90 and K4P255 line 10). Here: the same body read on. */
        if (p->orphan_end_tok != p->i + 1 || !p->body_sym)
        {
            /* the list ended at its own routine end with 08008E68 at an orphan: not traced.
             * The main program around is read as any routine: its INISTACK check 080076A9
             * gives nothing while 08008E38 is 2, nor after its declaration put back 0 (the
             * type read through 08008E68 = 0 is not the main program's, 080076CF; probe
             * dcl/K4P375, G and F) */
            fe_refuse(p->res, tk(p),
                      "ENDROUTINE whose routine end acts on a routine refused inside a record "
                      "(plan K4): not built");
            p->failed = 1;
            break;
        }
        p->orphan_end_tok = 0;
        p->orphan_ptr = 0;
        p->res->routine = NULL;
        p->body_lost = 1;
        next(p); /* the ENDROUTINE, taken by the declaration */
        p->body_pending = 1;
        p->main_pending = 0;
        add(p, r, parse_statements(p));
        while (!p->escape && !is_kw(p, PLANC_KW_ENDROUTINE) && tk(p)->kind != PLANC_TOK_EOF)
        {
            /* A word that ends our list (ENDRECORD in K4P90 and K4P255 line 10) is, in G's
             * module list, a statement the order check refuses: MISPLACED STATEMENT
             * "<word>" through 0800500A, the list's catcher (0800468C) drops the statement
             * and the list reads on (trace of K4P90). A word the check lets through: not
             * measured. */
            p->failed = 0;
            shadow_begin(p, tk(p), -1, 0);
            if (order_verdict(p, tk(p)) != 1)
            {
                fe_refuse(p->res, tk(p),
                          "a word that ends a list where the order check allows it, in a "
                          "routine read on after a routine refused inside a record (plan K4)");
                p->failed = 1;
                break;
            }
            error_named(p, tk(p), PLANC_D_MISPLACED);
            skip_statement(p);
            p->failed = 0;
            p->body_pending = 1;
            p->main_pending = 0;
            add(p, r, parse_statements(p));
        }
    }
    if (p->body_lost && !p->escape && is_kw(p, PLANC_KW_ENDROUTINE))
    {
        /* The ENDROUTINE that ends it runs the routine end with 08008E68 = 0: the reads
         * through it find the compiler's own zero data at 08000000 (k4-statement-codes-
         * 2026-12-13.md), so ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN comes whatever the
         * routine's type (08007900; on G and F, K4P256), unless a RETURN was read (08008E88 at
         * 080078A5). A RETURN directly before this ENDROUTINE (parse_return_statement) set
         * 08008E88 and no statement start cleared it: no warning (traced on dcl/K4P377: the
         * test at 080078A5 finds 1, the routine end goes on at 08007907; G and F). */
        const fe_node *body = r->kids[r->nkids - 1];
        if (body && body->kind == N_BLOCK && body->nkids > body->ivalue &&
            body->kids[body->nkids - 1]->kind == N_RETURN && p->lost_return == p->i + 1)
        {
            p->lost_return = 0;
        }
        else if (body && body->kind == N_BLOCK && body->nkids > body->ivalue &&
                 ends_routine(body->kids[body->nkids - 1]) != 0)
        {
            fe_refuse(p->res, tk(p),
                      "a RETURN at the end of a routine read on after a routine refused inside "
                      "a record (08008E88, plan K4): not built");
            p->failed = 1;
        }
        else
        {
            diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_RETURN_REQUIRED,
                    planc_message_text(PLANC_D_RETURN_REQUIRED));
        }
    }
    if (p->escape)
    {
        /* the body was left by the error of a malformed token: the catcher of the
         * declaration (080063DC) skips to the end of statement and passes the error on;
         * the routine has no ENDROUTINE here (recovery-2026-10-15.md, probe LEX67) */
        catcher_skip(p, 0);
    }
    else
    {
        /* A routine with an out-value must end with a RETURN (probes TYP09, DCL34, NMA6,
         * RRQ1 to RRQ3; docs/measurements/types-2026-10-12.md section 7). The warning is
         * given for a body with no statement (only declarations or nothing) and for the
         * last statements that were measured - a store, a call, an IF without ELSE, a
         * loop, a GO (ends_routine gives 0). For a handler or a labelled statement as
         * the last statement nothing was measured and no warning is given (section 8
         * of the same file): ends_routine gives -1, and only 0 is asked for here. */
        const fe_node *body = r->kids[r->nkids - 1];
        if (!p->inline_skip && !p->body_lost && is_kw(p, PLANC_KW_ENDROUTINE) && body && body->kind == N_BLOCK &&
            class_of(rt->out) != C_UNKNOWN && class_of(rt->out) != C_VOID &&
            (body->nkids <= body->ivalue || ends_routine(body->kids[body->nkids - 1]) == 0))
        {
            diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_RETURN_REQUIRED,
                    planc_message_text(PLANC_D_RETURN_REQUIRED));
        }
    }
    if (is_kw(p, PLANC_KW_ENDROUTINE) && !p->escape)
    {
        shadow_begin(p, tk(p), FE_KIND_ENDROUTINE, 0);
    }
    if (is_kw(p, PLANC_KW_ENDROUTINE) && !p->escape)
    {
        forward_types_left(p); /* probe FWD05: on this line */
        routine_undeclared_names(p);
        if (p->body_lost)
        {
            /* the routine end's walk of the scope 08008E0C (080079C8-08007A64) also finds
             * the routines refused inside a record at this depth whose routine end never
             * ran with 08008E68 at them: kind 4, byte +9 bit 0 set and bit 3 clear, NOT
             * PREVIOUSLY DECLARED "<name>" (K4P90, K4P255: M2; in K4P256 the ENDROUTINE of
             * line 10 ended M2 with 08008E68 at it, and no message comes). Bit 0 is set when
             * the heading is declared (0800BCAC); bit 3 is set by the routine end on the
             * routine 08008E68 points at (080133DE, in 08013202, called from 08007863); the
             * walk loads 01H for M2 in K4P90, 09H in K4P256 (traced, k4-routine-levels-
             * 2026-12-13.md). The routine around got no bit 3 (its routine end ran with
             * 08008E68 = 0), so the ENDMODULE walk (080055F8, 08005609: 01H) names it. */
            int k;
            for (k = 0; k < p->norphans; k++)
            {
                if (!p->orphans[k].marked && p->orphans[k].depth == my_depth)
                {
                    char buf[120];
                    planc_message_put(PLANC_D_NOT_DECLARED, buf, sizeof buf, 0,
                                      tok_name(p->orphans[k].name), NULL);
                    diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_NOT_DECLARED, buf);
                }
            }
            if (p->body_sym)
            {
                p->body_sym->end_lost = 1; /* late_undeclared_names */
            }
            p->norphans = 0;
        }
    }
    p->body_lost = saved_lost;
    if (!p->escape && is_kw(p, PLANC_KW_ENDROUTINE))
    {
        p->endroutine_next = p->i + 2; /* the token behind it; module_item_tail */
    }
    if (!p->escape && !accept_kw(p, PLANC_KW_ENDROUTINE))
    { /* p->escape: no ENDROUTINE */
        /* At the end of the source there is no message here: the module's end gives
         * ILLEGAL MODULE TERMINATION, and that is the real compiler's only message
         * (probe CMD35: $EXIT in the main program ends the source) */
        if (tk(p)->kind != PLANC_TOK_EOF)
        {
            /* The word that ended the body is, in the real compiler, the next statement of
             * the same list in parse state 3 or 4, and the order check decides on it: an
             * ENDMODULE there is refused (08004EF9 wants state 1 or 2), MISPLACED STATEMENT
             * (probe LEX67). A word the check lets through here is not measured: refused by
             * name. */
            p->failed = 0;
            shadow_begin(p, tk(p), -1, 0);
            if (order_verdict(p, tk(p)) == 1)
            {
                error_named(p, tk(p), PLANC_D_MISPLACED);
            }
            else
            {
                fe_refuse(p->res, tk(p),
                          "a word that ends a routine body where the order check allows it "
                          "(plan K4)");
            }
        }
    }
    else if (!p->escape && sym_index >= 0)
    {
        /* for the tools: the declaration runs to the end of the ENDROUTINE */
        fe_symrec *sr = &p->res->symrecs[sym_index];
        uint32_t end = prev_token_end(p, sr->info.file);
        sr->info.decl_length = end > sr->info.decl_offset ? end - sr->info.decl_offset : 0;
    }
    if (sym_index >= 0)
    {
        p->res->symrecs[sym_index].closed = 1;
    }
}

/* One routine: the heading has been read up to and including the type. Now
 *   name [ ( formal names ) ] [ ALIAS 'x' ]      then the body and ENDROUTINE, or
 *   name ?                                       a predeclaration (R-032), or
 *   name [ ALIAS 'x' ]                           inside IMPORT ( ... ) (M-019)
 */
static void parse_routine(parser *p, fe_node *parent, fe_type *rt, int importing)
{
    fe_node *r = node(p, N_ROUTINE);
    const planc_token *name = tk(p);
    const planc_token *extra_comma = NULL; /* the first "," of names that have no type */
    const planc_token *formals[64];
    int nformals = 0;
    fe_sym *y;
    scope *outer = p->sc;
    fe_type *saved_in = p->in_type;
    fe_type *saved_out = p->out_type;
    int saved_mods = p->routine_mods;
    const char *saved_routine = p->res->routine;
    const char *alias = NULL;
    int32_t sym_index;
    int32_t saved_parent;

    if (name->kind == PLANC_TOK_ERROR)
    {
        /* A malformed token as the name (probe QK20, "ROUTINE INTEGER,INTEGER : &&"): the
         * routine parser reads the name first (nd500/planc-500-g00.asm 08006F03), before its
         * order check (0800728E), so the routine is not entered. The error goes to the
         * declaration's catcher, which skips to the end of the statement, and on to the
         * module's: module_item_tail does both for a malformed token. The ENDROUTINE after
         * the body is then MISPLACED STATEMENT "ENDROUTINE", as in the real compiler. */
        error_syntax(p);
        return;
    }
    if ((name->kind == PLANC_TOK_PUNCT && name->sub == '@') || name->kind == PLANC_TOK_CHAR ||
        (name->kind == PLANC_TOK_PUNCT && p->lay->machine == 100))
    {
        /* PLANC-100 F, the routine declaration 2E95: the word read as the name (514B at
         * 2E9A) is a new name (kind 1, 2EA2-2EA4), or kind 4 with class 0BH (2EBD-2ECE);
         * any other kind - every punctuation mark - goes through the cell at 2F16 to 2F72:
         * 20B6, IDENTIFIER ALREADY SPECIFIED/DECLARED with the symbol entry the reader
         * looked up last (B-171, from word 6 of B-176 at 2E9D-2E9F), then the error exit,
         * so the declaration's catcher (29A3-29B3) skips to the end of the statement and
         * the routine is not entered. Probes K4P127, K4P129: "ROUTINE NATIVE VOID,VOID :
         * r" names "VOID", the body lines are MISPLACED STATEMENT (BUGS.md B16). The end
         * of the statement as the name is not probed and keeps the ILLEGAL SYNTAX below. */
        /* "@" or a character constant as the name (probes QK21 "@@", QK25 "##", the same on
         * PLANC-100 F): the routine parser reads the name (08006F03); it is not kind 1 (a new
         * name; a character constant has another kind) and not kind 4 with class B ("@" is
         * kind 4 class 2; test at 08006F44-08006F52), so it calls 0800514A (080070D9): ERROR
         * IDENTIFIER ALREADY
         * SPECIFIED/DECLARED with the entry 080114D4, whose name is the last name or
         * operator run the symbol reader looked up (docs/measurements/lexer-real-2026-10-15.md,
         * 08011612) - here the ":" before the name. The routine is not entered (the order
         * check, 0800728E, comes later); the declaration's catcher skips to the end of the
         * statement and the module's goes on, so the body is read as module statements
         * and the ENDROUTINE is MISPLACED STATEMENT. Other kinds of token here were not
         * measured and keep the ILLEGAL SYNTAX below. */
        const char *last = "";
        size_t k = p->i;
        char buf[120];
        while (k > 0)
        {
            const planc_token *b = &p->t[--k];
            if (b->kind == PLANC_TOK_IDENT || b->kind == PLANC_TOK_KEYWORD ||
                b->kind == PLANC_TOK_OP)
            {
                last = tok_name(b);
                break;
            }
        }
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 100, last, NULL);
        error_text(p, name, PLANC_D_ALREADY_DECLARED, buf);
        while (!is_eos(p))
        {
            next(p);
        }
        p->failed = 0;
        p->resume = 1;
        return;
    }
    if (name->kind != PLANC_TOK_IDENT && name->kind != PLANC_TOK_OP)
    {
        error_syntax(p);
        skip_statement(p);
        return;
    }
    next(p);
    add(p, parent, r);
    if (accept_op(p, PLANC_OP_QUESTION))
    {
        predeclare_routines(p, r, rt, name);
        return;
    }
    if (!importing && p->lay->machine == 100 && rt->nparams > 0 && !(rt->mods & MOD_MAIN) &&
        !rt->params_dropped && !is_punct(p, '('))
    {
        /* PLANC-100 F, the routine declaration 2E95: a type with parameters (word 10H of the
         * type, SHR 8, not 0: 3057-305A) asks for "(" (kind 30H, 305B-305E through 54E8):
         * EXPECTS "(" ILLEGAL SYNTAX "<word>", the word is left. The loop over the parameter
         * types goes on all the same (3060-30B0): it reads the next word (54CB, 3064); a word
         * that is not a new name (kind 1, 3066-3068) is IDENTIFIER ALREADY SPECIFIED/DECLARED
         * named by the routine (20B6, 3069), and the declaration's catcher skips to the end
         * of the statement (29A3-29B3) with the routine entered: the lines after it are its
         * body. A new name is the first formal name. Probes on PLANC-100 F: "ROUTINE VOID,
         * VOID (BYTES) : xraddrof)" (the ")"), "... : xraddrof, yy" (the ","), two parameter
         * types; "... : xraddrof pp)": EXPECTS "(" ILLEGAL SYNTAX "PP" only, pp is the name. */
        char buf[200];
        const planc_token *w = tk(p);
        expects_text(buf, sizeof buf, "(", tok_name(w));
        diag_at(p, w, PLANC_SEV_ERROR, PLANC_D_EXPECTS, buf);
        if (w->kind == PLANC_TOK_IDENT && !lookup(p, w->text))
        {
            formal_name_list(p, rt, formals, &nformals, &extra_comma);
        }
        else
        {
            planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 100, tok_name(name),
                              NULL);
            diag_at(p, w, PLANC_SEV_ERROR, PLANC_D_ALREADY_DECLARED, buf);
            while (!is_eos(p))
            {
                next(p);
            }
        }
    }
    else
    {
        routine_formal_names(p, rt, formals, &nformals, &extra_comma);
    }
    if (!importing && !is_eos(p) && !is_kw(p, PLANC_KW_ALIAS) && !is_op(p, PLANC_OP_QUESTION))
    {
        /* PLANC-500 G does the same: the routine reader 08006EFA, after the routine is
         * entered (08008E68 set at 08007219, so the message carries its name), asks for kind
         * 2FH through 0800C67E (08007553), which says ILLEGAL SYNTAX "<word>" and returns
         * normally, and the body's statement list (08004620, called at 0800755A) reads the
         * word: "ROUTINE INTEGER,INTEGER : dblp PRIORITY +" gives ILLEGAL SYNTAX "PRIORITY",
         * then NOT PREVIOUSLY DECLARED "PRIORITY" from the list (probe exp/QO03, the same six
         * messages on G and F). */
        /* PLANC-100 F, the end of the routine heading (2E95, 3147-315A): kind 2FH (the end of
         * the statement) is asked for through 54E8: ILLEGAL SYNTAX "<word>", the word is left;
         * the body's statement list (1C36, called at 315C) then finds it at a statement start
         * and says ILLEGAL SYNTAX "<word>" once more (1CB1-1CD5) and skips to the end of the
         * statement (1CD7-1CDC). Probes on PLANC-100 F: "ROUTINE VOID, VOID : xraddrof)" and
         * "ROUTINE VOID, VOID (BYTES) : xraddrof (pp))": twice ILLEGAL SYNTAX ")". */
        char buf[160];
        planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 0, tok_name(tk(p)), NULL);
        diag_at(p, tk(p), PLANC_SEV_ERROR, PLANC_D_ILLEGAL_SYNTAX, buf);
    }
    if (accept_kw(p, PLANC_KW_ALIAS))
    {
        if (tk(p)->kind == PLANC_TOK_STRING)
        {
            alias = tk(p)->text;
            next(p);
        }
        else
        {
            error_syntax(p);
        }
    }
    y = declare(p, name, SY_ROUTINE, rt);
    if (!y)
    {
        /* the name is taken: the heading is dropped and what follows is read where it
         * stands (probe DCL47: the statements of the body and the ENDROUTINE are
         * MISPLACED STATEMENT at the outer level of the module) */
        return;
    }
    if (importing)
    {
        y->import_depth = p->modules_open; /* exports_not_declared (dcl/K4P208) */
    }
    if (export_named_here(p, name, y))
    {
        return;
    }
    r->sym = y;
    sym_index = y->decl_id ? (int32_t)y->decl_id - 1 : -1;
    if (sym_index >= 0)
    {
        p->res->symrecs[sym_index].info.alias = alias;
    }
    if (importing)
    {
        return;
    }
    if (sym_index >= 0)
    {
        /* for the tools: it has a body; the heading ends here */
        fe_symrec *sr = &p->res->symrecs[sym_index];
        uint32_t end = prev_token_end(p, sr->info.file);
        sr->block = 1;
        sr->head_length = end > sr->info.decl_offset ? end - sr->info.decl_offset : 0;
    }
    saved_parent = p->sym_parent;
    p->sym_parent = sym_index;

    p->res->routine = y->name;
    if (p->module_read)
    {
        /* 080072CF-080072DF: a routine entered from the module (08008E34 = 1) sets the next
         * local address 08008E48 to 14H (local_space_check) */
        p->local_next_set = 1;
    }
    if (!p->module_read)
    {
        /* a routine heading before any MODULE: the routine is entered (08007220), then the
         * check of 08008E34 (080072CF) finds no module read and gives MISPLACED STATEMENT
         * "<name>" inside the routine (080072E8); the declaration's catcher skips to the
         * end of the statement and the rest is read as the routine's body (parse state 3).
         * Trace of probe pre/CSX29 ("7 ROUTINE" then "MODULE m": MISPLACED STATEMENT "M"
         * on line 2/M, the ENDMODULE of line 3 MISPLACED STATEMENT "ENDMODULE", the end of
         * the file nothing). */
        p->failed = 0;
        error_named(p, name, PLANC_D_MISPLACED);
        skip_statement(p);
        p->failed = 0;
    }
    if (extra_comma)
    {
        report_extra_names(p, extra_comma);
    }
    p->in_type = rt->in;
    p->out_type = rt->out;
    p->routine_mods = rt->mods; /* the routine 08008E68 the INISTACK reader asks */
    push_scope(p);
    declare_formals(p, r, rt, formals, nformals);
    if ((rt->mods & MOD_INLINE) && p->module_read && !p->eos_back && p->inline_depth == 0)
    {
        /* An INLINE routine: its body is not read here; it is kept for the invocations
         * (inline_expand, with what was measured). The body runs to the first ENDROUTINE
         * token; the statement list then finds that ENDROUTINE at once, and the checks on
         * the end of the body are not made (inline_skip). */
        size_t j = p->i;
        while (j < p->n && p->t[j].kind != PLANC_TOK_EOF &&
               !(p->t[j].kind == PLANC_TOK_KEYWORD && p->t[j].sub == (int)PLANC_KW_ENDROUTINE))
        {
            j++;
        }
        if (j < p->n && p->t[j].kind == PLANC_TOK_KEYWORD)
        {
            int k;
            y->inline_from = p->i + 1;
            y->inline_to = j + 1;
            y->inline_nformals = nformals;
            y->inline_formals =
                fe_alloc(p->res, (size_t)(nformals ? nformals : 1) * sizeof *y->inline_formals);
            for (k = 0; k < nformals; k++)
            {
                y->inline_formals[k] = formals[k];
            }
            /* the line end in front of the ENDROUTINE is left to end the heading */
            p->i = (j > p->i && p->t[j - 1].kind == PLANC_TOK_EOS) ? j - 1 : j;
            p->inline_skip = 1;
        }
    }
    {
        fe_sym *saved_body_sym = p->body_sym;
        p->body_sym = y;
        routine_body_and_end(p, r, rt, sym_index);
        p->body_sym = saved_body_sym;
    }
    p->inline_skip = 0;
    p->sym_parent = saved_parent;
    p->sc = outer;
    p->in_type = saved_in;
    p->out_type = saved_out;
    p->routine_mods = saved_mods;
    p->res->routine = saved_routine;
}

/* type : item { , item }
 *   item = name [ ( bounds ) ] [ := start-value | = name | ? ] [ ALIAS 'x' ] [ MOD expr ]
 * (docs/spec/declarations.md section 2; probes DCL01-DCL19) */
/*
 * THE NUMBER OF VALUES IN THE START VALUE OF A RECORD (BUGS.md T14)
 *
 * Rule: a parenthesised start value of a record must have one value per component. With
 *   FEWER, PLANC-500 G gives ILLEGAL SYNTAX ")" twice on the line; with MORE, EXPECTS ")"
 *   ILLEGAL SYNTAX ",", the warning IDENTIFIER ALREADY SPECIFIED/DECLARED "" and ILLEGAL
 *   SYNTAX ")". The same inside the start value of an array of records. An ARRAY may have
 *   fewer values than elements (the rest are 0).
 * Evidence: tests/oracle/dcl RS01 (one value for three components), RS02 (two for three),
 *   RS03 (four for three), RS05 ((3) for a record of two inside an array of records),
 *   RS04 (an INTEGER ARRAY (1:3) := (1) compiles and prints 1 0); the tutorial program
 *   T0908.
 * Limit: a record with an equivalence component or a variant, and a record inside a
 *   record, were not measured: those lists are not checked here (as before).
 * Returns 1 when it gave the messages.
 */
static int check_record_init(parser *p, const fe_type *t, const fe_node *init,
                             const planc_token *at)
{
    const fe_sym *f;
    uint32_t n = 0;
    uint32_t k;
    if (!t || !init || init->kind != N_LIST)
    {
        return 0;
    }
    if (t->kind == TY_ARRAY)
    {
        for (k = 0; k < init->nkids; k++)
        {
            if (check_record_init(p, t->base, init->kids[k], at))
            {
                return 1;
            }
        }
        return 0;
    }
    if (t->kind != TY_RECORD || t->base)
    {
        return 0;
    }
    for (f = t->fields; f; f = f->next)
    {
        if (f->same_as || (f->type && f->type->kind == TY_RECORD))
        {
            return 0; /* not measured */
        }
        n++;
    }
    if (init->nkids < n)
    {
        diag_at(p, at, PLANC_SEV_ERROR, PLANC_D_ILLEGAL_SYNTAX,
                msg_word(PLANC_D_ILLEGAL_SYNTAX, ")"));
        diag_at(p, at, PLANC_SEV_ERROR, PLANC_D_ILLEGAL_SYNTAX,
                msg_word(PLANC_D_ILLEGAL_SYNTAX, ")"));
        return 1;
    }
    if (init->nkids > n)
    {
        char msg[200];
        expects_text(msg, sizeof msg, ")", ",");
        diag_at(p, at, PLANC_SEV_ERROR, PLANC_D_EXPECTS, msg);
        planc_message_put(PLANC_D_ALREADY_DECLARED, msg, sizeof msg, 0, "", NULL);
        diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_ALREADY_DECLARED, msg);
        diag_at(p, at, PLANC_SEV_ERROR, PLANC_D_ILLEGAL_SYNTAX,
                msg_word(PLANC_D_ILLEGAL_SYNTAX, ")"));
        return 1;
    }
    return 0;
}

/* What the helpers of parse_declarator share. */
typedef struct decl_state
{
    fe_node *d;    /* the declaration node */
    fe_sym *y;     /* the data-element */
    fe_type *type; /* its type */
    const planc_token *name;
    int strict;      /* outer level of a module, not an import */
    int predeclared; /* the name is a keyword or a standard routine */
    int bounded;     /* bounds were written or taken from the start value */
    int shares;      /* "= name": shares the place of another */
    int importing;
} decl_state;

/* ENUMERATION as a data-element name: the type is checked as the base of an enumeration. */
static void warn_enumeration_name(parser *p, const planc_token *name, const fe_type *type)
{
    /* A data-element named ENUMERATION (the first ten characters count): after the
             * warning for the taken name the type is checked as the base of an enumeration
             * would be - INTEGER and the ranges that are not "small" give the warning OUT OF
             * RANGE, BOOLEAN and REAL give ILLEGAL DATA TYPE "<type>", a small range gives
             * nothing (probes LEX89, LEX95, ENX01-ENX06). Other types are not measured. */
    if (type->kind == TY_INTEGER && small_range_fails(type))
    {
        diag_at(p, name, PLANC_SEV_WARNING, PLANC_D_OUT_OF_RANGE,
                planc_message_text(PLANC_D_OUT_OF_RANGE));
    }
    else if (type->kind == TY_BOOLEAN || type->kind == TY_REAL)
    {
        char buf[80];
        planc_message_put(PLANC_D_ILLEGAL_DATA_TYPE, buf, sizeof buf, 0,
                          type->kind == TY_BOOLEAN ? "BOOLEAN" : "REAL", NULL);
        diag_at(p, name, PLANC_SEV_WARNING, PLANC_D_ILLEGAL_DATA_TYPE, buf);
    }
}

/* The bounds of an array data-element (lit-expr : lit-expr). */
static void declare_bounds(parser *p, decl_state *s)
{
    fe_node *d = s->d;
    fe_sym *y = s->y;
    fe_type *type = s->type;
    const planc_token *name = s->name;
    int depth;
    const fe_type *at;
    for (depth = 0, at = type; at && at->kind == TY_ARRAY; at = at->base)
    {
        depth++;
    }
    if ((depth || !s->strict) && accept_punct(p, '('))
    { /* bounds: lit-expr : lit-expr */
        int dim = 0;
        int known = 1;
        p->ranges++;
        y->count = 1;
        do
        {
            fe_node *b = parse_expr(p, 2);
            int32_t lo;
            int32_t hi;
            add(p, d, b);
            /* each bound pair gives hi - lo + 1 elements (RM 4716) */
            if (y->count && b && b->kind == N_RANGE && b->nkids == 2 &&
                eval(p->lay, b->kids[0], &lo) == 1 && eval(p->lay, b->kids[1], &hi) == 1 &&
                hi >= lo)
            {
                y->count *= (uint32_t)(hi - lo) + 1u;
                if (dim < FE_MAX_BOUNDS)
                { /* kept for the lowering and the debugger's type text */
                    y->bound_lo[dim] = lo;
                    y->bound_hi[dim] = hi;
                }
            }
            else
            {
                y->count = 0; /* not known at compile time */
                known = 0;
            }
            dim++;
        } while (!(s->strict && dim >= depth) && accept_punct(p, ','));
        expect_punct(p, ')');
        p->ranges--;
        s->bounded = 1;
        /* BYTES with a negative lowest index: PLANC-100 F compiles it and says so
             * (probes NB1 to NB3: odd and even bound, with and without a start value). Only
             * BYTES; INTEGER ARRAYs with a negative bound have no message there. The ND-500
             * compiler was not asked, so the warning is the ND-100's. */
        /* The same for a PACKED array of BOOLEAN or of a range, and BITS (probes PKD02,
             * PKX3, PKX5 on PLANC-100 F; BOOLEAN ARRAY, INTEGER ARRAY and INTEGER ARRAY PACKED
             * with a negative bound give none, probe PKX4). */
        if (p->res->opt.data_layout == 100 && type->kind == TY_ARRAY && type->base &&
            (type->base->kind == TY_BYTE ||
             (type->packed && (type->base->kind == TY_BOOLEAN ||
                               (type->base->kind == TY_INTEGER && type->base->has_range)))) &&
            y->count && y->bound_lo[0] < 0)
        {
            char wbuf[160];
            planc_message_put(PLANC_D_NEGATIVE_BOUND, wbuf, sizeof wbuf, 100, tok_name(name), NULL);
            diag_at(p, name, PLANC_SEV_WARNING, PLANC_D_NEGATIVE_BOUND, wbuf);
        }
        if (s->strict && dim < depth && !p->failed)
        {
            error_syntax(p);
            y->pending = 2;
        }
        y->nbounds = known && dim <= FE_MAX_BOUNDS ? dim : 0;
    }
}

/*
 * THE START VALUE OF AN ARRAY OF ARRAYS, READ LEVEL BY LEVEL AS THE REAL COMPILER DOES
 *
 * Read in nd500/planc-500-g00.asm and followed in nd500x instruction traces of the compiles of
 * probes dcl/QL15, QL16 and QL17 (PLANC-500 G). The reader `08008F46` gets the array's type and a
 * level (b.0x18, 1 for the outer list). It reads a symbol (`08008F67`):
 * - "(" (kind 30H): a list. For each item: when the level is below the number of dimensions
 *   (`08008F7A`-`08008F83`) it calls itself for the next level (`08008FA5`) and counts one inner
 *   list (`08008FAC`); at the last level it reads one value of the element type (`08008F8F`,
 *   `08008D5B`). Then `0800C786` with kind 31H (")"): a "," means one more item (`08008FC1`
 *   back to `08008F7A`); a ")" ends the list; any other symbol is put back (`0800C7B4`) and
 *   `0800C67E` gives EXPECTS ")" ILLEGAL SYNTAX "<symbol>" and puts it back, with no error going
 *   up, and the list ends there.
 * - anything else: put back (`08008FC5`) and a string is asked for (`0800C67E` with kind 3CH,
 *   `08008FD2`): ILLEGAL SYNTAX "<symbol>", put back, no error. The element type is checked
 *   for class 4 (`0800B455` from `08008FE4`; INTEGER passes). When this level is not the last
 *   one: ERROR INCONSISTENT DIMENSIONS "<name>" (`08008FF6`, descriptor `08009EA4`, raiser
 *   `0800500A`), the error goes up and the rest of the statement is skipped (probe QL02, P6:
 *   two messages). At the last level the symbol is taken as a string value (`0800900A`).
 * An INTEGER value at the last level is read as a constant expression (`08008DF0`, `0800D60D`):
 * "(1,2)" there is read with "," as an operator, and `0800D64B` gives ERROR UNABLE TO EVALUATE
 * EXPRESSION AT COMPILE-TIME; the error goes up to the declaration's catcher (`08006B86`,
 * `080063DC`), which skips the statement (probe QL17: one message).
 * When the outer list ends without an error, the declaration ends (`08006D34`: a symbol that is
 * not "," is put back, `08006D6C`, with no message) and the symbol left starts the next statement
 * on the same line (probes QL15, QL16: MISPLACED STATEMENT "" and the rest, misplaced_value).
 *
 * Used only when this reader leaves the path of an ordinary list (a level below the last that
 * does not start with "(", a value at the last level that is a list, a list that does not end
 * with ")"); every other start value goes through parse_init as before. Only for INTEGER
 * elements (no RANGE) at the outer level of a module with all bounds given: other element
 * types (class not 4: ILLEGAL DATA TYPE at `0800B455`), a string in place of an inner list,
 * and more items than a bound has room for together with one of these were not measured and
 * are refused by name. PLANC-100 F gives the same messages for QL15, QL17 and P6 (its reader
 * at 3C10 was not read for these).
 */
typedef struct sv_walk
{
    int emit;     /* 0: only find out whether the real reader leaves the list path */
    int diverged; /* it does */
    int unknown;  /* a form met on the way that was not measured */
    int depth;    /* the number of dimensions */
} sv_walk;

/* At a value of the last level that starts with "(": the form "(number, number ...)" that
 * QL17 measured. Leaves the parser where it was. */
static int sv_number_list(parser *p)
{
    size_t at = p->i;
    int n = 0;
    int ok = 0;
    next(p); /* the "(" */
    for (;;)
    {
        if (tk(p)->kind != PLANC_TOK_INT)
        {
            break;
        }
        next(p);
        n++;
        if (is_punct(p, ')'))
        {
            ok = n >= 2;
            break;
        }
        if (!is_punct(p, ','))
        {
            break;
        }
        next(p);
    }
    p->i = at;
    return ok;
}

/* Steps over one value of the last level: to the "," or ")" that ends it, or the end of the
 * statement. */
static void sv_skip_value(parser *p)
{
    int nest = 0;
    while (!is_eos(p))
    {
        if (is_punct(p, '('))
        {
            nest++;
        }
        else if (is_punct(p, ')'))
        {
            if (nest == 0)
            {
                return;
            }
            nest--;
        }
        else if (is_punct(p, ',') && nest == 0)
        {
            return;
        }
        next(p);
    }
}

static void sv_skip_lines(parser *p)
{
    while (tk(p)->kind == PLANC_TOK_EOS && tk(p)->sub == '\n')
    {
        next(p);
    }
}

/* One list of the reader `08008F46`; the parser is at its "(". Returns 1 when an error went up. */
static int sv_list(parser *p, sv_walk *w, const decl_state *s, int level)
{
    int64_t items = 0;
    next(p); /* the "(" */
    for (;;)
    {
        sv_skip_lines(p);
        if (level < w->depth)
        {
            if (is_punct(p, '('))
            {
                if (sv_list(p, w, s, level + 1))
                {
                    return 1;
                }
            }
            else
            {
                /* the next level's reader: no "(", so a string is asked for (`08008FD2`) */
                w->diverged = 1;
                if (tk(p)->kind == PLANC_TOK_STRING || is_eos(p))
                {
                    w->unknown = 1;
                    return 1;
                }
                if (w->emit)
                {
                    char buf[160];
                    planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 100,
                                      tok_name(tk(p)), NULL);
                    error_text_at_force(p, tk(p), PLANC_D_ILLEGAL_SYNTAX, buf);
                }
                if (level + 1 != w->depth)
                {
                    if (w->emit)
                    {
                        error_named(p, s->name, PLANC_D_INCONSISTENT_DIMENSIONS);
                    }
                    return 1;
                }
                /* the last level takes the symbol as a string value and reads nothing */
            }
        }
        else if (is_punct(p, '('))
        {
            if (sv_number_list(p))
            {
                w->diverged = 1;
                if (w->emit)
                {
                    sv_skip_value(p);
                    error_text(p, tk(p), PLANC_D_UNABLE_TO_EVALUATE,
                               planc_message_text(PLANC_D_UNABLE_TO_EVALUATE));
                }
                return 1;
            }
            w->unknown = 1; /* another form in brackets: not measured in this reader */
            sv_skip_value(p);
        }
        else
        {
            sv_skip_value(p);
        }
        items++;
        if (level <= FE_MAX_BOUNDS && s->y->nbounds >= level &&
            items > (int64_t)s->y->bound_hi[level - 1] - (int64_t)s->y->bound_lo[level - 1] + 1)
        {
            w->unknown = 1; /* more items than the bound: the checks at 08009044 / 080090AF */
        }
        sv_skip_lines(p);
        if (is_punct(p, ','))
        {
            next(p);
            continue;
        }
        if (is_punct(p, ')'))
        {
            next(p);
            return 0;
        }
        /* `0800C786` with kind 31H: put back, EXPECTS ")" ILLEGAL SYNTAX, no error */
        w->diverged = 1;
        if (is_eos(p))
        {
            w->unknown = 1;
            return 1;
        }
        if (w->emit)
        {
            char buf[200];
            expects_text(buf, sizeof buf, ")", tok_name(tk(p)));
            error_text_at_force(p, tk(p), PLANC_D_EXPECTS, buf);
        }
        return 0;
    }
}

/* Returns 1 when the start value was read here (the real reader leaves the list path). */
static int start_value_shape(parser *p, decl_state *s)
{
    const fe_type *el = s->type;
    sv_walk w;
    size_t at = p->i;
    int depth = 0;
    while (el && el->kind == TY_ARRAY)
    {
        depth++;
        el = el->base;
    }
    if (depth < 2 || !s->strict || p->res->routine || !s->bounded || !is_punct(p, '(') ||
        s->y->nbounds != depth || !el || el->kind != TY_INTEGER || el->has_range ||
        s->type->packed)
    {
        return 0;
    }
    memset(&w, 0, sizeof w);
    w.depth = depth;
    (void)sv_list(p, &w, s, 1);
    p->i = at;
    if (!w.diverged)
    {
        return 0;
    }
    if (w.unknown)
    {
        fe_refuse(p->res, tk(p),
                  "a start value of an array of arrays in a form the real reader was not "
                  "measured with (BUGS.md B12)");
        return 0;
    }
    w.emit = 1;
    if (!sv_list(p, &w, s, 1))
    {
        /* the declaration ends here; the symbol left starts the next statement */
        p->failed = 0;
        p->resume = 1;
    }
    return 1;
}

/*
 * THE START VALUE OF A DATA-ELEMENT WHOSE ENTRY IS NOT AN ARRAY'S (BUGS.md T14)
 *
 * Read in nd500/planc-500-g00.asm and followed in nd500x traces of probes dcl/SN01 and SN08
 * (PLANC-500 G). The start value of a declared name is read by `08008C70`: it takes the class
 * of the name's entry (`08008C90`, 4 bits at 1CH of word 4) and only class 9 goes to the
 * array reader `08008F46` (`08008C95`, `08008CFC`). Every other class gives the entry's type
 * to the reader `08008D5B` (`08008D3B`-`08008D41`), which takes the class of that TYPE entry
 * (`08008D63`) and jumps through the table at `08009E68` (`08008D7F`, 4-byte addresses, read
 * from the domain file):
 *   class 0, 2, 3, 9, 11, 13, 14  `08008E35`: ERROR MISPLACED STATEMENT "<name of the type
 *                                 entry>" (descriptor `08009E5C`, raiser `0800500A`); the
 *                                 value is not read, the error goes up and the declaration's
 *                                 catcher skips the statement;
 *   class 1                       `08008E1F`: NOT PREVIOUSLY DECLARED "<type entry>";
 *   class 4 to 7                  `08008DF0`: one constant value (`0800D60D`);
 *   class 8                       `08008DBE` (`080091EB`); class 10 `08008D85` ("(", a
 *                                 list through `08008E50`, ")"); class 12 `08008DCD`.
 * A keyword or a standard routine declared again keeps its own entry, whose class is not 9
 * (the warning IDENTIFIER ALREADY SPECIFIED/DECLARED is given before). So such a name with an
 * array type reaches `08008D5B` with the array type, class 9 in both traces, and gets
 * MISPLACED STATEMENT named by the type entry: "" for a type built with ARRAY (it has no
 * name), the type's name for BYTES or a TYPE name.
 * Measured on PLANC-500 G (tests/oracle/dcl SN01 to SN16) and PLANC-100 F (the same
 * messages for SN01, SN08, SN10, SN12, SN14): INTEGER, REAL, BOOLEAN ARRAY, INTEGER ARRAY
 * ARRAY ("" ; the ARRAY ARRAY compile of G ends with no summary line, not copied), BYTES with
 * and without bounds ("BYTES"), a TYPE name of an INTEGER ARRAY ("VEC") and of BYTES ("TXT");
 * names INPUT, OUTPUT, ABS, THEN, ELSE. A record (class 10) and an INTEGER named so read their
 * value as for any name (SN02 to SN04; only the warning).
 * Refused by name, not measured: other element types, BYTES ARRAY (G gives ILLEGAL SYNTAX
 * ":=" for it with any name), a TYPE name of other arrays, and the same in a routine (G gives
 * INITIAL VALUE ILLEGAL HERE there, from another path).
 */
static void predeclared_array_value(parser *p, decl_state *s)
{
    const fe_type *el = s->type;
    const planc_token *first = p->decl_first;
    int depth = 0;
    int bytes;
    if (p->res->routine)
    {
        fe_refuse(p->res, s->name,
                  "an array in a routine named by a keyword or a standard routine, with a start "
                  "value (BUGS.md T14: PLANC-500 G gives INITIAL VALUE ILLEGAL HERE, not built)");
        skip_statement(p);
        return;
    }
    while (el && el->kind == TY_ARRAY)
    {
        depth++;
        el = el->base;
    }
    bytes = el && el->kind == TY_BYTE;
    if (first && p->decl_type_words == 1 && first->text &&
        ((bytes && depth == 1) ||
         (!bytes && el && el->kind == TY_INTEGER && !el->has_range && el->bits == 0 &&
          depth == 1 && first->kind == PLANC_TOK_IDENT)))
    {
        /* the type is one name: BYTES, or a TYPE name - its own type entry */
        error_text(p, s->name, PLANC_D_MISPLACED, msg_word(PLANC_D_MISPLACED, tok_name(first)));
        return;
    }
    if (first && p->decl_type_words == depth + 1 && el && !s->type->packed &&
        ((el->kind == TY_INTEGER && !el->has_range && el->bits == 0) ||
         (el->kind == TY_REAL && el->bits == 0 && depth == 1) ||
         (el->kind == TY_BOOLEAN && depth == 1)) &&
        (depth == 1 || el->kind == TY_INTEGER) && depth <= 2)
    {
        /* a type built of an element word and ARRAY words: an entry with no name */
        error_text(p, s->name, PLANC_D_MISPLACED, msg_word(PLANC_D_MISPLACED, ""));
        return;
    }
    fe_refuse(p->res, s->name,
              "an array of this type named by a keyword or a standard routine, with a start "
              "value (BUGS.md T14: not measured)");
    skip_statement(p);
}

/* A start value: the list or string, the checks on it, and the bounds it gives. */
static void declare_init(parser *p, decl_state *s)
{
    fe_node *d = s->d;
    fe_sym *y = s->y;
    fe_type *type = s->type;
    const planc_token *name = s->name;
    fe_node *init;
    /* PLANC-100 F, read in nd100/PLANC-100-F00.PROG (word addresses of bank 1) and traced with
     * nd100x -t: the array start value reader 3C10 reads the word after := (3C39, reader 514B)
     * and takes a list only when it is "(" (class 30h, 3C3E-3C41). Any other word goes to 3C64:
     * the word is put back (54AF), then 54E8 asks for a string (class 3Ch, 3C66-3C68, compare at
     * 54F3-54F5); it is none, so 54E8 gives ILLEGAL SYNTAX "<word>" (5573-5574, raiser 2025) and
     * puts the word back once more (554A calls 54AF). 3C10 then returns (3C89) and the word
     * starts the next statement. So on F every word but "(" and a string gives the message: a
     * number, a declared name, a keyword, "-", "#A", "1.5" (probes of 2026-12-11, each traced to
     * 3C3F); a string start value does not reach 3C3E (not traced where it turns off). On
     * PLANC-500 G only "[", "]" and a name that is not declared were measured, so G keeps that. */
    int f_word;
    if (s->predeclared && type->kind == TY_ARRAY && (s->strict || p->res->routine))
    {
        predeclared_array_value(p, s);
        return;
    }
    f_word = p->res->opt.data_layout == 100 && !is_punct(p, '(') &&
                 tk(p)->kind != PLANC_TOK_STRING;
    /* PLANC-500 G, read in nd500/planc-500-g00.asm and followed in nd500x traces of probes
     * dcl/K4P380 (":= MOD 1, 2, 3") and K4P419 (":= 1, MOD 2, 3"): the array reader `08008F46`
     * reads one symbol (`08008F67`) and takes a list only for "(" (kind 30H, `08008F73`-
     * `08008F76`); any other symbol is put back (`08008FC5`) and a string is asked for
     * (`0800C67E` with kind 3CH, `08008FD2`): ILLEGAL SYNTAX "<symbol>" (a number has no name:
     * ""), the symbol put back (`0800C732`) and no error going up. The element class is checked
     * (`0800B455` from `08008FE4`, INTEGER is class 4 and passes); at the one level the symbol
     * is taken as a string value (`0800900A`) whose length word +20H is 0 in both traces, so the
     * count check `080090AF` gives nothing; the reader returns (`08008D02`), the declaration
     * puts the symbol back (`08006D6C`) and it starts the next statement. The same as F
     * above. Taken on G only where traced: one level with bounds, plain INTEGER elements, at
     * the outer level of a module; other element types, an array of arrays (start_value_shape)
     * and an array without bounds go the old way. */
    if (!f_word && p->res->opt.data_layout != 100 && type->kind == TY_ARRAY && s->bounded &&
        y && y->nbounds == 1 && type->base && type->base->kind == TY_INTEGER &&
        !type->base->has_range && type->base->bits == 0 && !type->packed &&
        !p->res->routine && !is_punct(p, '(') && tk(p)->kind != PLANC_TOK_STRING &&
        !is_eos(p))
    {
        f_word = 1;
    }
    if (type->kind == TY_ARRAY && !p->res->routine &&
        (f_word || (tk(p)->kind == PLANC_TOK_OP && tk(p)->sub == PLANC_OP_UNKNOWN) ||
         (tk(p)->kind == PLANC_TOK_IDENT && !lookup(p, tk(p)->text))))
    {
        /* The start value of an array at the outer level of a module begins with a run of
         * operator characters that is no operator, or with a name that is not declared:
         * ILLEGAL SYNTAX "<word>", the word is not read, and the declaration ends there;
         * the word starts the next statement on the same line (module_item_tail, resume),
         * which reads it as the type of an unknown declaration. Probes DCL05, DCL06
         * (PLANC-500 G and PLANC-100 F, nine messages, "{" is folded to "["), FDCL05,
         * FDCL06 and the K5 round of 2026-12-11 on F: ":= [", ":= [INTEGER]", ":= ]1",
         * ":= qz", ":= [qa], INTEGER : zq", ":= [qa 7", ":= [7". A plain INTEGER with
         * ":= [7]" or ":= [INTEGER : qd]" gives the one message and the rest of the
         * statement goes, as before. In a routine not measured. */
        error_syntax(p);
        p->failed = 0;
        p->resume = 1;
        return;
    }
    if (start_value_shape(p, s))
    {
        return;
    }
    init = parse_init(p);
    add(p, d, init);
    if (init && init->kind == N_LIST && !p->set_decl_warned)
    {
        check_set_constant(p, type, init, 0, name);
    }
    if (s->strict && init && init->kind == N_LIST)
    {
        (void)check_record_init(p, type, init, name); /* the errors fail the compile */
    }
    /* A string start value longer than the BYTES it is given to: ERROR INITIALIZATION
     * VALUES OVERFLOW DECLARED SIZE "<name>" (probe QD44, `BYTES : b1(1:2) := 'abcd'`).
     * Read: the start-value reader `08008F46` compares the number of values with
     * high bound - low bound (`080090A3`-`080090AF`) and gives the message with the
     * declared name through `0800500A` (`080090B3`). A list of values that is too long
     * for a one-level array is not built here; an array of arrays is the next check. */
    if (s->bounded && init && init->kind == N_STRING && type->kind == TY_ARRAY && y &&
        y->nbounds == 1 && type->base && type->base->kind != TY_ARRAY &&
        (int64_t)p->t[init->tok].text_len >
            (int64_t)y->bound_hi[0] - (int64_t)y->bound_lo[0] + 1)
    {
        error_named(p, name, PLANC_D_INIT_OVERFLOW);
    }
    /* An array of arrays declared without bounds, with a list of lists or of strings as its
     * start value: the first inner list (or string) fixes the size of the inner array, and an
     * inner list that is longer gives ERROR INITIALIZATION VALUES OVERFLOW DECLARED SIZE
     * "<name>" once for the declaration; a shorter one gives nothing. Measured on PLANC-500 G
     * 2026-12-11: `((1,2),(3,4,5))` QF03, `('ab','cde')` QF34, `((1,2,3),(4,5))` and
     * `('abc','de')` nothing, `((1,2),(3,4,5),(6,7))` and `((1,2),(3,4,5),(6,7,8))` one
     * message (probes QF38-QF41). Read: the start-value reader `08008F46` fixes the bound from
     * the first list when it has none (`08009112`) and compares later counts with it
     * (`08009044`, message at `0800904B`). Not measured, so not checked here: an array with
     * bounds, three levels, a list that mixes lists and single values. What follows in
     * QF03/QF34 (MISPLACED STATEMENT at `MAXINDEX(a,1)`) comes from the real compiler reading
     * through address 4 of segment 0, which nd500x traps (BUGS.md B12); not copied. */
    if (!s->bounded && init && init->kind == N_LIST && init->nkids > 1 &&
        type->kind == TY_ARRAY && type->base && type->base->kind == TY_ARRAY &&
        type->base->base && type->base->base->kind != TY_ARRAY)
    {
        int64_t first = -1;
        int ragged = 0;
        for (uint32_t i = 0; i < init->nkids; i++)
        {
            const fe_node *k = init->kids[i];
            int64_t n;
            if (!k || (k->kind != N_LIST && k->kind != N_STRING))
            {
                first = -1;
                break;
            }
            n = k->kind == N_LIST ? (int64_t)k->nkids : (int64_t)p->t[k->tok].text_len;
            if (i == 0)
            {
                first = n;
            }
            else if (n > first)
            {
                ragged = 1;
            }
        }
        if (first >= 0 && ragged)
        {
            error_named(p, name, PLANC_D_INIT_OVERFLOW);
        }
    }
    /* An array declared without bounds takes them from its start value: as many
             * elements as the list or the string has, counted from 0. Measured: the
             * descriptor of "BYTES READ : crlf := (15B,12B)" is address, 0, 1 (probe GEN03). */
    if (!s->bounded && init && type->kind == TY_ARRAY)
    {
        if (init->kind == N_LIST)
        {
            y->count = init->nkids;
        }
        else if (init->kind == N_STRING)
        {
            y->count = p->t[init->tok].text_len;
            /* an empty string gives an array without elements: MAXINDEX is -1
                     * (probe DCL67) */
            y->empty = y->count == 0;
        }
        s->bounded = y->count != 0 || y->empty;
        if (s->bounded && type->base && type->base->kind != TY_ARRAY)
        {
            y->nbounds = 1; /* counted from 0 (probe GEN03) */
            y->bound_lo[0] = 0;
            y->bound_hi[0] = (int32_t)y->count - 1;
        }
        /* An array of arrays (INTEGER ARRAY ARRAY, BYTES ARRAY) without bounds, its start
         * value a list of lists or of texts: two dimensions, both counted from 0 - as many
         * rows as the list has, each as long as the FIRST inner list or text. A shorter row
         * is filled with zeros behind its values. Measured on PLANC-500 G 2026-12-18, the
         * data of the real objects (probes dcl/QF36, QF37, QF42, QF43): ((1,2),(3,4)) is
         * the words 1 2 3 4 and MAXINDEX 1 in both dimensions, a(1,1) the fourth word;
         * ('ab','cd') the bytes abcd; ((1,2,3),(4,5)) the words 1 2 3 4 5 0; ('abc','de')
         * the bytes abcde and a 0 byte. A longer row is an error (above). */
        else if (s->bounded && init->kind == N_LIST && type->base &&
                 type->base->kind == TY_ARRAY && type->base->base &&
                 type->base->base->kind != TY_ARRAY && init->kids[0] &&
                 (init->kids[0]->kind == N_LIST || init->kids[0]->kind == N_STRING))
        {
            const fe_node *k0 = init->kids[0];
            uint32_t row = k0->kind == N_LIST ? k0->nkids : p->t[k0->tok].text_len;
            uint32_t i;
            int all = row > 0;
            for (i = 0; all && i < init->nkids; i++)
            {
                const fe_node *k = init->kids[i];
                all = k && (k->kind == N_LIST || k->kind == N_STRING);
            }
            if (all)
            {
                y->nbounds = 2;
                y->bound_lo[0] = 0;
                y->bound_hi[0] = (int32_t)init->nkids - 1;
                y->bound_lo[1] = 0;
                y->bound_hi[1] = (int32_t)row - 1;
                y->count = init->nkids * row;
            }
        }
    }
}

/* The start value, the equivalence or the predeclaration of a data-element. */
static void declare_start_value(parser *p, decl_state *s)
{
    fe_node *d = s->d;
    fe_sym *y = s->y;
    /* A plain data-element of a routine or a component with a start value is INITIAL VALUE
     * ILLEGAL HERE before this is called (probe MS08 on PLANC-500 G, "INTEGER : k := 5" in a
     * routine; BUGS.md B8 row 45; see the caller). */
    if (accept_op(p, PLANC_OP_INIT))
    {
        declare_init(p, s);
    }
    else if (accept_op(p, PLANC_OP_EQ))
    { /* equivalence (RM 4541; probe DCL09) */
        const planc_token *qual = p->qual_first;
        fe_node *same = parse_expr(p, 12);
        /* a component of the open record named here gets no QUALIFIER REQUIRED (probes
         * dcl/PKR04, PKR05, PKR08-PKR11: "BYTES : wa(0:7) = a1" with no message) */
        p->qual_first = qual;
        add(p, d, same);
        s->shares = 1;
        /* layout_record (layout.inc) needs the component a component s->shares its
             * place with: "BYTES : raw(0:45) = first" takes no room in the record */
        if (same && same->kind == N_NAME && same->sym)
        {
            y->same_as = same->sym;
        }
    }
    else if (accept_op(p, PLANC_OP_QUESTION))
    { /* predeclaration (probe DCL10) */
        y->pending = 1;
        if (sym_rec_of(p, y))
        {
            sym_rec_of(p, y)->info.predeclared = 1;
        }
    }
}

/* ALIAS, the record component MOD, the checks on the bounds, and the place. */
static void declare_finish(parser *p, decl_state *s)
{
    fe_node *d = s->d;
    fe_sym *y = s->y;
    fe_type *type = s->type;
    const planc_token *name = s->name;
    /* p->resume set by the start value (declare_init): the declaration has ended and the word
     * left starts the next statement (PLANC-500 G `08006D34`-`08006D6C` put it back), so it is
     * neither ALIAS nor the component MOD here (probes dcl/K4P380, K4P421: ":= MOD 1"). */
    if (!p->resume && accept_kw(p, PLANC_KW_ALIAS))
    { /* M-031 */
        if (tk(p)->kind == PLANC_TOK_STRING)
        {
            if (sym_rec_of(p, y))
            {
                sym_rec_of(p, y)->info.alias = tk(p)->text;
            }
            next(p);
        }
        else
        {
            error_syntax(p);
        }
    }
    if (!p->resume && tk(p)->kind == PLANC_TOK_IDENT && strcmp(tk(p)->text, "MOD") == 0 &&
        p->sc && type)
    { /* record component MOD (RM 5167). It binds to the name just before it, and each
       * name of a list may have its own (probe tests/oracle/dcl QF04); the value is an
       * expression worked out at compile time: "d MOD 2+2" is MOD 4 with no message on
       * PLANC-500 G (probe MD05), so the whole expression is read, as for a bound (the
       * priority 2 of the bounds; only "+" was measured here). Where it puts the
       * component: layout_record in layout.inc. */
        fe_node *m;
        int32_t v = 0;
        const planc_token *mod_tok = tk(p);
        next(p);
        m = parse_expr(p, 2);
        if (!p->shadow.record && !p->failed)
        {
            /* PLANC-500 G, the declaration reader 080063D4: the word after the name or its
             * bounds is the MOD entry (kind 4, operation code 08 at 08006861); the value is
             * read (0800D669) and then, when the record flag 08008E44 is 0, WARNING ILLEGAL
             * SYNTAX "MOD" (descriptor 08009AD4, warning printer 080050C9, 08006886-08006893;
             * traced on dcl/K4P388) and the declaration goes on. Probes dcl/K4P384 (array),
             * K4P388 (scalar), K4P389 (first of a list), K4P390 (inside the main program),
             * K4P391, K4P392 (MOD 2+2); in a record no message (K4P385). Equal on PLANC-100 F
             * (tests/oracle100-fe). */
            char wbuf[160];
            planc_message_put(PLANC_D_ILLEGAL_SYNTAX, wbuf, sizeof wbuf, 100, tok_name(mod_tok),
                              NULL);
            diag_at(p, mod_tok, PLANC_SEV_WARNING, PLANC_D_ILLEGAL_SYNTAX, wbuf);
        }
        else if (!p->shadow.record && p->failed && y && y->kind == SY_VAR && !y->pending)
        {
            /* the value reader 0800D669 raised an error: 08006870 leaves the declaration
             * through 080063DC before the entry is defined (that comes after 080068A9), so the
             * name stays an entry that is never declared: no message where it is used, NOT
             * PREVIOUSLY DECLARED "<name>" at the ENDMODULE, as a name predeclared with ?
             * (dcl/K4P386 "c(0:2) MOD" at a line end, equal on PLANC-100 F; an error in the
             * := value comes later and leaves the name declared, K4P379) */
            y->pending = 1;
        }
        if (y && p->sc->kind == SC_RECORD) /* a component: still SY_VAR here, SY_FIELD at
                                              ENDRECORD */
        {
            if (m && eval(p->lay, m, &v) && v >= 0)
            {
                y->field_mod = 1;
                y->mod_value = (uint32_t)v;
            }
            else
            {
                y->field_mod = 2;
            }
        }
    }
    if (s->importing && !s->bounded && type->kind == TY_ARRAY)
    {
        /* an imported array must have its bounds written: PLANC-500 G and PLANC-100 F
             * give this error for "IMPORT (BYTES : xtxt)" and for "IMPORT (INTEGER ARRAY :
             * xia)" and go on with the next statement (probe BE34 on both; the corpus
             * program SPLITB, written for PLANC-100, has such an import and PLANC-100 F
             * gives the message on its line 26, measured 2026-10-19 on the file itself).
             *
             * Decided by the owner: this error IS the right result for SPLITB - a corpus
             * program the real compilers refuse must give exactly its message, not compile
             * (docs/measurements/backend-2026-10-11.md 1.21; tests/corpus/README.md). Do not
             * drop the message to make the corpus "clean": tests/unit/test_corpus_compile.c
             * (ND-500) and tests/unit/test_corpus.c (ND-100) hold the compiler to this one
             * message on line 26 and no code. */
        error_named(p, name, PLANC_D_ARRAY_BOUNDS_MISSING);
    }
    else if (s->strict && !s->bounded && !s->shares && !y->pending && type->kind == TY_ARRAY &&
             !p->failed && d->nkids == 0)
    {
        /* probe DCL66: "INTEGER ARRAY : zz" */
        error_named(p, name, PLANC_D_ARRAY_BOUNDS_MISSING);
        y->pending = 2;
    }
    if (!s->bounded && !y->empty)
    {
        y->count = 1;
    }
    place(p, y, s->shares || s->importing || y->pending);
}

/* A name just declared that this module's EXPORT names. Returns 1 when the declaration ends
 * here (an error was raised). */
static int export_named_here(parser *p, const planc_token *name, const fe_sym *y)
{
    /* PLANC-500 G 08006263, called when a data-element (08006581) or a routine (08007139,
     * 0800725F, 080075C7) has been entered: the module's EXPORT list is walked for the
     * entry (0800BD99, 08006277-080062D0). When it is there:
     *   inside IMPORT (08008E34 = 4, set by IMPORT at 08005B19): the ERROR ILLEGAL SYNTAX
     *     "<name>" through 0800500A (descriptor 08009A04), so the rest of the IMPORT
     *     statement is not read (dcl/K4P183, K4P191, K4P206-K4P208: a data-element, the
     *     first of two, a routine, a misplaced IMPORT; the entry is kept and is ILLEGAL TO
     *     EXPORT at the ENDMODULE);
     *   an INLINE routine outside a record (08006307, the class B test 0800630F and bit 10H
     *     of byte +31 at 0800631C): the WARNING ILLEGAL TO EXPORT THIS IDENTIFIER "<name>"
     *     (descriptor 08009A10) at the declaration, and nothing more at the ENDMODULE
     *     (dcl/K4P205).
     * All equal on PLANC-100 F. */
    const planc_result *res = p->res;
    size_t k;
    for (k = 0; k < res->nexports; k++)
    {
        if (res->exports[k].module == p->sym_module && strcmp(res->exports[k].key, y->key) == 0)
        {
            break;
        }
    }
    if (k == res->nexports)
    {
        return 0;
    }
    if (p->importing > 0)
    {
        error_named(p, name, PLANC_D_ILLEGAL_SYNTAX);
        return 1;
    }
    if (y->kind == SY_ROUTINE && y->type && (y->type->mods & MOD_INLINE) && !p->shadow.record)
    {
        char buf[160];
        planc_message_put(PLANC_D_EXPORT_ILLEGAL, buf, sizeof buf, 0, y->key, NULL);
        diag_at(p, name, PLANC_SEV_WARNING, PLANC_D_EXPORT_ILLEGAL, buf);
    }
    return 0;
}

/* One name of a declaration. Returns 1 when parse_declaration must return at once. */
static int parse_declarator(parser *p, fe_node *parent, fe_type *type, int importing)
{
    decl_state s;
    fe_node *d = node(p, N_DECL);
    const planc_token *name = tk(p);
    fe_sym *y;
    int predeclared;
    int taken; /* the name was declared before this declarator */
    size_t before; /* messages before name_token */

    while (tk(p)->kind == PLANC_TOK_EOS && tk(p)->sub == '\n' && d->tok != p->i)
    {
        next(p);
    }
    {
        /* is the name a predeclared word - a keyword, or a standard routine (the rule
             * of T14 below)? A copy of the text, so that the lookup binds nothing */
        char nm[PLANC_IDENT_SIGNIFICANT + 32];
        const fe_sym *was;
        snprintf(nm, sizeof nm, "%s", name->text ? name->text : "");
        was = name->kind == PLANC_TOK_IDENT ? lookup(p, nm) : NULL;
        predeclared = name->kind == PLANC_TOK_KEYWORD || (was && was->std);
    }
    before = p->res->ndiags;
    if (name->kind != PLANC_TOK_ERROR && !name_token(p, name))
    {
        /* Whatever stands in the place of the name is taken as the name, with the
             * warning that any name that is not new gets: "INTEGER" at the end of a
             * statement (probe DCL42 line 5, ... "END OF STATEMENT"), "dset (" (probe
             * DCL33, ... "("). Nothing is declared. */
        char buf[160];
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 100, tok_name(name), NULL);
        diag_at(p, name, PLANC_SEV_WARNING, PLANC_D_ALREADY_DECLARED, buf);
        if (!is_eos(p))
        {
            next(p);
        }
        if (type->kind == TY_ARRAY && p->sc->kind == SC_MODULE && !importing && !is_punct(p, '('))
        {
            /* ... and an array still wants its bounds (probe DCL66 line 4) */
            error_named(p, name, PLANC_D_ARRAY_BOUNDS_MISSING);
        }
        return 0;
    }
    if (name->kind == PLANC_TOK_ERROR)
    {
        error_syntax(p);
        return 1;
    }
    if (name->kind == PLANC_TOK_KEYWORD && name->sub == (int)PLANC_KW_ENUMERATION)
    {
        warn_enumeration_name(p, name, type);
    }
    next(p);
    taken = lookup(p, name->text) != NULL;
    p->name_warned = p->res->ndiags > before;
    y = declare(p, name, type->kind == TY_LABEL ? SY_LABEL : SY_VAR, type);
    p->name_warned = 0;
    if (y && importing && y->kind == SY_VAR && !y->import_taken)
    {
        y->import_depth = p->modules_open; /* module_end_imports */
    }
    if (y && export_named_here(p, name, y))
    {
        return 1;
    }
    if (y && y->kind == SY_LABEL && !taken && type->access == 0)
    {
        /* named at the ENDROUTINE if never placed (QD35); LABEL READ (QD34) and a label
         * that took over a declared name (DCL63) are not. LABEL WRITE: not measured,
         * left out. */
        y->label_unplaced = 1;
    }
    d->sym = y;
    d->type = type;
    add(p, parent, d);
    /* At the outer level of a module (the place that was measured, probe DCL66) the
         * bounds are read by the number of ARRAY words in the type:
         *   no array type          "(" is not read: "INTEGER : n(1:3)" ends at the name
         *                          and "(1:3)" is the next statement
         *   more bounds than that  EXPECTS ")" at the comma, and what follows the comma
         *                          is taken as the next name of the list
         *   fewer                  ILLEGAL SYNTAX at what follows the ")"
         * An array without bounds and without a start value is ARRAY BOUNDS MISSING. A
         * name that fails so is reported again at the ENDMODULE (pending = 2).
         * Inside a routine none of this was measured (a local array without bounds,
         * bounds on a local that is no array: docs/measurements/types-2026-10-12.md
         * section 8), so there `strict` is 0: bounds are read as they come and nothing
         * is said. That silence is not a measurement. */
    s.d = d;
    s.y = y;
    s.type = type;
    s.name = name;
    s.strict = p->sc->kind == SC_MODULE && !importing;
    s.predeclared = predeclared;
    s.bounded = 0;
    s.shares = 0;
    s.importing = importing;
    declare_bounds(p, &s);
    if (is_op(p, PLANC_OP_INIT) &&
        (p->sc->kind == SC_RECORD ||
         (p->res->routine && type->kind != TY_ARRAY && type->kind != TY_RECORD)))
    {
        /* A plain data-element of a routine takes the same path (08006202 answers no
         * there too; the descriptor 08009B20 has this one reference): INITIAL VALUE
         * ILLEGAL HERE "<name>" and the value is not read - dcl/MS08 "INTEGER : k := 5",
         * K4P382 "INTEGER : a := MOD 3" in the main program (one message, no ILLEGAL
         * DATA TYPE "MOD"). An array or a record of a routine with a start value is not
         * measured: it stays refused in the lowering. */
        /* PLANC-500 G, the declaration reader 080063D4: at ":=" (code 38H, 08006B28) it asks
         * 08006202 whether a start value may stand here; while a record specification is
         * open (08008E44 set, 0800620A) the answer is no, and the name gets INITIAL VALUE
         * ILLEGAL HERE "<name>" (descriptor 08009B20, 08006B8E) - with the warning "- IN
         * RECORD SPECIFICATION" like every error there - and the declaration's catcher
         * 080063DC skips the rest of the statement: the value is not read, a name behind
         * a "," is not declared. dcl/K4P381 ("a := MOD 3"), K4P422 ("a := 3"), K4P423
         * ("a := 3, b": "v.b" later is ILLEGAL SYNTAX "B"), K4P424; equal on PLANC-100 F. */
        declare_finish(p, &s);
        error_named(p, name, PLANC_D_INITIAL_ILLEGAL);
        while (!is_eos(p))
        {
            next(p); /* the catcher 080063DC: to the end of the statement */
        }
        return 1;
    }
    declare_start_value(p, &s);
    declare_finish(p, &s);
    return 0;
}

/*
 * A MESSAGE INSIDE IMPORT ENDS THE IMPORT STATE (PLANC-100 F)
 *
 * Read in nd100/PLANC-100-F00.PROG (word addresses of bank 1) and traced under nd100x:
 * - IMPORT (routine 2555) sets the parse state, data cell 1BE3, to 4 (2558-2559).
 * - The message raiser (2025) sets that state to 1 when it is 4 or 5 (202F-2038): any
 *   message inside an IMPORT leaves the IMPORT state for the rest of the statement, also
 *   for the items after a "," (probe: "IMPORT (xraddr : zz), (ROUTINE VOID, INTEGER (BYTES)
 *   : r2)" reads r2 as a definition).
 * - The routine declaration (2E95), after the name, takes the declaration path only when
 *   the state is 4 (2F7E-2F81, LDA I of 1BE3, SAT 4; jump to 316B). In state 1 it goes on
 *   as the heading of a routine with a body (2FD7 on; 3047-3048 set the state to 2): the
 *   formal names, the end of the heading and the body read as for a routine at the outer
 *   level of the module.
 * Measured: FTYN09 ("IMPORT (ROUTINE VOID, xraddr (BYTES) : xraddrof)" gives
 * NOT PREVIOUSLY DECLARED "XRADDR", then the messages of "ROUTINE VOID, VOID (BYTES) :
 * xraddrof)" at the outer level), and the same pairs for no parameters, a name behind the
 * routine's name, two parameter types, "(pp)" and "," behind the name: each gives, after the
 * first message, exactly what the routine heading at the outer level gives (both measured
 * on PLANC-100 F). The data-element of an IMPORT has no such path (TYN10: one message).
 * PLANC-500 G gives one more message (TYN09 line 5); its code was not read, so this is
 * the ND-100 target only.
 */
static int import_reads_definition(const parser *p, int importing)
{
    return importing && p->importing > 0 && p->lay->machine == 100 &&
           p->res->ndiags > p->import_ndiags;
}

static void parse_declaration(parser *p, fe_node *parent, fe_type *type, int importing)
{
    if (type->kind == TY_ROUTINE)
    {
        expect_op(p, PLANC_OP_COLON);
        if (p->failed && p->lay->machine == 100 && !importing)
        {
            /* PLANC-100 F, the declaration reader 299F: after the type (35FA at 29B9) it asks
             * for ":" through 54E8 (kind 33H, 29BC-29BE). 54E8 on another word gives EXPECTS
             * ":" ILLEGAL SYNTAX "<word>" (2025 at 5574), puts the word back (54AF at 5548)
             * and returns normally (EE5A at 554A); for a routine type (29C0-29C5) the routine
             * declaration 2E95 is called (29C8) and reads that word as the name (514B at
             * 2E9A). parse_routine does that here. Probes K4P127, K4P129 (BUGS.md B16).
             * Not read on PLANC-500 G, and not inside IMPORT: unchanged there. */
            p->failed = 0;
            parse_routine(p, parent, type, importing);
            return;
        }
        if (!p->failed && import_reads_definition(p, importing))
        {
            int saved = p->importing;
            p->importing = 0;
            parse_routine(p, p->import_parent, type, 0);
            p->importing = saved;
            p->import_left = 1;
            return;
        }
        if (!p->failed)
        {
            parse_routine(p, parent, type, importing);
        }
        return;
    }
    expect_op(p, PLANC_OP_COLON);
    do
    {
        if (parse_declarator(p, parent, type, importing))
        {
            return;
        }
    } while (!p->failed && accept_punct(p, ','));
}

static void parse_decl_statement(parser *p, fe_node *parent)
{
    fe_type *ty;
    const planc_token *first = tk(p);
    size_t at = p->i;
    p->decl_first = first; /* for the rule of T14 in parse_declaration */
    ty = parse_type(p);
    p->decl_type_words = (int)(p->i - at);
    if (!p->failed && ty && ty->kind == TY_SET && first->kind == PLANC_TOK_IDENT &&
        small_range_fails(ty->base))
    {
        /* data-elements of a set type that got OUT OF RANGE at its TYPE get it once more
         * for each declaration - once for the line, whatever the number of names (probes
         * tests/oracle/be SC03 line 9, tests/oracle/dcl SR01 lines 7 and 8; BUGS.md B5) -
         * and a start value in that declaration gets none of its own (DCL37 line 4,
         * "rset : rs := (10, 12, 20), r2": one warning). Two start values in one such
         * declaration, and a set type written out in the declaration, are not measured. */
        diag_at(p, first, PLANC_SEV_WARNING, PLANC_D_OUT_OF_RANGE,
                planc_message_text(PLANC_D_OUT_OF_RANGE));
        p->set_decl_warned = 1;
    }
    if (!p->failed)
    {
        parse_declaration(p, parent, ty, 0);
    }
    p->set_decl_warned = 0;
    p->decl_first = NULL;
}

static void typedef_item(parser *p, fe_node *parent);

/* TYPE name = type { , name = type } (RM 4481). PLANC-500 G, the TYPE routine 08005F2E:
 * after each type (08006050) it calls 0800C786 with kind 2F (08006064). A "," (kind 34)
 * means one more item, and an end of statement straight after it is passed over
 * (0800C79D-0800C7B0), so the list goes on on the next line; the routine then goes back for
 * the next name (0800606F). Any other word is put back (0800C7B4) and 0800C67E expects the
 * end of the statement: ILLEGAL SYNTAX "<word>", the word left, no error (it returns
 * normally), so the word starts the next statement. Probes dcl/K4P91 (", " on one line and
 * at the end of a line, at module level and in a routine: no message), K4P92 and K4P93
 * ("TYPE a2 = INTEGER q": ILLEGAL SYNTAX "Q", then q starts a statement), K4P88 (ENDROUTINE
 * behind the ENDRECORD it wanted: ILLEGAL SYNTAX "ENDROUTINE", and the routine ends). */
static void parse_typedef(parser *p, fe_node *parent)
{
    next(p);
    for (;;)
    {
        int saved_resume = p->resume;
        p->resume = 0;
        typedef_item(p, parent);
        if (p->failed || p->resume)
        {
            /* the error went up from the item (ifkret at 08006056), or the name was taken
             * (probe DCL42: the list around reads on, typedef_item) */
            p->resume |= saved_resume;
            return;
        }
        p->resume = saved_resume;
        if (accept_punct(p, ','))
        {
            if (tk(p)->kind == PLANC_TOK_EOS)
            {
                next(p); /* 0800C7A4: the end of statement behind "," is passed */
            }
            continue;
        }
        if (!is_eos(p))
        {
            syntax_and_go_on(p); /* 0800C7C0: the word stays */
            p->resume = 1;       /* and starts the next statement (module_item_tail) */
        }
        p->resume |= saved_resume;
        return;
    }
}

/* One "name = type" of a TYPE statement. */
static void typedef_item(parser *p, fe_node *parent)
{
    fe_node *d = node(p, N_TYPEDEF);
    const planc_token *name;
    fe_type *ty;

    name = tk(p);
    if (name->kind != PLANC_TOK_IDENT)
    {
        error_syntax(p);
        return;
    }
    next(p);
    if (lookup(p, name->text) && !lookup(p, name->text)->pending)
    {
        declare(p, name, SY_TYPE, &p->ty_err); /* the name is taken: probe DCL42 */
        p->resume = 1;
        return;
    }
    expect_op(p, PLANC_OP_EQ);
    if (p->failed)
    {
        return;
    }
    /* A record may point at itself through its own name (linked lists, RM 5990): the
     * name is known as a type while its body is read.
     *
     * The name gets an empty type of its own (kind TY_ERROR, but not the shared
     * p->ty_err) and that same object is filled in below with "*y->type = *ty" when the
     * body has been read. parse_type knows such a type by exactly that test and hands
     * out the object itself, not a copy; a copy made while the body is read would stay
     * empty for ever. That was a defect found with probe BE18 ("np.next.val" had no
     * component; docs/measurements/backend-2026-10-11.md 1.12). The two places must
     * stay in step: do not allocate a new type here in place of filling this one. */
    {
        fe_sym *y = declare(p, name, SY_TYPE, new_type(p, TY_ERROR));
        int32_t saved_parent = p->sym_parent;
        if (!y)
        {
            return; /* the name is taken: probe DCL42 */
        }
        /* for the tools: the components of a record and the values of an enumeration
         * that are read now belong to this TYPE */
        if (y->decl_id)
        {
            p->sym_parent = (int32_t)y->decl_id - 1;
        }
        p->type_of_typedef = 1; /* forward_types_left: counts twice */
        {
            /* PLANC-500 G keeps the name's entry in 08008E3C while the type is read
             * (08005F9C) and puts the old value back after it (08006057) */
            fe_type *saved_entry = p->typedef_entry;
            const planc_token *saved_at = p->typedef_at;
            p->typedef_entry = y->type;
            p->typedef_at = tk(p);
            ty = parse_type(p);
            p->typedef_entry = saved_entry;
            p->typedef_at = saved_at;
        }
        p->sym_parent = saved_parent;
        *y->type = *ty;
        if ((ty->kind == TY_ENUM || ty->kind == TY_RECORD || ty->kind == TY_ARRAY) &&
            !y->type->name)
        {
            /* for messages: type_name. The literals point at `ty`, every later use of
             * the type name at a copy of y->type. An array TYPE gets its name only so that
             * type_name can tell it from an array declared without one (QK37): how the
             * real compiler names an array TYPE in a message is not measured. */
            ty->name = y->type->name = y->key;
        }
        d->sym = y;
        d->type = y->type;
    }
    add(p, parent, d);
}

/* CONSTANT name [= lit-expr] { , name [= lit-expr] } (RM 4124). A name without a value
 * gets the last integer value of the statement plus one, starting at 0; real and boolean
 * constants in between do not disturb the count (probes DCL01, DCL02). */
static void parse_constant(parser *p, fe_node *parent)
{
    next(p);
    p->next_const = 0;
    do
    {
        fe_node *d = node(p, N_CONSTDEF);
        const planc_token *name = tk(p);
        fe_type *ty = &p->ty_int;
        int32_t v = p->next_const;
        int known = 1;
        fe_node *def = NULL; /* the expression behind "=" */
        if (name->kind != PLANC_TOK_IDENT)
        {
            error_syntax(p);
            return;
        }
        next(p);
        if (lookup(p, name->text) && !lookup(p, name->text)->pending)
        {
            declare(p, name, SY_CONST, ty); /* the name is taken: probe DCL42 */
            p->put_back = (size_t)(name - p->t) + 1;
            p->resume = 1;
            return;
        }
        if (accept_op(p, PLANC_OP_EQ))
        {
            fe_node *e = parse_expr(p, 2);
            def = e;
            add(p, d, e);
            if (e && e->type)
            {
                ty = e->type;
            }
            known = eval(p->lay, e, &v);
        }
        d->sym = declare(p, name, SY_CONST, ty);
        if (!d->sym)
        {
            return;
        }
        d->sym->has_value = known != 0;
        if (!known && def &&
            (def->kind == N_REAL ||
             (def->kind == N_UNARY && def->op == PLANC_OP_MINUS && def->nkids == 1 &&
              def->kids[0] && def->kids[0]->kind == N_REAL)))
        {
            d->sym->real_def = def; /* a named REAL constant: the lowering reads the literal */
        }
        d->sym->is_bool = known == 2;
        d->sym->value = v;
        if (known == 1)
        {
            p->next_const = (int32_t)((uint32_t)v + 1u);
        }
        add(p, parent, d);
    } while (!p->failed && accept_punct(p, ','));
}

/* A declaration starts with a type. A name counts only if it is a type name and is
 * followed by ':' or one of the words that continue a type; otherwise "type ( ... )" at
 * the start of a statement would be read as a set constant (X-24, X-65). */
static int starts_declaration(parser *p)
{
    const planc_token *t = tk(p);
    const planc_token *n;
    if (t->kind == PLANC_TOK_KEYWORD)
    {
        return starts_type(p) || t->sub == PLANC_KW_TYPE || t->sub == PLANC_KW_CONSTANT;
    }
    /* A name that is not declared, followed by ":" or POINTER, where a declaration may
     * stand: the real compiler reads a declaration whose type is not known - NOT
     * PREVIOUSLY DECLARED "XRADDR" for "xraddr : v1" (probe TYN01), no message for
     * "xraddr POINTER : pp" (TYN08), and the same in the declaration part of a routine
     * (TYN13, FWD05, DCL24). parse_type gives the message. Any other unknown name at the
     * start of a statement in parse state 1-3 is read as the type of an unknown
     * declaration too (unknown_type_statement; docs/measurements/unknown-name-2026-10-15.md
     * section 3), "xraddr ARRAY : arr(1:3)" included (TYN12): ARRAY is then the name that
     * is consumed. */
    if (t->kind == PLANC_TOK_IDENT && !lookup(p, t->text) && predeclared_kind(p, t) != FE_KIND_TYPEOF)
    {
        n = peek1(p);
        return (n->kind == PLANC_TOK_OP && n->sub == PLANC_OP_COLON) ||
               (n->kind == PLANC_TOK_KEYWORD && n->sub == PLANC_KW_POINTER);
    }
    if (t->kind != PLANC_TOK_IDENT || !starts_type(p))
    {
        return 0;
    }
    n = peek1(p);
    if (n->kind == PLANC_TOK_OP && n->sub == PLANC_OP_COLON)
    {
        return 1;
    }
    if (n->kind == PLANC_TOK_KEYWORD)
    {
        switch ((planc_keyword)n->sub)
        {
        case PLANC_KW_ARRAY:
        case PLANC_KW_POINTER:
        case PLANC_KW_SET:
        case PLANC_KW_READ:
        case PLANC_KW_WRITE:
        case PLANC_KW_PACKED:
        case PLANC_KW_RECORD:
            return 1;
        default:
            return 0;
        }
    }
    /* TYPEOF name : ... and TYPEOF ( name ) : ... */
    return predeclared_kind(p, t) == FE_KIND_TYPEOF;
}

/* In the declaration part of a routine a type name followed by "(" starts a declaration
 * too, not a set constant: "dset (tue) =: ls" as the first statement is EXPECTS ":"
 * ILLEGAL SYNTAX "(" (RM 5790 says the statement must then stand in parentheses; probes
 * DCL33, DCL57). */
static int starts_local_declaration(parser *p)
{
    const planc_token *t = tk(p);
    const planc_token *n;
    if (starts_declaration(p))
    {
        return 1;
    }
    if (t->kind != PLANC_TOK_IDENT || !starts_type(p))
    {
        return 0;
    }
    n = peek1(p);
    return n->kind == PLANC_TOK_PUNCT && n->sub == '(';
}

/* IMPORT [ (SYSTEM) | (COMMON) ] declaration
 * IMPORT ( declaration ) { , ( declaration ) }
 * IMPORT name { , name }                  a TYPE or CONSTANT of an outer module (M-035)
 * (M-017..M-020)
 *
 * Limits, each with its source:
 *   - WHERE an IMPORT may stand is not checked. The real compiler takes it after TYPE
 *     but not after the first data declaration of the module: "INTEGER ARRAY :
 *     stack(0:300)" and then IMPORT is MISPLACED STATEMENT "IMPORT"
 *     (docs/measurements/backend-2026-10-11.md 1.17). Ours takes an IMPORT anywhere in
 *     a module (parse_module_items) and in the declaration part of a routine
 *     (parse_statements). No BUGS.md entry names this; a program the real compiler
 *     refuses for it compiles here.
 *   - a record type an IMPORT uses must be declared before it, and types are not shared
 *     between the modules of one file (NOT PREVIOUSLY DECLARED "REC", same section).
 *     That follows here from the scopes: every module has its own (parse_module). The
 *     message for an unknown type name is not the real one yet: see parse_type.
 *   - the types of an IMPORT and of the matching EXPORT are not compared, also inside
 *     one file. The real compiler does not compare them either unless both modules are
 *     nested in another one (program ch14/T1406, docs/tutorial/new-findings.md A.10;
 *     RM 8.3). The nested case is not built and not measured.
 *   - IMPORT (SYSTEM) and IMPORT (COMMON) are only marked (NF_SYSTEM); the lowering
 *     refuses them because what the real compiler writes for them is not measured
 *     (docs/measurements/backend-2026-10-11.md 1.11).
 *   - an imported array without bounds: see parse_declaration (probe BE34, SPLITB). */
/* A name in "IMPORT name { , name }" that is declared nowhere: the real IMPORT (08005B13)
 * looks the name up (0800BD99, called at 08005C0A), finds nothing and gives ERROR NOT
 * PREVIOUSLY DECLARED with no name, as there is no entry to name (08005CD3, message text at
 * 08009954, entry 0 passed to 0800500A); then it reads on to the "," or the end of the
 * statement (08005CFD, 0800C786 with kind 2F) and takes the next name of the list. Trace of
 * probe exp/QH15 ("IMPORT xg"). A CONSTANT of the same module ("CONSTANT k = 4", then
 * "IMPORT k") gives NOT PREVIOUSLY DECLARED "K", with the name (probe exp/QJ04; where the
 * real code gives it was not traced). Other kinds of names found are not measured and give
 * nothing here. */
/* Is the name at the cursor a TYPE declared in the module being read (its own scope or one
 * inside it), not in a module around it? */
static int type_of_this_module(parser *p)
{
    const scope *s;
    if (tk(p)->kind != PLANC_TOK_IDENT)
    {
        return 0;
    }
    for (s = p->sc; s; s = s->up)
    {
        const fe_sym *y = find_in(s->syms, tk(p)->text);
        if (y)
        {
            return y->kind == SY_TYPE;
        }
        if (s->kind == SC_MODULE)
        {
            break;
        }
    }
    return 0;
}

/* Is the name at the cursor declared in the module being read (its own scope or one inside
 * it), not only in a module around it? */
static const fe_sym *name_of_this_module(parser *p)
{
    const scope *s;
    for (s = p->sc; s; s = s->up)
    {
        const fe_sym *y = find_in(s->syms, tk(p)->text);
        if (y || s->kind == SC_MODULE)
        {
            return y;
        }
    }
    return NULL;
}

/* One name of "IMPORT name { , name }". Read in PLANC-500 G, the IMPORT reader 08005B13: the
 * symbol reader (0800BF1A at 08005BB1) looks in the table of this module (08008E0C) only. A
 * TYPE found there (kind 3) is read as a declaration before this (type_of_this_module). Any
 * other name found there (kind not 1, 08005BF0-08005BF2) goes to 08005CE9: ERROR NOT PREVIOUSLY
 * DECLARED with the entry's name (descriptor 08009960): "CONSTANT k = 4", then "IMPORT k" in the
 * same module (probe exp/QJ04). A name not in this module (kind 1) is looked up in the module
 * around it (0800BD99 at 08005C0A): found as a CONSTANT (kind 2) or TYPE (kind 3) it is taken
 * (the kind tests at 08005C20-08005C26; "CONSTANT k = 4" in the outer module, "IMPORT k" in a
 * nested one gives no message and k is 4: probe dcl/QO11, PLANC-500 G and PLANC-100 F); found
 * nowhere it is NOT PREVIOUSLY DECLARED with no name (08005CD3, descriptor 08009954; probe
 * exp/QH15). An entry of another kind found outside (08005C28: kind 4BH is taken, the rest
 * goes to 08005CD3 with the entry) is not mapped to our kinds: refused by name. */
static void import_name_known(parser *p)
{
    const fe_sym *y;
    char buf[300];
    if (tk(p)->kind != PLANC_TOK_IDENT)
    {
        return;
    }
    if (name_of_this_module(p) != NULL)
    {
        planc_message_put(PLANC_D_NOT_DECLARED, buf, sizeof buf, 100, tok_name(tk(p)), NULL);
        error_text_at_force(p, tk(p), PLANC_D_NOT_DECLARED, buf);
        return;
    }
    y = lookup(p, tk(p)->text);
    if (y == NULL)
    {
        error_text_at_force(p, tk(p), PLANC_D_NOT_DECLARED,
                            planc_message_head_str(PLANC_D_NOT_DECLARED));
    }
    else if (y->kind != SY_CONST && y->kind != SY_TYPE)
    {
        fe_refuse(p->res, tk(p),
                  "IMPORT of a name of an outer module that is no CONSTANT or TYPE (the kinds "
                  "08005C28 takes besides 2 and 3 are not read)");
    }
}

static void parse_import(parser *p, fe_node *parent)
{
    fe_node *im = node(p, N_IMPORT);
    next(p);
    add(p, parent, im);
    p->importing++; /* for the tools: sym_record */
    p->import_ndiags = p->res->ndiags; /* import_reads_definition */
    p->import_parent = parent;
    p->import_left = 0;
    if (is_punct(p, '(') && peek1(p)->kind == PLANC_TOK_IDENT &&
        (strcmp(peek1(p)->text, "SYSTEM") == 0 || strcmp(peek1(p)->text, "COMMON") == 0))
    {
        im->flags |= NF_SYSTEM; /* kept for the lowering */
        next(p);
        next(p);
        expect_punct(p, ')');
    }
    if (is_punct(p, '('))
    {
        do
        {
            expect_punct(p, '(');
            if (p->failed)
            {
                p->importing--;
                return;
            }
            parse_declaration(p, im, parse_type(p), 1);
            if (p->import_left)
            {
                /* the routine was read with its body (import_reads_definition); what is left
                 * goes to module_item_tail as after a routine at the outer level */
                p->import_left = 0;
                p->importing--;
                return;
            }
            expect_punct(p, ')');
        } while (!p->failed && accept_punct(p, ','));
        p->importing--;
        return;
    }
    if (starts_type(p) && !(tk(p)->kind == PLANC_TOK_IDENT && is_eos(p)))
    {
        const planc_token *n = peek1(p);
        if (type_of_this_module(p))
        {
            /* a TYPE of this same module: the symbol reader gives kind 3 for it and IMPORT
             * puts it back and reads a declaration (08005BB1, 08005BBF, 08005BCA calls
             * 080063D4). "TYPE t = INTEGER", then "IMPORT t": EXPECTS ":" ILLEGAL SYNTAX "END
             * OF STATEMENT" and the warning IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF
             * STATEMENT" (probe exp/QJ03). A name the reader does not find (kind 1) goes on
             * to 08005BF0 and is looked up in the outer module (0800BD99 at 08005C0A): that
             * is the outer module's type of the branch below. */
            int name_is_end = peek1(p)->kind == PLANC_TOK_EOS;
            parse_declaration(p, im, parse_type(p), 1);
            if (name_is_end && p->sc->kind == SC_MODULE && is_eos(p))
            {
                /* the declaration took the end of the statement as its name, so the tail of
                 * IMPORT (08005CFD, 0800C786 asked for kind 2FH) reads the first word of the
                 * next line: ILLEGAL SYNTAX "<word>" (0800C777), the word is put back and
                 * starts the next statement (08004662, 080046C1). Trace of exp/QJ03: line 4
                 * "INTEGER ARRAY : stack(0:300)" gets ILLEGAL SYNTAX "INTEGER" and is
                 * declared. Measured only at the outer level of a module. */
                next(p);
                p->failed = 0;
                p->resume = 2; /* module_item_tail */
            }
            p->importing--;
            return;
        }
        if (tk(p)->kind == PLANC_TOK_IDENT &&
            (n->kind == PLANC_TOK_EOS || n->kind == PLANC_TOK_EOF ||
             (n->kind == PLANC_TOK_PUNCT && n->sub == ',')))
        {
            /* names of an outer module's types: nothing to declare, they are in scope */
            do
            {
                import_name_known(p);
                next(p);
            } while (accept_punct(p, ','));
            p->importing--;
            return;
        }
        parse_declaration(p, im, parse_type(p), 1);
        p->importing--;
        return;
    }
    /* constants of an outer module */
    do
    {
        if (tk(p)->kind != PLANC_TOK_IDENT)
        {
            error_syntax(p);
            p->importing--;
            return;
        }
        import_name_known(p);
        next(p);
    } while (accept_punct(p, ','));
    p->importing--;
}

/* EXPORT [ (SYSTEM) ] name { , name } [ ALIAS 'x' { OR 'y' } ] (M-014, M-021)
 *
 * Read in full here. The lowering keeps one ALIAS per name (lower.c lower_exports): a single text
 * is the DEF/DDF name, a list "OR" the plain name, as in PLANC-500 G (probes EXS04, QH01, QH02).
 * "(SYSTEM)" after EXPORT is read and marked (NF_SYSTEM): the lowering gives each name the
 * link name "#" + name (probe QK18). What else it changes in the real compiler
 * is not measured. */
static void parse_export(parser *p, fe_node *parent)
{
    fe_node *ex = node(p, N_EXPORT);
    fe_export *made = NULL;
    next(p);
    add(p, parent, ex);
    /* PLANC-500 G (nd500/planc-500-g00.asm 08005D80-08005DC3): after "(" the next token is
     * read and its text compared with "SYSTEM" only (descriptor 08009974 -> 0800996C). SYSTEM:
     * ")" is expected. Anything else: that one token is dropped with no message and the token
     * after it is read as the first exported name, so "EXPORT (COMMON) xs" gives ILLEGAL
     * SYNTAX ")" (probe QK19, the same on PLANC-100 F). */
    if (is_punct(p, '('))
    {
        int system = peek1(p)->kind == PLANC_TOK_IDENT && strcmp(peek1(p)->text, "SYSTEM") == 0;
        next(p);
        next(p);
        if (system)
        {
            ex->flags |= NF_SYSTEM; /* the link name is '#' + name (lower_exports) */
            expect_punct(p, ')');
        }
    }
    do
    {
        if (tk(p)->kind != PLANC_TOK_IDENT && tk(p)->kind != PLANC_TOK_OP)
        {
            error_syntax(p);
            if (p->failed && tk(p)->kind != PLANC_TOK_ERROR && !is_eos(p))
            {
                /* The real compiler has read the bad token already (08005DC3 0800BF1A) when
                 * it reports it (0800500A); the module's catcher (08004628) goes on at once
                 * in the module head, so the next statement starts at the token after it.
                 * Probe QK19: "EXPORT (COMMON) xs" - after ILLEGAL SYNTAX ")" the "xs" is
                 * read as the start of a declaration (NOT PREVIOUSLY DECLARED "XS", EXPECTS
                 * ":" ...), on PLANC-500 G and PLANC-100 F alike. */
                next(p);
                p->failed = 0;
                p->resume = 1;
            }
            return;
        }
        if (tk(p)->kind == PLANC_TOK_IDENT && p->sc->kind == SC_MODULE)
        {
            /* PLANC-500 G 08005DC3-08005DEA: the symbol reader 0800BF1A looks in this
             * module's table only; a name found there (kind not 1) whose bit 40H of byte +8
             * is clear is the ERROR ILLEGAL SYNTAX "<name>" (descriptor 0800997C, through
             * 0800500A). Measured: a data-element or a routine declared in front of a
             * misplaced EXPORT (dcl/IMP08, MS13, exp/QF22); a name only an outer module has
             * is taken (dcl/K4P230). Bit 40H is not read: other kinds found are refused by
             * name. */
            const fe_sym *own = find_in(p->sc->syms, tk(p)->text);
            if (own && (own->kind == SY_VAR || own->kind == SY_ROUTINE) && !own->pending &&
                own->import_depth == 0)
            {
                error_syntax(p);
                return;
            }
            if (own)
            {
                fe_refuse(p->res, tk(p),
                          "EXPORT of a name this module has already, of a kind not measured "
                          "(bit 40H of byte +8 at 08005DD7 not read)");
            }
        }
        /* the node keeps the exported names: one N_NAME each, at the name's token. The
         * name is declared later in the module, so there is no symbol yet. */
        add(p, ex, node(p, N_NAME));
        {
            /* for the tools: the name is exported from this module; it is bound to its
             * declaration when that is asked for (planc_symbol_at) */
            planc_result *res = p->res;
            if (res->nexports == res->capexports)
            {
                size_t cap = res->capexports ? res->capexports * 2 : 16;
                fe_export *bigger = realloc(res->exports, cap * sizeof *bigger);
                if (bigger)
                {
                    res->exports = bigger;
                    res->capexports = cap;
                }
            }
            if (res->nexports < res->capexports)
            {
                made = &res->exports[res->nexports++];
                made->module = p->sym_module;
                make_key(made->key, tk(p)->text);
                made->alias = NULL;
                sym_bind(p, tk(p), NULL, res->nexports);
            }
            else
            {
                made = NULL;
            }
        }
        next(p);
        if (accept_kw(p, PLANC_KW_ALIAS))
        {
            while (tk(p)->kind == PLANC_TOK_STRING)
            {
                ex->flags |= NF_ALIAS;
                if (made && !made->alias)
                {
                    made->alias = tk(p)->text;
                }
                next(p);
                if (is_op(p, PLANC_OP_OR) ||
                    (tk(p)->kind == PLANC_TOK_IDENT && strcmp(tk(p)->text, "OR") == 0))
                {
                    next(p);
                }
            }
        }
    } while (accept_punct(p, ','));
}

/* ---- statements -------------------------------------------------------------------- */

/* The kind of the word at the parser when it is USING or ENDUSING, the statement: kind 56 or 57,
 * otherwise 0. They are not in the manual's list of keywords; in version G they are predeclared
 * names (their symbol entries in nd500/planc-500-g00.dom: kind words 0x00001956 at 080145EC and
 * 0x00001957 at 0801461E, both class 0) that a program may still declare as its own names
 * (probes KW38, KW39): then the program's entry is found first. PLANC-100 F has no USING
 * statement: the words are plain names there (probes FUSE01-FUSE06, FKW38, FKW39 in
 * tests/oracle100-fe). */
static int using_kind(parser *p, const planc_token *t)
{
    int k = predeclared_kind(p, t);
    return k == FE_KIND_USING || k == FE_KIND_ENDUSING ? k : 0;
}

static int is_word(parser *p, int kind)
{
    return using_kind(p, tk(p)) == kind;
}

static int ends_block(parser *p)
{
    const planc_token *t = tk(p);
    if (t->kind == PLANC_TOK_EOF)
    {
        return 1;
    }
    if (p->using_depth > 0 && is_word(p, FE_KIND_ENDUSING))
    {
        return 1;
    }
    if (t->kind != PLANC_TOK_KEYWORD)
    {
        return 0;
    }
    switch ((planc_keyword)t->sub)
    {
    case PLANC_KW_ELSE:
    case PLANC_KW_ELSIF:
    case PLANC_KW_ENDIF:
    case PLANC_KW_ENDDO:
    case PLANC_KW_ENDFOR:
    case PLANC_KW_ENDCASE:
    case PLANC_KW_INCASE:
    case PLANC_KW_ENDON:
    case PLANC_KW_ENDROUTINE:
    case PLANC_KW_ENDMODULE:
    case PLANC_KW_EXITFOR:
    case PLANC_KW_EXITWHILE:
    case PLANC_KW_ENDRECORD:
        return 1;
    default:
        return 0;
    }
}

/* The GO of "GO name", name not declared, is read again by the statement list around it
 * (probes GOP01-GOP10, DCL16, DCL24, T0607): the GO gives ILLEGAL SYNTAX "name" and ILLEGAL
 * DATA TYPE "GO"; the list it stood in ends (EXPECTS "<end word>" ILLEGAL SYNTAX "GO" at the
 * construct that wanted the end word), and the list around it reads the GO again with the
 * same two messages. A body of a routine reads it last and drops the rest of the statement.
 * Not measured: a name that is declared but is no label. */
static void go_pair(parser *p)
{
    char buf[160];
    planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 100, tok_name(p->go_label), NULL);
    diag_at(p, p->go_label, PLANC_SEV_ERROR, PLANC_D_ILLEGAL_SYNTAX, buf);
    diag_at(p, p->go_lost, PLANC_SEV_ERROR, PLANC_D_ILLEGAL_DATA_TYPE,
            msg_word(PLANC_D_ILLEGAL_DATA_TYPE, "GO"));
}

static int go_lost_end(parser *p, const char *word)
{
    char buf[200];
    if (!p->go_lost)
    {
        return 0;
    }
    expects_text(buf, sizeof buf, word, "GO");
    diag_at(p, p->go_lost, PLANC_SEV_ERROR, PLANC_D_EXPECTS, buf);
    while (p->go_extra-- > 0)
    {
        diag_at(p, p->go_lost, PLANC_SEV_ERROR, PLANC_D_REQUIRE_ELSE,
                planc_message_text(PLANC_D_REQUIRE_ELSE));
    }
    p->go_extra = 0;
    go_pair(p);
    p->failed = 1;
    return 1;
}

/* The list inside the construct met ENDROUTINE (stmt_list_closers, 080049B5): the error is
 * passed on to the construct, which ends with no look at its end word. */
static int inner_endroutine_met(parser *p)
{
    if (!p->inner_endroutine)
    {
        return 0;
    }
    p->inner_endroutine = 0;
    p->failed = 0;
    return 1;
}

static void missing_end(parser *p)
{
    p->failed = 0;
    error_text(p, tk(p), PLANC_D_MISSING_END, planc_message_text(PLANC_D_MISSING_END));
    /* the word that stands there is not dropped: an ENDROUTINE in the place of an ENDFOR
     * still ends its routine (probes TYP13-TYP15) */
    p->failed = 0;
}

/* The closing word of a construct: another symbol is EXPECTS "<word>" ILLEGAL SYNTAX "<it>"
 * and stays; only the end of the routine or of the source is MISSING KEYWORD (as the IF,
 * probes LEX72, LEX31, TYP13-TYP15; the FOR and DO of probes NIC05 and T0504). */
static void expect_end(parser *p, planc_keyword kw, const char *word)
{
    if (inner_endroutine_met(p))
    {
        return;
    }
    if (accept_kw(p, kw))
    {
        return;
    }
    if (tk(p)->kind == PLANC_TOK_EOF)
    {
        missing_end(p);
        return;
    }
    p->failed = 0;
    error_expects(p, word);
}

/* Notes an item of a USING that is a record or a record pointer, for an editor
 * (fe_using in fe_internal.h, planc_using_components in planc.h). The range is filled in
 * by parse_using once the item list and the block have been read. */
static void using_note(parser *p, const fe_type *rec, uint16_t file)
{
    planc_result *res = p->res;
    fe_using *u;
    if (res->nusings == res->capusings)
    {
        size_t cap = res->capusings ? res->capusings * 2 : 16;
        fe_using *bigger = realloc(res->usings, cap * sizeof *bigger);
        if (!bigger)
        {
            return;
        }
        res->usings = bigger;
        res->capusings = cap;
    }
    u = &res->usings[res->nusings++];
    u->file = file;
    u->start = 0;
    u->end = 0;
    u->rec = rec;
}

/* One item of a USING: the hidden pointer, the store that sets it and the scope with the names of
 * the components. top is the outermost scope (where ADDR lives); *scopes counts the scopes opened.
 * Returns 0 when the item could not be read or was refused (the item loop stops). */
static int using_item(parser *p, fe_node *n, scope *top, int *scopes)
{
    const planc_token *at = tk(p);
    fe_node *item = parse_expr(p, 2);
    fe_node *decl;
    fe_node *st;
    fe_node *store;
    fe_node *target;
    fe_node *value;
    fe_type *rec = NULL;
    fe_type *pt;
    fe_sym *tmp;
    fe_sym *f;

    if (p->failed || !item)
    {
        return 0;
    }
    if (item->type && item->type->kind == TY_RECORD)
    {
        rec = item->type;
    }
    else if (item->type && item->type->kind == TY_POINTER && item->type->base &&
             item->type->base->kind == TY_RECORD)
    {
        rec = item->type->base;
    }

    /* the hidden pointer: a data-element of the routine that has no name */
    pt = new_type(p, TY_POINTER);
    pt->base = rec ? rec : &p->ty_int;
    tmp = new_sym(p, "USING", SY_VAR, pt);
    tmp->count = 1;
    decl = node(p, N_DECL);
    decl->sym = tmp;
    decl->type = pt;
    add(p, n, decl);

    target = node(p, N_NAME);
    target->sym = tmp;
    target->type = pt;
    if (!rec)
    {
        /* probe USE03: the type is named. Only INTEGER was measured. */
        if (item->type && item->type->kind == TY_INTEGER && item->type->bits == 0 &&
            !item->type->has_range)
        {
            diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_USING_NOT_RECORD,
                    msg_word(PLANC_D_USING_NOT_RECORD, "INTEGER"));
        }
        else
        {
            p->failed = 0;
            error_text(p, at, PLANC_D_NOT_SUPPORTED_YET,
                       "USING with an item that is no record, no record pointer and "
                       "no INTEGER: how PLANC-500 names its type in the warning is "
                       "not measured");
            p->res->diags[p->res->ndiags - 1].from_compiler = 0;
            return 0;
        }
        value = node(p, N_NIL);
        value->type = pt;
    }
    else if (item->type->kind == TY_POINTER)
    {
        value = item;
    }
    else
    {
        value = node(p, N_CALL); /* ADDR(item) */
        value->sym = find_in(top->syms, "ADDR");
        value->type = pt;
        add(p, value, item);
    }
    store = node(p, N_STORE);
    add(p, store, value);
    add(p, store, target);
    store->type = pt;
    st = node(p, N_EXPR);
    add(p, st, store);
    add(p, n, st);

    /* the names of the components, in a scope of their own */
    push_scope(p);
    (*scopes)++;
    for (f = rec ? rec->fields : NULL; f; f = f->next)
    {
        fe_sym *y = new_sym(p, f->name, SY_USING, f->type);
        y->using_ptr = tmp;
        y->using_field = f;
        y->next = p->sc->syms;
        p->sc->syms = y;
    }
    if (rec)
    {
        using_note(p, rec, at->file);
    }
    return 1;
}

/* USING item {, item} / statements / ENDUSING (RM 6723-6819; S-062..S-065).
 *
 * Measured on PLANC-500 G (docs/measurements/macros-using-2026-10-12.md section 2):
 *   - every item gets a pointer of its own in the frame of the routine, set once at the
 *     USING: the address of the record, or the value of the record pointer. A component
 *     named inside is reached through that pointer, so changing the index or the pointer
 *     the item was written with changes nothing inside the block (probe USE01; S-065).
 *   - the items open their scopes in the order written, so a component name that two
 *     records share means the record written last (probe USE02; S-064).
 *   - an item that is no record and no record pointer: the warning MUST BE A RECORD OR
 *     RECORD POINTER "<type>", its pointer is set to NIL and it brings no names (probe
 *     USE03).
 *   - no ENDUSING before the block around it ends: the warning ILLEGAL USING-ENDUSING
 *     NESTING on the line of the word that ends it (probe USE05).
 * The tree made here is described at N_USING in fe_internal.h.
 *
 * Limits (the same file, end of section 2):
 *   - refused with a message of our own, because not measured: an item that is no
 *     record, no record pointer and no plain INTEGER (how the real compiler names its
 *     type in the warning is known for INTEGER only), and a declaration inside the
 *     block.
 *   - not measured and NOT refused: a GO into or out of a block (D-79), and a block
 *     that is closed by ENDIF or another end word before its ENDUSING. Here the second
 *     gets the nesting warning at that word, as an ENDROUTINE does; that is taken over
 *     from probe USE05, not measured for the other end words.
 *   - the hidden pointer is set once, at the USING, and always loaded again where a
 *     component is used. The real compiler sometimes uses a register it remembers to
 *     hold the pointer; that is about the bytes of the code, not about what the
 *     program does. Do not turn a component inside the block into "item.component"
 *     worked out anew: probe USE01 changes the index inside the block and must still
 *     reach the first record. */
static fe_node *parse_using(parser *p)
{
    fe_node *n = node(p, N_USING);
    fe_node *body;
    int scopes = 0;
    scope *top = p->sc;
    size_t first_using = p->res->nusings;
    size_t last_using;
    size_t k;

    while (top->up)
    {
        top = top->up;
    }
    next(p);
    while (using_item(p, n, top, &scopes) && accept_punct(p, ','))
    {
    }
    /* the range where the components can be named alone, for an editor (fe_using) */
    last_using = p->res->nusings;
    for (k = first_using; k < last_using; k++)
    {
        p->res->usings[k].start = prev_token_end(p, p->res->usings[k].file);
    }

    if (!p->failed)
    {
        p->using_depth++;
        p->using_list_pending = 1;
        body = parse_statements(p);
        p->using_depth--;
        for (k = first_using; k < last_using; k++)
        {
            fe_using *u = &p->res->usings[k];
            /* start 0: the token before the block lies in another file */
            u->end = u->start != 0 && tk(p)->file == u->file && tk(p)->offset > u->start
                         ? tk(p)->offset
                                                                         : u->start;
        }
        add(p, n, body);
        if (body->ivalue)
        {
            p->failed = 0;
            error_text(p, &p->t[body->tok], PLANC_D_NOT_SUPPORTED_YET,
                       "a declaration inside USING (what PLANC-500 does with it is not "
                       "measured)");
            p->res->diags[p->res->ndiags - 1].from_compiler = 0;
            p->failed = 0;
        }
        if (is_word(p, FE_KIND_ENDUSING))
        {
            next(p);
        }
        else
        {
            diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_USING_NESTING,
                    planc_message_text(PLANC_D_USING_NESTING));
        }
    }
    while (scopes-- > 0)
    {
        pop_scope(p);
    }
    return n;
}

#include "asm100.inc"
#include "asm500.inc"

/*
 * $* - A LINE OF INLINE ASSEMBLY (BUGS.md A1)
 *
 * The line is in the notation of the ND-500's own assembler (RM 11121-11154): several
 * instructions parted by ';', a PLANC name written bare. What is taken here is what was
 * measured on PLANC-500 G; the forms and their probes are in asm500.inc.
 * The result is one N_DIRECTIVE node for the line, with one N_DIRECTIVE kid per
 * instruction: text = the instruction as the back end writes it (%1 %2 the data-elements,
 * %L the label), kids = the data-elements, sym = the label. Any other form is refused by
 * name - never dropped.
 */
static fe_node *parse_asm(parser *p)
{
    const planc_token *t = tk(p);
    fe_node *line = node(p, N_DIRECTIVE);

    line->ivalue = 0xFFFFFFFFu; /* the line; its kids are the instructions */
    if (p->lay->machine == 100)
    {
        /* MAC notation for PLANC-100 F (probes CH11, CH17, tests/oracle100 IA.. to IZ..):
         * the measured forms are taken in asm100.inc, every other is refused by name */
        return parse_asm100(p, t, line);
    }
    return parse_asm500(p, t, line);
}

static fe_node *parse_statement(parser *p);
static int shadow_statement_word(const planc_token *t);

/* PLANC-100 F gives the warning OUT OF RANGE for every selector that is worked out from
 * integers - a sum, a difference, a product, a quotient, a minus sign, MOD, AND, OR - also
 * when the operands are ranges that start at 0 (probes tests/oracle100 CY1 to CY9, CYA to
 * CYD, CZ2 to CZG; each .diag has the one warning at the CASE). PLANC-500 G was measured for
 * the sum only. */
static int case_worked_out_100(const parser *p, const fe_node *sel)
{
    const char *key;
    if (p->res->opt.target_machine != 100 || !sel || class_of(sel->type) != C_INT)
    {
        return 0;
    }
    if (sel->kind == N_UNARY)
    {
        return sel->op == PLANC_OP_MINUS;
    }
    if (sel->kind == N_BINARY)
    {
        return sel->op == PLANC_OP_PLUS || sel->op == PLANC_OP_MINUS || sel->op == PLANC_OP_STAR ||
               sel->op == PLANC_OP_SLASH;
    }
    if (sel->kind == N_CALL && sel->sym && sel->sym->std && sel->nkids == 2)
    {
        key = sel->sym->key;
        return key && (strcmp(key, "MOD") == 0 || strcmp(key, "AND") == 0 ||
                       strcmp(key, "OR") == 0);
    }
    return 0;
}

/* PLANC-100 F gives a constant selector from 128 to 255 NO warning - every other constant
 * gets OUT OF RANGE, 0 to 127 and the ones outside 0 to 255 alike (probes CU1 to CUF, CV1 to CV8:
 * 127 warns, 128, 129, 200, 254 and 255 do not, also written as 100 + 100 or by the name of a
 * CONSTANT). */
static int case_constant_in_byte_100(const parser *p, fe_node *sel)
{
    int32_t v;
    return p->res->opt.target_machine == 100 && sel && eval(p->lay, sel, &v) == 1 && v >= 128 &&
           v <= 255;
}

/* The warnings a CASE selector gets at the CASE, and the highest INCASE value the selector
 * allows (*limit stays -1 when there is no such bound). */
static void case_selector_checks(parser *p, const planc_token *at, fe_node *sel, ty_class sc,
                                 int32_t *limit)
{
    if (sel && !p->failed && (sc == C_BOOL || sc == C_PTR))
    {
        /* a selector that is a BOOLEAN or a pointer is warned about with the
                 * name of its type (probe TYP11) */
        type_named_message(p, at, PLANC_SEV_WARNING, sel, sel->type);
    }
    if (sel && !p->failed && !case_constant_in_byte_100(p, sel) &&
        (small_range_fails(sel->type) ||
         /* "r + 1" with r a range: for the real compiler the sum is a plain
                  * INTEGER, so the CASE is warned about (probe tests/oracle/be CS05 line
                  * 32; BUGS.md B5). Ours gives the sum the range of r elsewhere; only the
                  * measured operator, +, is taken here. */
         (sel->kind == N_BINARY && sel->op == PLANC_OP_PLUS && class_of(sel->type) == C_INT) ||
         case_worked_out_100(p, sel)))
    {
        diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_OUT_OF_RANGE,
                planc_message_text(PLANC_D_OUT_OF_RANGE));
    }
    else if (sel && sel->type && sel->type->kind == TY_INTEGER && sel->type->has_range &&
             sel->type->range_known)
    {
        /* the highest INCASE value is the largest one the bits of the range's top
                 * can hold: (0:9) takes 12 (probe NIC03), (0:7) does not take 9 (DCL49) */
        int bits = 1;
        while (bits < 8 && (1 << bits) <= sel->type->hi)
        {
            bits++;
        }
        *limit = (1 << bits) - 1;
    }
}

/* The INCASE arms of one CASE. Returns 1 when the CASE was given up inside a list (the
 * caller returns n at once); *broken is set when it was given up elsewhere. */
static int parse_case_arms(parser *p, fe_node *n, ty_class sc, uint8_t *all, int32_t limit,
                           int *broken)
{
    while (is_kw(p, PLANC_KW_INCASE))
    {
        fe_node *arm = node(p, N_INCASE);
        const planc_token *in = tk(p);
        p->failed = 0;
        if ((*broken))
        {
            error_syntax(p);
            skip_statement(p);
            p->failed = 0;
            add(p, arm, parse_statements(p));
            add(p, n, arm);
            continue;
        }
        next(p);
        p->ranges++;
        do
        {
            add(p, arm, parse_expr(p, 6));
        } while (accept_punct(p, ','));
        p->ranges--;
        if (!p->failed)
        {
            uint32_t walked = 0;
            check_incase(p, arm, sc, in, &walked);
            if (p->failed && walked > 0)
            {
                /* the values the real member walk had put in the set before the one it
                 * refused (check_incase); whether their SET MEMBER OVERLAP warnings come
                 * before the ILLEGAL SYNTAX, as the walk's order says, is not measured */
                uint32_t had = arm->nkids;
                arm->nkids = walked;
                (void)check_members(p, arm, 0, in, all, limit);
                arm->nkids = had;
            }
        }
        if (!p->failed && check_members(p, arm, 0, in, all, limit))
        {
            error_text(p, in, PLANC_D_INCASE_INVALID, planc_message_text(PLANC_D_INCASE_INVALID));
            if (p->list_nest > 0)
            {
                /* In a list inside IF, FOR, DO and the like the CASE is given up at
                         * once and the first value of the INCASE is left: the list ends there,
                         * the construct says EXPECTS ... ILLEGAL SYNTAX "" and the body reads the
                         * value as a statement (probes NIC01, NIC02, NIC05, T0504). */
                p->i = (size_t)(in - p->t) + 1;
                p->failed = 0;
                p->leave_list = 1;
                return 1;
            }
            skip_statement(p);
            p->failed = 0;
            (*broken) = 1;
        }
        add(p, arm, parse_statements(p));
        add(p, n, arm);
    }
    return 0;
}

/* PLANC-100 F: an ERROR for every value of the selector without an INCASE, at
                 * the ENDCASE (probes FDCL51 and the others of the CASE group in
                 * tests/oracle100-fe; BE09 gives it twice). The values counted are 0 to 255
                 * at most. */
static void require_else_100(parser *p, const fe_node *sel, ty_class sc, uint8_t *all)
{
    int lo = 0;
    int hi = 255;
    int v;
    int missing = 0;
    int ignore_incase = 0;
    if (sc == C_ENUM)
    {
        const fe_sym *f;
        hi = -1;
        for (f = sel->type->fields; f; f = f->next)
        {
            hi++;
        }
    }
    else if (sc == C_BOOL || sc == C_PTR)
    {
        ignore_incase = 1; /* all 256 are missing (probe FTYP11) */
    }
    else if (!small_range_fails(sel->type) && !case_worked_out_100(p, sel) && sel->type &&
             sel->type->kind == TY_INTEGER && sel->type->has_range && sel->type->range_known)
    {
        /* a small range (the one that gets no OUT OF RANGE): the values the bits of
                     * its highest value can hold - (1:5) gives 0 to 7 (probe FDCL48); any other
                     * integer selector (the one that gets OUT OF RANGE) counts 0 to 255 */
        int bits = 1;
        while (bits < 8 && (1 << bits) <= sel->type->hi)
        {
            bits++;
        }
        hi = (1 << bits) - 1;
    }
    for (v = lo; v <= hi; v++)
    {
        if (ignore_incase || !(all[v >> 3] & (1u << (v & 7))))
        {
            missing++;
        }
    }
    if (p->go_lost)
    {
        p->go_extra = missing; /* given between the EXPECTS and the GO again */
    }
    else
    {
        while (missing-- > 0)
        {
            error_text_at_force(p, tk(p), PLANC_D_REQUIRE_ELSE,
                                planc_message_text(PLANC_D_REQUIRE_ELSE));
        }
    }
}

static fe_node *parse_case_statement(parser *p, const planc_token *t)
{
    /* The values of all the INCASE lists of one CASE, one bit each, and whether
             * the CASE has been given up. Measured (probes DCL40, DCL48, DCL49, DCL51,
             * DCL53, DCL54, DCL56):
             *   - a selector of an integer type that is not "small" (small_range_fails):
             *     the warning OUT OF RANGE at the CASE;
             *   - in one INCASE list, a value written twice or a value below 0 or above
             *     255: the warning SET MEMBER OVERLAP;
             *   - a value that an earlier INCASE of the same CASE has, or one above the
             *     highest value of the selector's range: the error INCASE CONTAINS
             *     INVALID VALUE. The real compiler then gives the CASE up: the statements
             *     that follow are compiled as they stand, and every later INCASE, the
             *     ELSE and the ENDCASE of this CASE are ILLEGAL SYNTAX.
             * The whole table: docs/measurements/types-2026-10-12.md sections 2 and 6.
             * "CASE i" with a plain INTEGER is warned about too - that looks too strict
             * and is what the real compiler does; a probe with that warning gets no
             * .out from the oracle harness, so probes use INTEGER RANGE (0:n).
             * A CASE over a range without ELSE is no error here; on the ND-100 the
             * real PLANC-100 makes it one (docs/be-nd100/nd100-vs-nd500.md) and that is
             * not built in this file.
             * Not measured: a CASE whose selector is a number. */
    uint8_t all[32];
    int broken = 0;
    int has_else = 0;
    int32_t limit = -1;
    ty_class sc;
    const planc_token *at = t;
    fe_node *sel;
    fe_node *n;

    memset(all, 0, sizeof all);
    n = node(p, N_CASE);
    next(p);
    sel = parse_expr(p, 1);
    add(p, n, sel);
    if (p->failed && is_eos(p))
    {
        /* the selector gave its error at the end of the statement: the CASE handler
         * (08009752) has no catcher, the expression's catcher (0800E41E) passes the error
         * on and the CASE is given up - the catcher of the statement list around it decides
         * what is read next (trace of probe pre/CSX26, "CASE" alone before the module:
         * 0800E41E, then 08004628, then the MODULE of the next line) */
        return n;
    }
    sc = sel ? class_of(sel->type) : C_UNKNOWN;
    case_selector_checks(p, at, sel, sc, &limit);
    if (p->qual_first)
    {
        /* The CASE handler walks its selector (08009752, the walker called at 0800983D
         * after the selector is read at 080097C9): a component of an open record in it
         * is QUALIFIER REQUIRED raised through 0800500A. The handler has no catcher, so
         * the CASE is given up as for a selector error at the end of the statement
         * (above), and the INCASE and ENDCASE lines are read by the list around it
         * (probe dcl/K4P283 on G; PLANC-100 F repeats the messages of its last line
         * hundreds of times, real-compiler-faults.md). */
        qualifiers_said(p);
        return n;
    }
    while (tk(p)->kind == PLANC_TOK_EOS)
    {
        next(p);
    }
    if (parse_case_arms(p, n, sc, all, limit, &broken))
    {
        return n;
    }
    if (is_kw(p, PLANC_KW_ELSE))
    {
        if (broken)
        {
            p->failed = 0;
            error_syntax(p);
            p->failed = 0;
        }
        next(p);
        has_else = 1;
        add(p, n, parse_statements(p));
    }
    if (!broken && !has_else && (is_kw(p, PLANC_KW_ENDCASE) || p->go_lost) && sel &&
        (!p->failed || p->go_lost) && p->res->opt.target_machine == 100)
    {
        require_else_100(p, sel, sc, all);
    }
    else if (!broken && !has_else && is_kw(p, PLANC_KW_ENDCASE) &&
             (sc == C_BOOL || sc == C_PTR || (sc == C_ENUM && !covers(sel->type, all))))
    {
        /* no ELSE, and not every value of the selector has its INCASE (probes
                 * TYP11, TYP16, TYP18; an integer selector gets no such warning) */
        diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_REQUIRE_ELSE,
                planc_message_text(PLANC_D_REQUIRE_ELSE));
    }
    if (broken && is_kw(p, PLANC_KW_ENDCASE))
    {
        p->failed = 0;
        error_syntax(p);
        p->failed = 0;
        next(p);
    }
    else if (go_lost_end(p, "ENDCASE"))
    {
        return n;
    }
    else
    {
        expect_end(p, PLANC_KW_ENDCASE, "ENDCASE");
    }
    return n;
}

static fe_node *parse_if_statement(parser *p)
{
    fe_node *n;
    n = node(p, N_IF);
    next(p);
    {
        fe_node *c = parse_expr(p, 1); /* NULL when the condition is missing (FSW06) */
        add(p, n, c);
        check_condition(p, c);
    }
    qualifiers_said(p); /* the condition is checked as one expression (G 0800E3CC,
                         * walker at 0800E40E; probe dcl/K4P87 line 9) */
    if (p->failed && tk(p)->kind == PLANC_TOK_PUNCT && !stops_catcher(tk(p)))
    {
        /* A condition whose expression gave an error at a sign it could not take: the error
         * came up through the expression's catcher 0800E41E, which goes past the sign and on
         * to a word of kind 18H-2FH, here THEN (PLANC-500 G, probes dcl/K4P101 line 8 and
         * K4P102: "IF a = ) THEN b ENDIF" gives ILLEGAL SYNTAX ")" and then reads the list
         * behind THEN; "IF a = ) ENDIF" ILLEGAL SYNTAX ")" then EXPECTS "THEN" at ENDIF).
         * An error at a word (THEN itself, a name) is left as before: not measured here.
         * K4P102 line 6, "(b]": EXPECTS ")" and no skip on G, equal here too; which errors
         * the catcher 0800E41E passes up instead of skipping (code not 0) is not read. */
        expression_catcher_skip(p);
        p->failed = 0;
    }
    condition_catches(p);
    p->failed = 0; /* the IF wants THEN after a condition in error too (T0503 line 9) */
    expect_kw(p, PLANC_KW_THEN);
    add(p, n, parse_statements(p));
    while (is_kw(p, PLANC_KW_ELSIF))
    {
        next(p);
        p->failed = 0;
        {
            fe_node *c = parse_expr(p, 1); /* NULL when the condition is missing */
            add(p, n, c);
            check_condition(p, c);
        }
        /* ELSIF reads its condition with the IF's own reader 0800D54B (called at 08009627
         * for IF and 08009691 for ELSIF), so it is walked the same way: QUALIFIER REQUIRED
         * for the first component of an open record in it (probe dcl/K4P281, equal on G
         * and F). */
        qualifiers_said(p);
        condition_catches(p);
        expect_kw(p, PLANC_KW_THEN);

        add(p, n, parse_statements(p));
    }
    if (accept_kw(p, PLANC_KW_ELSE))
    {
        add(p, n, parse_statements(p));
    }
    /* The real IF expects ENDIF (0800972B): any other symbol is EXPECTS "ENDIF"
             * ILLEGAL SYNTAX "<it>", the symbol stays, and the IF is done (probe LEX72:
             * a THEN list that ended on a malformed token leaves the end of statement).
             * MISSING KEYWORD is the statement list's message when it meets ENDROUTINE
             * inside a construct (080049B5; probes LEX31, TYP13-TYP15); missing_end. */
    if (inner_endroutine_met(p))
    {
        return n;
    }
    if (go_lost_end(p, "ENDIF"))
    {
        return n;
    }
    if (!accept_kw(p, PLANC_KW_ENDIF))
    {
        if (tk(p)->kind == PLANC_TOK_EOF)
        {
            missing_end(p);
        }
        else
        {
            p->failed = 0;
            error_expects(p, "ENDIF");
        }
    }
    return n;
}

/* PLANC-100 F: the warning FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION at the line of the FOR,
 * given after the message EXPECTS "DO" when there is one (probe ZF5). Measured
 * (docs/measurements/for-max-one-2026-11-22.md; probes XF13, BE09 of tests/oracle100, ZF1 to
 * ZF8, ZH1 to ZH8):
 *   - one warning for EACH range in the list whose two bounds are constants and the first is
 *     not below the second: 1:1, 2:1, 3:1, REVERSE 3:1, REVERSE 1:1, 3:1,5 and 1:3,5:5 one
 *     warning, 2:1,1:1 two; n:n (a data-element) none, 1:3 and REVERSE 1:3 none;
 *   - one warning when the list is a single value, constant or not (IN 5, IN 0, IN n); none
 *     for two values (5,6 and 5,n) and none for an array (BE09 line 121, FOR i IN arr).
 * A set as the single value is not measured; it is treated like the array (no warning).
 * PLANC-500 G gives none of these (tests/oracle/be BE09 line 180, tests/tutorial/ch21/T2105).
 * Not measured: the warning when check_for gave an error, so none is given then. */
static void for_max_one(parser *p, const fe_node *n, const planc_token *t)
{
    uint32_t i;
    if (p->res->opt.target_machine != 100)
    {
        return;
    }
    if (n->nkids == 2 && n->kids[1] && n->kids[1]->kind != N_RANGE)
    {
        const fe_node *v = n->kids[1];
        const fe_type *ty = v->type;
        if (!(ty && (ty->kind == TY_SET || ty->kind == TY_ARRAY)))
        {
            diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_FOR_MAX_ONE,
                    planc_message_text(PLANC_D_FOR_MAX_ONE));
        }
        return;
    }
    for (i = 1; i < n->nkids; i++)
    {
        fe_node *r = n->kids[i];
        int32_t lo;
        int32_t hi;
        if (r && r->kind == N_RANGE && r->nkids == 2 && r->kids[0] && r->kids[1] &&
            eval(p->lay, r->kids[0], &lo) == 1 && eval(p->lay, r->kids[1], &hi) == 1 && lo >= hi)
        {
            diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_FOR_MAX_ONE,
                    planc_message_text(PLANC_D_FOR_MAX_ONE));
        }
    }
}

static fe_node *parse_for_statement(parser *p, const planc_token *t)
{
    fe_node *n;
    const planc_token *in_tok;
    n = node(p, N_FOR);
    next(p);
    add(p, n, parse_expr(p, 12)); /* the control variable */
    in_tok = tk(p);
    if (tk(p)->kind == PLANC_TOK_IDENT && strcmp(tk(p)->text, "IN") == 0)
    {
        next(p);
    }
    else
    {
        error_expects(p, "IN");
    }
    if (accept_kw(p, PLANC_KW_REVERSE))
    {
        n->flags |= NF_REVERSE;
    }
    p->ranges++;
    do
    {
        add(p, n, parse_expr(p, 6));
    } while (accept_punct(p, ','));
    p->ranges--;
    if ((n->flags & NF_REVERSE) && n->nkids == 2 && n->kids[1] && n->kids[1]->type &&
        n->kids[1]->type->kind == TY_SET && !p->failed)
    {
        /* FOR over the members of a set IN REVERSE: the warning NOT IMPLEMENTED at
                 * the FOR, and the real compiler writes the loop forward (probe
                 * tests/oracle/be FS02 lines 15 and 23; the lowering ignores REVERSE there) */
        diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_NOT_IMPLEMENTED,
                planc_message_text(PLANC_D_NOT_IMPLEMENTED));
    }
    else if ((n->flags & NF_REVERSE) && n->nkids == 2 && n->kids[1] &&
             n->kids[1]->kind == N_RANGE && n->kids[1]->nkids == 2 && n->kids[1]->kids[0] &&
             n->kids[1]->kids[0]->type && n->kids[1]->kids[0]->type->kind == TY_POINTER &&
             !p->failed)
    {
        /* FOR over one pointer implied range IN REVERSE: the warning NOT IMPLEMENTED at
         * the FOR, as for a set (probe tests/oracle/exp QG02 on PLANC-500 G, "FOR cur IN
         * REVERSE head:link DO"). The code the real compiler then writes is not measured. */
        diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_NOT_IMPLEMENTED,
                planc_message_text(PLANC_D_NOT_IMPLEMENTED));
    }
    if (!p->failed && check_for(p, n, in_tok))
    {
        /* after the error the rest of the line is not read: the ENDFOR on it
                 * is lost, and the FOR is closed by whatever closes it later (probes
                 * TYP13-TYP15: MISSING KEYWORD at the ENDROUTINE) */
        skip_statement(p);
        p->failed = 0;
    }
    else if (p->failed)
    {
        /* An error in the head (control variable, IN, the ranges): the real FOR (08009B27)
         * reads its head in 0800D69F, whose catcher 0800D6A7 reads symbols up to the end
         * of the statement (0800BF1A until kind 2F) and then reads the body (08009CFC);
         * the FOR then takes EXITFOR/EXITWHILE/ENDFOR as usual. So no EXPECTS "DO", and
         * the ENDFOR on a later line closes the loop (probe tests/oracle/exp FT04,
         * "FOR OVERFLOW": the nd500x trace of the compile runs 0800E416, 0800500A,
         * 0800D6A7, 0800D6B1, 08009CFC, then 08009C1B takes the ENDFOR; PLANC-100 F
         * prints the same one message, BUGS.md B13). */
        skip_statement(p);
        p->failed = 0;
    }
    else
    {
        expect_kw(p, PLANC_KW_DO);
        for_max_one(p, n, t);
        if (!p->failed && p->qual_first)
        {
            /* A control variable that is a component of an open record: the FOR head
             * builds the loop test from it and checks it as a condition (0800D930,
             * 0800DB70, 0800DE36 to 0800E3CC, walker at 0800E40E): QUALIFIER REQUIRED
             * through 0800500A, and the head's catcher 0800D6A7 reads to the end of the
             * statement and reads the body (08009CFC), so the rest of the line, ENDFOR
             * too, is gone (instruction trace of "FOR a IN 1:3 DO b ENDFOR" in a record
             * at module level; probe dcl/K4P106). A component met only in a range gets
             * the same: "FOR i IN a:3 DO" and "FOR i IN 1:b DO" give the message for the
             * range's component, and the ENDFOR on the next line closes the loop with no
             * message (probe dcl/K4P284, equal on G and F). The first component read is
             * the one named, as in the other walked expressions (qualifiers_said). */
            qualifiers_said(p);
            skip_statement(p);
            p->failed = 0;
        }
    }
    int left = 0; /* the FOR was left at a second group word (below) */
    p->loops++; /* the body and the EXIT groups */
    add(p, n, parse_statements(p));
    for (;;)
    { /* either order: D-60 */
        const planc_token *gt = tk(p);
        uint32_t which = is_kw(p, PLANC_KW_EXITFOR)     ? NF_EXITFOR
                         : is_kw(p, PLANC_KW_EXITWHILE) ? NF_EXITWHILE
                                                        : 0;
        fe_node *group;
        uint32_t k;
        int twice = 0;
        if (!which)
        {
            break;
        }
        for (k = 0; k < n->nkids; k++)
        {
            if (n->kids[k] && (n->kids[k]->flags & which))
            {
                twice = 1;
            }
        }
        if (twice)
        {
            /* PLANC-500 G, the FOR reader 08009B27: a second group of the same word (flag
             * b.20 for EXITFOR, b.24 for EXITWHILE, 08009B96 and 08009BCC) gives ALREADY
             * PRESENT WITHIN THE LOOP through 0800500A with code 0 (08009BA7, 08009BDD) and
             * the FOR is left at once, the group word read (0800C652). In a routine body
             * the body's catcher skips from behind it to the end of the statement and the
             * list goes on: the ENDFOR later is a stray closer (probes dcl/K4P154-K4P157,
             * K4P160). In a list inside a construct the list ends at the group word and the
             * construct's end check meets it (K4P159: EXPECTS "ENDIF" ILLEGAL SYNTAX
             * "EXITFOR", then the body's ILLEGAL SYNTAX "EXITFOR"). Elsewhere (the outer
             * level of a module, a record) not measured. PLANC-100 F gives the same messages
             * for all seven probes (tests/oracle100-fe). */
            planc_diag_id id =
                which == NF_EXITFOR ? PLANC_D_EXITFOR_PRESENT : PLANC_D_EXITWHILE_PRESENT;
            if (p->list_nest == 0 && (!p->out_type || p->shadow.record))
            {
                fe_refuse(p->res, gt,
                          "a second EXITFOR or EXITWHILE group in a FOR outside a routine "
                          "body or inside a record: not measured");
                p->failed = 1;
                left = 1;
                break;
            }
            error_text(p, gt, id, planc_message_text(id));
            if (p->list_nest == 0)
            {
                next(p);
                if (catcher_skip(p, 1))
                {
                    fe_refuse(p->res, gt,
                              "a malformed token behind a second EXITFOR or EXITWHILE group: "
                              "not measured");
                    p->failed = 1;
                }
            }
            left = 1;
            break;
        }
        next(p);
        group = parse_statements(p);
        group->flags |= which;
        add(p, n, group);
    }
    p->loops--;
    if (left)
    {
        return n;
    }
    if (go_lost_end(p, "ENDFOR"))
    {
        return n;
    }
    expect_end(p, PLANC_KW_ENDFOR, "ENDFOR");
    return n;
}

static fe_node *parse_do_statement(parser *p)
{
    fe_node *n;
    n = node(p, N_DO);
    next(p);
    p->loops++; /* the body and the EXITWHILE group (GEN17) */
    add(p, n, parse_statements(p));
    if (accept_kw(p, PLANC_KW_EXITWHILE))
    {
        add(p, n, parse_statements(p));
    }
    p->loops--;
    if (go_lost_end(p, "ENDDO"))
    {
        return n;
    }
    expect_end(p, PLANC_KW_ENDDO, "ENDDO");
    return n;
}

static fe_node *parse_while_statement(parser *p, const planc_token *t)
{
    fe_node *n;
    if (!p->loops)
    {
        /* WHILE in no DO and no FOR body. WHILE is kind 25H, which the order check sends to
         * the closing words (08004F42): allowed in parse state 4 only. In state 3 (no
         * statement of the body yet) it is refused, MISPLACED STATEMENT "WHILE", and the
         * rest of the line goes (probe tests/oracle/dcl MS03 on PLANC-500 G, "WHILE a < 3
         * DO" as the head of a loop; BUGS.md B8 row 14). Where the check lets it through or
         * does not run (a list inside a construct), the WHILE handler 08009D1F finds no loop
         * open and gives WHILE NOT INSIDE LOOP (08009D2D-08009D3A); what the catcher of a
         * routine body or of an inner list then skips is not measured: refused by name. */
        if (order_verdict(p, t) == 1)
        {
            error_named(p, t, PLANC_D_MISPLACED);
        }
        else
        {
            fe_refuse(p->res, t,
                      "WHILE with no loop open where the order check allows it or does not run "
                      "(the recovery after WHILE NOT INSIDE LOOP is not measured, plan K3)");
        }
        skip_statement(p);
        p->failed = 0;
        return NULL;
    }
    n = node(p, N_WHILE);
    next(p);
    add(p, n, parse_expr(p, 1));
    if (n->nkids)
    {
        check_condition(p, n->kids[0]);
    }
    return n;
}

/* One of the six error names ON takes (symbol kind 2EH). */
static int is_error_name(int sub)
{
    return sub == (int)PLANC_KW_ROUTINEERROR || sub == (int)PLANC_KW_ASSERTFALSE ||
           sub == (int)PLANC_KW_OVERFLOW || sub == (int)PLANC_KW_RANGEERROR ||
           sub == (int)PLANC_KW_POINTERERROR || sub == (int)PLANC_KW_STACKERROR;
}

static fe_node *parse_on_statement(parser *p)
{
    fe_node *n;
    /* Every condition word is taken here without a message; which of them a
             * handler can be made for is decided in the lowering. Facts that must not be
             * "repaired" there or here (docs/measurements/nd500-traps-2026-10-11.md):
             * a PLANC-500 program linked the usual way has no trap enabled, so the body
             * of ON OVERFLOW is dead code in the real program too, integers wrap and
             * x/0 is the largest value with the sign of x. Not measured and refused by
             * the lowering: ON with more than one condition, and RANGEERROR,
             * POINTERERROR, STACKERROR (docs/measurements/backend-2026-10-11.md 5).
             * What the real compiler says about a word that is none of the six
             * (NF_ON_OTHER) is not measured. */
    n = node(p, N_ON);
    next(p);
    while (tk(p)->kind == PLANC_TOK_KEYWORD && !is_kw(p, PLANC_KW_DO))
    {
        switch ((planc_keyword)tk(p)->sub)
        {
        case PLANC_KW_ROUTINEERROR:
            n->flags |= NF_ON_ROUTINEERROR;
            break;
        case PLANC_KW_ASSERTFALSE:
            n->flags |= NF_ON_ASSERTFALSE;
            break;
        case PLANC_KW_OVERFLOW:
            n->flags |= NF_ON_OVERFLOW;
            break;
        case PLANC_KW_RANGEERROR:
            n->flags |= NF_ON_RANGEERROR;
            break;
        case PLANC_KW_POINTERERROR:
            n->flags |= NF_ON_POINTERERROR;
            break;
        case PLANC_KW_STACKERROR:
            n->flags |= NF_ON_STACKERROR;
            break;
        default:
            n->flags |= NF_ON_OTHER;
            break;
        }
        n->ivalue++;
        next(p);
        /* After each condition the real ON (`0800A060`, loop `0800A0A3`-`0800A0F0`) calls
         * `0800C786`: a "," not followed by the end of the statement means one more
         * condition; anything else is put back and DO is expected there (`0800C67E`).
         * So two conditions with no comma between ("ON OVERFLOW ROUTINEERROR DO") give
         * EXPECTS "DO" ILLEGAL SYNTAX "ROUTINEERR" (probe QF15). */
        if (!is_punct(p, ',') || peek1(p)->kind == PLANC_TOK_EOS)
        {
            break;
        }
        next(p);
    }
    if (!is_kw(p, PLANC_KW_DO) && tk(p)->kind == PLANC_TOK_KEYWORD && is_error_name(tk(p)->sub))
    {
        /* Probe QF15, "ON OVERFLOW ROUTINEERROR DO": PLANC-500 G gives EXPECTS "DO"
         * ILLEGAL SYNTAX "ROUTINEERR", then EXPECTS "ENDON" ILLEGAL SYNTAX "ROUTINEERR"
         * (the handler's list ends at once on the error name and ENDON is expected,
         * `0800A135`-`0800A142`), then the list around gives ILLEGAL SYNTAX
         * "ROUTINEERR" (its table `08009344` sends kind 2EH to `08004848`) and later
         * ILLEGAL SYNTAX "ENDON" for the ENDON that is left. Measured only for an
         * error name where DO should be. */
        expect_kw(p, PLANC_KW_DO);
        p->failed = 0;
        error_expects(p, "ENDON");
        p->failed = 0;
        return n;
    }
    expect_kw(p, PLANC_KW_DO);
    add(p, n, parse_statements(p));
    if (go_lost_end(p, "ENDON"))
    {
        return n;
    }
    expect_end(p, PLANC_KW_ENDON, "ENDON");
    return n;
}

static fe_node *parse_go_statement(parser *p, const planc_token *t)
{
    fe_node *n;
    /* The label must have been declared with LABEL before: "GO lab" without it
             * is ILLEGAL SYNTAX "LAB" and ILLEGAL DATA TYPE "GO", and every statement
             * list around the GO reads it again (go_pair; probes GOP01-GOP10, DCL16). */
    n = node(p, N_GO);
    next(p);
    if (tk(p)->kind == PLANC_TOK_IDENT && lookup(p, tk(p)->text) &&
        lookup(p, tk(p)->text)->kind == SY_LABEL)
    {
        n->sym = lookup(p, tk(p)->text);
        next(p);
    }
    else if (tk(p)->kind == PLANC_TOK_IDENT && !lookup(p, tk(p)->text))
    {
        p->go_lost = t;
        p->go_label = tk(p);
        go_pair(p);
        p->failed = 1;
    }
    else
    {
        error_syntax(p);
    }
    return n;
}

static fe_node *parse_assert_statement(parser *p)
{
    fe_node *n;
    n = node(p, N_ASSERT);
    next(p);
    add(p, n, parse_expr(p, 1));
    if (n->nkids)
    {
        check_condition(p, n->kids[0]);
    }
    return n;
}

static fe_node *parse_return_statement(parser *p, const planc_token *t)
{
    fe_node *n;
    size_t j = p->i + 1;
    n = node(p, N_RETURN);
    while (p->t[j].kind == PLANC_TOK_EOS)
    {
        j++; /* the line end and ";" between the RETURN and the next word */
    }
    /* in a routine with an out-value: probe TYP09, routine q6 */
    if (class_of(p->out_type) != C_UNKNOWN && class_of(p->out_type) != C_VOID)
    {
        error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
    }
    else if (p->body_lost && p->t[j].kind == PLANC_TOK_KEYWORD &&
             p->t[j].sub == PLANC_KW_ENDROUTINE)
    {
        /* In a body read on after a routine refused inside a record (routine_body_and_end)
         * G's RETURN entry 08008E7C is 0: the routine declaration around set it only for its
         * own body (080074B3) and put back the module's 0 (0800756F). The expression reader
         * takes the RETURN word as that entry (0800E782) and sets 08008E88 (0800E789); the
         * entry read through 0 is G's zero data (08003A46 moves R to 08000000), and the next
         * word, the ENDROUTINE, is no operand: MISPLACED STATEMENT with no word (0800FBE2,
         * 0800FC06 to 0800500A), on the RETURN's line. The ENDROUTINE is still read by the
         * list (traced on dcl/K4P377 line 13; G and F the same). A RETURN followed by
         * anything else here is not measured (the end of the body refuses it by name). */
        error_text(p, t, PLANC_D_MISPLACED, planc_message_head_str(PLANC_D_MISPLACED));
        /* the expression reader's message, not the order check's: the order check lets
         * RETURN through (0800D33C), so the order shadow does not count it (shadow_end) */
        p->expr_misplaced = p->res->ndiags;
        p->lost_return = j + 1;
    }
    next(p);
    return n;
}

/* A label placed: "name :". Returns NULL when t is no label.
 *
 * PLANC-500 G, the expression statement 0800D33C (where the statement table sends kind 04,
 * through 080046D2 in a body and 0800D33C in the lists inside a construct): it reads the first
 * symbol (0800BF1A); when that is of kind 4 (0800D376) and its entry has class D, LABEL
 * (bits 1CH-1FH of +4, 0800D37C), the statement is the placing of that label, whatever
 * follows:
 *   - 0800C67E expects kind 33H, ":" (0800D385). Any other symbol gives EXPECTS ":" ILLEGAL
 *     SYNTAX "<symbol>" and is put back (its catcher 0800C732 puts the symbol back, 0800C618,
 *     and returns normally), so the symbol starts the next statement;
 *   - bits 1AH-1DH of the entry's word +24 not 0 (0800D39B): the label stands somewhere
 *     already; IDENTIFIER ALREADY SPECIFIED/DECLARED "<label>" (descriptor 0800A418, raised
 *     through 0800500A with code 0), and the statement's catcher 0800D344 ends the statement
 *     normally for code 0 (no skip);
 *   - else the label is defined for the code (GENLDEF 0801A0F9) and the field set to 0EH
 *     (0800D3D2-0800D3D6); the statement ends (0800D3DB).
 * The statement behind the ":" is not part of it: the list reads it as the next statement
 * (08004A24, then the table 080048B7), also on the same line.
 * Probes dcl/K4P231-K4P245 (equal on PLANC-100 F, tests/oracle100-fe). */
static fe_node *parse_label_statement(parser *p, const planc_token *t)
{
    fe_node *n;
    fe_sym *y;
    if (t->kind != PLANC_TOK_IDENT)
    {
        return NULL;
    }
    y = lookup(p, t->text);
    if (!y || y->kind != SY_LABEL)
    {
        return NULL;
    }
    if (y->type && y->type->access != 0)
    {
        /* LABEL READ (or WRITE) placed: neither PLANC-500 G nor PLANC-100 F prints a summary
         * line (probe dcl/K4P244; real-compiler-faults.md); what they do is not read */
        fe_refuse(p->res, t,
                  "a LABEL READ or WRITE placed in front of a statement (no real compiler "
                  "finishes on it): not read");
        p->failed = 1;
        return node(p, N_EXPR);
    }
    n = node(p, N_LABELLED);
    n->sym = y;
    next(p);
    if (tk(p)->kind == PLANC_TOK_OP && tk(p)->sub == PLANC_OP_COLON)
    {
        next(p);
    }
    else
    {
        error_expects(p, ":"); /* 0800C67E kind 33H: the symbol stays */
    }
    if (y->label_placed)
    {
        /* 0800D3A4-0800D3B1; code 0, so the statement ends with no skip: not p->failed */
        char buf[160];
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 100, tok_name(t), NULL);
        diag_at(p, t, PLANC_SEV_ERROR, PLANC_D_ALREADY_DECLARED, buf);
        n->sym = NULL; /* GENLDEF is not reached: no second place to jump to */
        return n;
    }
    y->label_placed = 1;
    y->label_unplaced = 0; /* routine_undeclared_names */
    return n;
}

/* A name or a constant: what PLANC-500 G surely reads as the one operand behind a ","
 * of a statement (parse_expression_statement, probe exp/QE15). */
static int store_source_is_one_operand(const fe_node *e)
{
    return e->kind == N_NAME || e->kind == N_INT || e->kind == N_REAL || e->kind == N_CHAR ||
           e->kind == N_STRING || e->kind == N_BOOL;
}

/* A statement that is an expression, a store, a call, or a value with RETURN or ERRETURN. */
static fe_node *parse_expression_statement(parser *p)
{
    fe_node *n;
    n = node(p, N_EXPR);
    add(p, n, parse_expr(p, 1));
    if (tk(p)->kind == PLANC_TOK_ERROR && p->res->opt.target_machine == 100)
    {
        /* PLANC-100 F (read in PLANC-100-F00.PROG):
         * - the scanner's error exit (04b6) has dropped the rest of the bad line and its line
         *   end (13a4, 13a5, 152f zeroed); every scanner error, INVALID and AMBIGUOUS COMMAND
         *   too, is raised with code 0 (1599 ends at 15a7-15a8);
         * - the error leaves the expression reader 6250 (called from the expression statement
         *   through 5bfa) by its catcher 6254: from the kind of the word read last (B-160) it
         *   reads words (514b) until one of kind 18H to 2FH (6257-6266), puts that one back
         *   (54af at 6267), clears the word at 250d (8982 at 6269) and passes the error on with
         *   its code (626c-626d). The same skip as PLANC-500 G's 0800E41E;
         * - the expression statement's catcher (5b76) passes a non-zero code up (5b79, 5b7e) and
         *   for code 0 clears the code state (5b7a, 89e6) and returns NORMALLY (5b7c, ee5a),
         *   before the store tests that give EXPRESSION DOES NOT STORE A VALUE (5bc0 on);
         * - the list's statement tail (1cd7-1cdc) reads words while they are of kind 2FH and
         *   puts back the first other one: the next statement.
         * Since the line end of the bad line is gone, the skip takes the whole next line
         * with no message (probes tests/oracle100-fe QP45, QP50-QP52: "aa =: aa" there gives
         * nothing, "dd =: dd" on the line after it ILLEGAL SYNTAX "DD"; FSC01, FSC03-FSC06,
         * FSC09 have a good statement there). Code of a malformed token met while 6254 skips
         * (its read's error exit 625f) not followed. */
        expression_catcher_skip(p);
        p->failed = 0;
        return n;
    }
    if (tk(p)->kind == PLANC_TOK_ERROR)
    {
        /* The expression stopped at a malformed token (its message is the lexer's). In
         * PLANC-500 G the expression's catcher (nd500/planc-500-g00.asm 0800E41E) skips from
         * it to a symbol of kind 18H to 2FH and leaves that; a malformed token met while it
         * skips raises a new error out of it (the symbol reader's ifkret at 0800E435). Either
         * way the statement's catcher (0800D344) ends the statement normally for error code
         * 0 (0800D34A-0800D355): the statement list does not skip. Probe LEX106: "1 =: a %% 2"
         * then "1 =: b && 3" then ENDROUTINE - two messages, and the ENDROUTINE ends the
         * routine. PLANC-100 F is the case above. */
        expression_catcher_skip(p);
        p->failed = 0;
        return n;
    }
    if (!p->failed && n->nkids && is_punct(p, ',') && n->kids[0] && n->kids[0]->kind == N_CALL &&
        n->kids[0]->sym && n->kids[0]->sym->std && strcmp(n->kids[0]->sym->key, "INISTACK") == 0)
    {
        /* "INISTACK stack, stack" is not a list of values: ILLEGAL SYNTAX "," (probes STM05,
         * STM09; the list of a plain value is the case below) */
        error_syntax(p);
    }
    else if (!p->failed && n->nkids && is_punct(p, ','))
    {
        /* "a , b" as a statement is a list of values: one warning for the whole of it
         * and no error (probes LEX44, DCL57). What code the real compiler makes for it
         * is not measured; the lowering refuses a list that stands as a statement. */
        fe_node *list = node(p, N_LIST);
        list->tok = n->kids[0]->tok;
        add(p, list, n->kids[0]);
        while (!p->failed && is_punct(p, ','))
        {
            const planc_token *comma = tk(p);
            fe_node *item;
            next(p);
            item = parse_expr(p, 1);
            if (!p->failed && item && (item->kind == N_STORE || item->kind == N_CHANGE) &&
                item->nkids && item->kids[0] && store_source_is_one_operand(item->kids[0]))
            {
                /* "5 =: a, 6 =: b" (probe exp/QE15). PLANC-500 G reads the operand after
                 * a "," of a statement as one operand (0800F23D-0800F245: B.B4 0, B.B8 1),
                 * so the "=:" that follows has the comma (operator code 2EH) as its left
                 * operand; the store handler gives ILLEGAL SYNTAX "<operator>" for a left
                 * operand that is an operator call of code 2EH or 2FH (0800F5FE-0800F62F,
                 * descriptor 0800A704, through 0800500A) and its catcher 0800E41E skips to
                 * the end of the statement: that message only, no warning. Built for an
                 * operand that is a name or a constant; a longer one ("a, b + 1 =: c")
                 * has another operator as the store's left operand and is not measured. */
                char buf[40];
                planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 0, ",", NULL);
                error_text(p, comma, PLANC_D_ILLEGAL_SYNTAX, buf);
                while (!is_eos(p))
                {
                    next(p);
                }
                break;
            }
            add(p, list, item);
        }
        n->kids[0] = list;
    }
    if (is_kw(p, PLANC_KW_RETURN))
    { /* expression RETURN / ERRETURN */
        /* the value must fit the out-value of the routine, and a routine without an
         * out-value returns none (T-11; probe TYP09: ILLEGAL DATA TYPE "RETURN") */
        if (!p->failed)
        {
            /* a RETURN with a value that does not fit is still the RETURN of the
             * routine: probe TYP09 has no "requires a RETURN" for q1 to q3 */
            n->kind = N_RETURN;
            if (n->nkids && n->kids[0] &&
                (class_of(p->out_type) == C_VOID || value_fits(p->lay, n->kids[0], p->out_type, 0)))
            {
                error_named(p, tk(p), PLANC_D_ILLEGAL_DATA_TYPE);
            }
        }
        next(p);
    }
    else if (is_kw(p, PLANC_KW_ERRETURN))
    {
        /* the error code is an integer (T-12; probe TYP09: ILLEGAL DATA TYPE "ERRETURN"
         * for a BOOLEAN and for an enumeration) */
        if (!p->failed)
        {
            n->kind = N_ERRETURN;
            if (n->nkids && n->kids[0] && n->kids[0]->kind != N_NIL &&
                class_of(n->kids[0]->type) != C_UNKNOWN && class_of(n->kids[0]->type) != C_INT)
            {
                error_named(p, tk(p), PLANC_D_ILLEGAL_DATA_TYPE);
            }
        }
        next(p);
    }
    else if (!p->failed && n->nkids)
    {
        /* A statement that is only a value. Measured: "a" alone, "1" before a bad
         * operator, "n + 5" (probes LEX09, LEX23, LEX44, DCL25). A store, a call and
         * "++ a" are not warned about (probes EXP06, DCL28; R-064 for calls).
         * The warning is made here, when the statement is done, so it comes after the
         * errors found inside the statement, as in the real compiler (probe MAC11);
         * order_diagnostics in support.c relies on that order and never moves a
         * message of the parser in front of an earlier one. A type word - INTEGER, or a
         * TYPE name - at the start of such a statement gets no warning: "INTEGER :
         * late := 2" and "mychar : x" behind the first statement are ILLEGAL SYNTAX ":"
         * alone (probes DCL20, DCL26, DCL27; BUGS.md B2). An array value read from a type
         * word (type_value_operand) is a value and gets it: "INTEGER ARRAY" and "INTEGER
         * ARRAY t" (probes FIB19, FIB20, FB19, FB20). */
        fe_node *e = n->kids[0];
        int stores = e->kind == N_STORE || e->kind == N_CHANGE || e->kind == N_CALL ||
                     e->kind == N_ERROR || (e->kind == N_TYPE && !e->ivalue) ||
                     (e->kind == N_NAME && e->sym && e->sym->kind == SY_TYPE) ||
                     (e->kind == N_UNARY && e->op != PLANC_OP_MINUS);
        if (operator_word_call(e))
        {
            stores = 0;
        }
        else if (e->kind == N_CALL && e->sym && e->sym->std)
        {
            int v = std_call_statement_value(p, e);
            if (v < 0)
            {
                return n;
            }
            if (v == 1)
            {
                stores = 0;
            }
        }
        if (!stores)
        {
            diag_no_store(p, &p->t[n->tok]);
        }
    }
    return n;
}

static fe_node *parse_statement(parser *p)
{
    const planc_token *t = tk(p);
    fe_node *n;
    int klass;
    int kind;
    fe_route r;

    if (t->kind == PLANC_TOK_DIRECTIVE && t->sub == PLANC_CMD_ASM)
    {
        return parse_asm(p);
    }

    /* Every statement is picked by the statement table on the symbol kind of its first word
     * (stmt.c, fe_statement_route; shadow_kind). Both tables of PLANC-500 G - the module level
     * and routine body (08009344) and the lists inside IF, CASE, FOR, DO, ON (080094E4) - send
     * kinds 17H, 1CH, 1FH, 20H, 25H, 26H, 27H, 28H, 56H, 57H to stubs that call the same
     * readers (08004746/080048F6 to 080047BD/0800496D, 08004994, 080049A5, read in the listing
     * and in the table words of nd500/planc-500-g00.dom), so this holds for both lists. */
    kind = shadow_kind(p, t, &klass);
    r = fe_statement_route(kind);
    if (r.route == FE_ROUTE_TARGET)
    {
        switch (r.target)
        {
        case 0x08009D5C: /* USING, kind 56 */
            return parse_using(p);
        case 0x08009F28: /* ENDUSING, kind 57 */
            /* an ENDUSING that ends no USING: a warning, and nothing else (probe USE04) */
            diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_USING_NESTING,
                    planc_message_text(PLANC_D_USING_NESTING));
            next(p);
            return NULL;
        case 0x0800960E: /* IF, S-010: IF e THEN .. {ELSIF e THEN ..} [ELSE ..] ENDIF */
            return parse_if_statement(p);
        case 0x08009752: /* CASE, S-014..S-020 */
            return parse_case_statement(p, t);
        case 0x08009B27: /* FOR, S-023..S-035: FOR x IN [REVERSE] list DO */
            return parse_for_statement(p, t);
        case 0x08009C66: /* DO, S-021 */
            return parse_do_statement(p);
        case 0x08009D1F: /* WHILE, S-036 */
            return parse_while_statement(p, t);
        case 0x0800A060: /* ON, S-043: ON cond {, cond} DO .. ENDON */
            return parse_on_statement(p);
        case 0x08009FCA: /* GO, S-007 */
            return parse_go_statement(p, t);
        case 0x0800A029: /* ASSERT, S-041 */
            return parse_assert_statement(p);
        default:
            /* 08007B95 (INISTACK, kind 11): read as a call by the expression statement
             * below; the reader 08007B95 itself is not read. The other targets (TYPE,
             * CONSTANT, IMPORT, EXPORT, MODULE, ENDMODULE, 0801C462) are taken by the
             * statement lists before a statement is read. */
            break;
        }
    }
    if (r.route == FE_ROUTE_EXPRESSION && kind == FE_KIND_VALUE && t->kind == PLANC_TOK_KEYWORD)
    {
        /* kind 04 keywords that the expression statement (080046D2 to 0800D33C) reads as
         * values of their own: RETURN and ERRETURN with no value */
        switch ((planc_keyword)t->sub)
        {
        case PLANC_KW_RETURN: /* S-055: RETURN with no value */
            return parse_return_statement(p, t);
        case PLANC_KW_ERRETURN:
            /* ERRETURN with no value in a routine with an out-value: ILLEGAL DATA TYPE
             * "ERRETURN", and it does not end the routine - the warning ROUTINE WITH AN
             * OUT-VALUE REQUIRES A RETURN follows at ENDROUTINE (probe RRQ2, t9, both real
             * compilers). Without an out-value nothing was measured: it goes on below. */
            if (class_of(p->out_type) != C_UNKNOWN && class_of(p->out_type) != C_VOID)
            {
                n = node(p, N_EXPR); /* no value: ends_routine gives 0 */
                error_named(p, t, PLANC_D_ILLEGAL_DATA_TYPE);
                next(p);
                return n;
            }
            break;
        default:
            break;
        }
    }
    n = parse_label_statement(p, t);
    if (n)
    {
        return n;
    }
    /* An unknown name (kind 01) followed by ':' is taken by the statement lists before this
     * point: in parse state 4 the operand-start table refuses it (expression_refuses_first_word;
     * probes DCL16, dcl/K4P130 to K4P133), in state 3 it goes to the declaration
     * (stmt_list_statement). The test by spelling that stood here was reached by no probe
     * of tests/oracle, tests/oracle100-fe, tests/tutorial or tests/corpus once the table
     * decided (checked 2026-12-12). */
    return parse_expression_statement(p);
}

/* Local declarations come first; after the first executable statement a type word is no
 * longer the start of a declaration (probe DCL20). Nested routines are declarations. */
/*
 * INISTACK INVOCATION MISSING (BUGS.md A6, closed 2026-10-12;
 * docs/measurements/frontend-2026-10-12.md section 3). In the body of a MAIN PROGRAM
 * every statement that is met before the INISTACK statement gets this error, on its own
 * line, and so does the ENDROUTINE when no INISTACK came at all:
 *   "7 =: n / INISTACK stack / 8 =: n"         one message, on the store       INI01
 *   a call, then INISTACK                      one message, on the call        INI09
 *   a local, three stores, ENDROUTINE          four messages: the stores and
 *                                              the ENDROUTINE                  INI02
 *   no statement at all                        one, on the ENDROUTINE          INI03
 * Declarations do not count (INI02, INI05), INISTACK in a routine that is not the main
 * program is taken (INI04) and so is a second INISTACK (INI08).
 * When the ENDROUTINE is reached without INISTACK the real compiler also says MISPLACED
 * STATEMENT "ENDMODULE" at the end of the module and then never prints its summary line
 * (INI02, INI03, INI06, ch01/T0104). Ours gives that message (module_broken) and ends.
 * Not measured: PLANC-100. An INISTACK inside an IF is not "the INISTACK statement": the
 * IF gets the message (INI07) - what the real compiler says after it is BUGS.md B2.
 * Believed before: "twice, on the line of PROGRAM and on the line of the first
 * statement" - a misreading of T0104, whose two lines are the statement and the
 * ENDROUTINE.
 */
/* INISTACK with an array that is declared in a routine (M-013): the real compiler says
 * INVALID ARRAY FOR INISTACK INVOCATION "name" at the statement - PLANC-100 F (probe EN2 of
 * tests/oracle100) and PLANC-500 G (the same source, run on it) alike. Only this case is
 * measured; the other ways an array can be invalid are not (BUGS.md B2). */
static void check_inistack(parser *p, const fe_node *st)
{
    const fe_node *call = st && st->kind == N_EXPR && st->nkids ? st->kids[0] : NULL;
    if (call && call->kind == N_STORE && call->nkids)
    {
        call = call->kids[0]; /* "inistack(n) =: n": the call is the value that is stored */
    }

    if (!call || call->kind != N_CALL || !call->sym || !call->sym->std ||
        strcmp(call->sym->key, "INISTACK") != 0 || call->nkids != 1)
    {
        return;
    }
    (void)inistack_array_error(p, call->kids[0]);
}

static int inistack_array_error(parser *p, const fe_node *arg)
{
    scope *s;

    if (!arg || arg->kind != N_NAME || !arg->sym)
    {
        return 0;
    }
    if (arg->sym->kind == SY_VAR && arg->sym->type &&
        (class_of(arg->sym->type) == C_INT || class_of(arg->sym->type) == C_BOOL ||
         class_of(arg->sym->type) == C_ENUM || class_of(arg->sym->type) == C_REAL))
    {
        /* a single data-element, global or not, with or without brackets round it: the
         * same message (probes STM01, STM11, STM12, STL16, STI04, STI09) */
        error_named(p, &p->t[arg->tok], PLANC_D_INISTACK_ARRAY);
        return 1;
    }
    for (s = p->sc; s && s->kind != SC_MODULE; s = s->up)
    {
        if (find_in(s->syms, arg->sym->name) == arg->sym)
        { /* not the module scope: a local */
            error_named(p, &p->t[arg->tok], PLANC_D_INISTACK_ARRAY);
            return 1;
        }
    }
    return 0;
}

/* The symbol kind of the real compiler for a statement word (IF to ON/ENDON and THEN), or -1
 * when the keyword is none of those. */
static int shadow_statement_word(const planc_token *t)
{
    switch ((planc_keyword)t->sub)
    {
    case PLANC_KW_IF:
        return 0x17;
    case PLANC_KW_ELSIF:
        return 0x19;
    case PLANC_KW_ELSE:
        return 0x1A;
    case PLANC_KW_ENDIF:
        return 0x1B;
    case PLANC_KW_CASE:
        return 0x1C;
    case PLANC_KW_INCASE:
        return 0x1D;
    case PLANC_KW_ENDCASE:
        return 0x1E;
    case PLANC_KW_FOR:
        return 0x1F;
    case PLANC_KW_DO:
        return 0x20;
    case PLANC_KW_EXITFOR:
        return 0x21;
    case PLANC_KW_EXITWHILE:
        return 0x22;
    case PLANC_KW_ENDFOR:
        return 0x23;
    case PLANC_KW_ENDDO:
        return 0x24;
    case PLANC_KW_WHILE:
        return 0x25;
    case PLANC_KW_GO:
        return 0x26;
    case PLANC_KW_ASSERT:
        return 0x27;
    case PLANC_KW_ON:
        return 0x28;
    case PLANC_KW_ENDON:
        return 0x29;
    case PLANC_KW_THEN:
        return 0x18;
    default:
        return -1;
    }
}

/* The symbol kind of the real compiler for a declaration, type or value word, or -1 when the
 * keyword is none of those. klass is set for the words that have a class. */
static int shadow_declaration_word(const planc_token *t, int *klass)
{
    switch ((planc_keyword)t->sub)
    {
    case PLANC_KW_MODULE:
        return FE_KIND_MODULE;
    case PLANC_KW_ENDMODULE:
        return FE_KIND_ENDMODULE;
    case PLANC_KW_ENDROUTINE:
        return FE_KIND_ENDROUTINE;
    case PLANC_KW_IMPORT:
        return FE_KIND_IMPORT;
    case PLANC_KW_EXPORT:
        return FE_KIND_EXPORT;
    case PLANC_KW_TYPE:
        return FE_KIND_TYPE;
    case PLANC_KW_CONSTANT:
        return FE_KIND_CONSTANT;
    case PLANC_KW_PROGRAM:
        /* the predeclared type PROGRAM: kind 03, class B (its entry in
         * nd500/planc-500-g00.dom, kind word 0xB0001903 at 08013EE4) */
        *klass = FE_CLASS_ROUTINE;
        return FE_KIND_TYPE_NAME;
    case PLANC_KW_ROUTINE:
        /* the keyword ROUTINE: kind 12, class 0 (its entry in nd500/planc-500-g00.dom, kind
         * word 0x00001912 at 08014204); shadow_begin also runs the check the routine start
         * makes with kind 03, class B */
        return FE_KIND_ROUTINE;
    case PLANC_KW_LABEL:
        *klass = FE_CLASS_LABEL;
        return FE_KIND_TYPE_NAME;
    case PLANC_KW_BITS:
    case PLANC_KW_BOOLEAN:
    case PLANC_KW_BYTE:
    case PLANC_KW_BYTES:
    case PLANC_KW_INTEGER:
    case PLANC_KW_INTEGER1:
    case PLANC_KW_INTEGER2:
    case PLANC_KW_INTEGER4:
    case PLANC_KW_REAL:
    case PLANC_KW_REAL8:
    case PLANC_KW_VOID:
    case PLANC_KW_ENUMERATION:
        return FE_KIND_TYPE_NAME;
    case PLANC_KW_TRUE:
    case PLANC_KW_FALSE:
    case PLANC_KW_NIL:
        return 0x02;
    case PLANC_KW_RETURN:
    case PLANC_KW_ERRETURN:
    case PLANC_KW_ASSERTFALSE:
    case PLANC_KW_ERRCODE:
        return FE_KIND_VALUE;
    /* the type words, kind word of the entry in nd500/planc-500-g00.dom: POINTER 0x00001905
     * at 08013F48, ARRAY 0x00001906 at 08013F7A, SET 0xC0001907 at 08013FAC, PACK and PACKED
     * 0x0000190A at 080140A6 and 080140D8, READ 0x0000190B at 0801410A, WRITE 0x0000190C at
     * 0801413C, RECORD 0x0000190F at 0801416E. The statement table sends 05 to 0C to ILLEGAL
     * SYNTAX (08004848) in every parse state (probes dcl/K4P62-K4P64, K4P68, K4P69) and the
     * table of the lists inside a construct ends the list there (K4P67, K4P71). */
    case PLANC_KW_POINTER:
        return 0x05;
    case PLANC_KW_ARRAY:
        return 0x06;
    case PLANC_KW_SET:
        return 0x07;
    case PLANC_KW_RANGE:
        return 0x08;
    case PLANC_KW_PRECISION:
        return 0x09;
    case PLANC_KW_PACKED:
        return 0x0A;
    case PLANC_KW_READ:
        return 0x0B;
    case PLANC_KW_WRITE:
        return 0x0C;
    case PLANC_KW_RECORD:
        return 0x0F;
    case PLANC_KW_ENDRECORD:
        /* 0x0000192C at 0801477A: the statement table returns at it (stmt.c, FE_ROUTE_RETURN)
         * and the order check says MISPLACED STATEMENT outside a record (probes dcl/K4P65,
         * K4P66, K4P70) */
        return FE_KIND_ENDRECORD;
    case PLANC_KW_ALIAS:
        return 0x52;
    case PLANC_KW_REVERSE:
        return 0x53;
    case PLANC_KW_ROUTINEERROR:
    case PLANC_KW_OVERFLOW:
    case PLANC_KW_RANGEERROR:
    case PLANC_KW_POINTERERROR:
    case PLANC_KW_STACKERROR:
        return 0x2E;
    default:
        return -1;
    }
}

/*
 * THE REAL ORDER CHECK (plan K3)
 *
 * The check runs at every module-level and routine-body statement and keeps the parse state of
 * the real compiler (p->shadow, read as "the order state"; the name is from step a). A decision
 * of the parser that the real check makes is taken from its verdict (p->shadow_refused,
 * order_verdict): the stray closing word of a body, the word that ends a routine body, LABEL
 * and the catch-all at the outer level of a module, WHILE with no loop open. With opt.order_shadow the verdict is also compared with
 * the parser's own MISPLACED STATEMENT and a difference is reported (planc --order-shadow).
 *
 * shadow_kind says what symbol kind of the real compiler the first word of a statement is
 * (docs/measurements/frontend-map-2026-10-15.md part 1 section 0), shadow_begin runs
 * fe_order_check on it and notes what it said, shadow_end - when the statement is over -
 * compares that with whether the parser reported MISPLACED STATEMENT at the same word, and
 * says so where they differ (only with opt.order_shadow).
 * LIMIT: the shadow state is moved on by its own check only; a recovery after an error
 * (the real catchers skip statements the parser handles otherwise) makes the later
 * statements of that source disagree for that reason alone.
 */
static int shadow_kind(parser *p, const planc_token *t, int *klass)
{
    *klass = 0;
    switch (t->kind)
    {
    case PLANC_TOK_INT:
    case PLANC_TOK_REAL:
    case PLANC_TOK_CHAR:
        return 0x02;
    case PLANC_TOK_STRING:
        return 0x3C;
    case PLANC_TOK_PUNCT:
        switch (t->sub)
        { /* frontend-map part 1 section 0: 2F-35 */
        case '@':
            return FE_KIND_VALUE; /* kind 04, class 2 */
        case '(':
            return 0x30;
        case ')':
            return 0x31;
        case '?':
            return 0x32;
        case ',':
            return 0x34;
        case '.':
            return 0x35;
        default:
            return 0x31;
        }
    case PLANC_TOK_OP:
        if (fe_operator_kind(t->sub) != 0 && t->sub != PLANC_OP_UNKNOWN)
        {
            /* the kind of the operator's first entry (stmt.c, fe_operator_kind): "+", "-", "*",
             * "/", "**", "><", ">", "<", ">=", "<=" kind 4 (probe dcl/K4P33: "*" is a
             * MISPLACED STATEMENT in the declarations), "=:" 39, ":=:" 3A, ":=" 38, "=" 3B */
            return fe_operator_kind(t->sub);
        }
        if (t->sub == PLANC_OP_PLUS || t->sub == PLANC_OP_MINUS)
        {
            return FE_KIND_VALUE;
        }
        if (t->sub == PLANC_OP_PLUSPLUS || t->sub == PLANC_OP_MINUSMINUS)
        {
            return 0x54;
        }
        if (t->sub == PLANC_OP_COLON)
        {
            return 0x33;
        }
        if (t->sub == PLANC_OP_QUESTION)
        {
            return 0x32; /* frontend-map part 1 section 0; probe K4P04 */
        }
        if (t->sub == PLANC_OP_UNKNOWN)
        {
            /* a run that is no operator ("[", "]") gets what an unknown name gets where a
             * statement starts - NOT PREVIOUSLY DECLARED and the unknown declaration - on
             * both compilers (probes dcl/DCL05, DCL06; tests/oracle100-fe FDLV07-FDLV18), so
             * it is kind 01. Read in PLANC-100 F (nd100/PLANC-100-F00.PROG, word addresses
             * of bank 1, traced with nd100x -t on ":= [", ":= ]", ":= qz"): the word reader
             * 514B looks the run up in the operator table (5182 calls 50AA, loop 50C3-50D5);
             * with no entry (5185) it takes the symbol record an unknown name gets (2EE1,
             * 5186-518A) and kind 01 (518C-518D), stored in the word record 1C43 (5244).
             * "[", "]" and "qz" all reach the start value reader with kind 01 and record
             * 2EE1 (3C3B). PLANC-500 G's code was not read. */
            return 0x01;
        }
        return 0x3B;
    case PLANC_TOK_KEYWORD:
    {
        int k = shadow_statement_word(t);
        if (k < 0)
        {
            k = shadow_declaration_word(t, klass);
        }
        if (k < 0)
        {
            /* every keyword of the lexer has its kind above, read from its entry in the .dom;
             * a keyword added to the lexer without one stops here by name */
            fprintf(stderr, "planc: keyword %s has no symbol kind (shadow_kind)\n", t->text);
            abort();
        }
        return k;
    }
    case PLANC_TOK_IDENT:
    {
        const fe_sym *s = lookup(p, t->text);
        if (s == NULL)
        {
            int u = predeclared_kind(p, t);
            return u ? u : 0x01; /* an unknown name: no check */
        }
        if (s->std && strcmp(s->key, "INISTACK") == 0)
        {
            return FE_KIND_INISTACK;
        }
        if (s->kind == SY_TYPE)
        {
            if (s->type && s->type->kind == TY_ROUTINE)
            {
                *klass = FE_CLASS_ROUTINE;
            }
            return FE_KIND_TYPE_NAME;
        }
        if (s->kind == SY_CONST)
        {
            return 0x02;
        }
        return FE_KIND_VALUE;
    }
    case PLANC_TOK_DIRECTIVE:
        if (t->sub == PLANC_CMD_TARGET_MACHINE)
        {
            return 0x02; /* a number: MISPLACED STATEMENT "" (probe pre/QG10) */
        }
        return 0x2F;
    default:
        return 0x2F; /* end of statement, commands: no check */
    }
}

static void shadow_end(parser *p)
{
    const planc_token *t = p->shadow_tok;
    size_t i;
    int parser_refused = 0;
    char text[160];

    if (t == NULL)
    {
        return;
    }
    int inistack_failed = 0;
    int heading_failed = 0;

    p->shadow_tok = NULL;
    /* the INISTACK message at an ENDROUTINE comes out before the statement is begun here:
     * look at every message for that one */
    for (i = p->shadow_kind == FE_KIND_ENDROUTINE ? 0 : p->shadow_ndiags; i < p->res->ndiags; i++)
    {
        if (p->res->diags[i].id == PLANC_D_MISPLACED && p->res->diag_file[i] == t->file &&
            p->res->diags[i].offset == t->offset && i + 1 != p->expr_misplaced)
        {
            parser_refused = 1;        }
        if (p->res->diags[i].id == PLANC_D_MISPLACED && p->orphan_stmt == t)
        {
            parser_refused = 1; /* orphan_heading: the message names the routine */
        }
        if (p->res->diags[i].id == PLANC_D_INISTACK_MISSING && p->res->diag_file[i] == t->file &&
            p->res->diags[i].offset == t->offset)
        {
            inistack_failed = 1;
        }
    }
    /* a routine heading that failed (a taken name, a missing ":") did not enter the routine: the
     * real compiler stays in its state and reads the body as module statements (DCL47, MPG02) */
    if (p->shadow_kind == FE_KIND_TYPE_NAME && p->shadow_class == FE_CLASS_ROUTINE &&
        p->shadow_entered == p->shadow_entered_at)
    {
        heading_failed = 1;
    }
    if (!p->shadow_refused)
    {
        /* the INISTACK test raised an error before the statement was read (04EB6, 04E0A): the
         * state stays; a heading with a name that is taken is not entered (probes DCL47, MS04) */
        if ((p->shadow_inistack && inistack_failed) || heading_failed)
        {
            p->shadow.state = p->shadow_state;
        }
        else if (p->shadow_kind == FE_KIND_ENDROUTINE && p->shadow.depth > 0)
        {
            p->shadow.depth--;
        }
    }
    if (p->res->opt.order_shadow && !p->shadow_refused)
    {
        /* the statement table (stmt.c): a kind it sends to ILLEGAL SYNTAX must get that message at
         * the first word */
        int want = fe_statement_route(p->shadow_kind).route == FE_ROUTE_ILLEGAL_SYNTAX;
        int got = 0;
        for (i = p->shadow_ndiags; i < p->res->ndiags; i++)
        {
            if (p->res->diags[i].id == PLANC_D_ILLEGAL_SYNTAX && p->res->diag_file[i] == t->file &&
                p->res->diags[i].offset == t->offset)
            {
                got = 1;
            }
        }
        if (want && !got)
        { /* the other way round cannot be told: an expression statement
                                   gives ILLEGAL SYNTAX at its first word from the expression */
            snprintf(text, sizeof text,
                     "statement table: the real compiler gives ILLEGAL SYNTAX, the parser does not "
                     "(symbol kind %02X)",
                     p->shadow_kind);
            fe_diag(p->res, PLANC_SEV_WARNING, PLANC_D_ORDER_SHADOW, 0, t, text);
        }
    }
    if (!p->res->opt.order_shadow || parser_refused == p->shadow_refused)
    {
        return;
    }
    snprintf(text, sizeof text,
             "order check: the real compiler %s it, the parser %s it (state %d, symbol kind %02X)",
             p->shadow_refused ? "refuses" : "allows", parser_refused ? "refuses" : "allows",
             p->shadow_state, p->shadow_kind);
    fe_diag(p->res, PLANC_SEV_WARNING, PLANC_D_ORDER_SHADOW, 0, t, text);
}

/* kind < 0: classify the word; otherwise it is the kind (ENDROUTINE is given by parse_routine) */
static void shadow_begin(parser *p, const planc_token *t, int kind, int klass)
{
    fe_order_out out;

    shadow_end(p);
    if (kind < 0)
    {
        kind = shadow_kind(p, t, &klass);
    }
    if (kind == FE_KIND_ROUTINE)
    {
        /* ROUTINE (kind 12): the list runs the check with it (08004F7D: never refused; at
         * module level 1 or deeper, state 1 becomes 2). Then the table (08009344, kind 12 to
         * 0800469A) reads an expression statement in state 4 and a declaration otherwise;
         * the routine start of the declaration (08007248) runs the check again with kind 03,
         * class B (0800728E), and that check gives the verdict. In state 4 the 08004F7D
         * check is the only one, made below (docs/measurements/order-check-2026-10-15.md;
         * 08004F7D never moves the state to 4 or away from it). */
        if (p->shadow.state != FE_STATE_STATEMENTS)
        {
            if (fe_order_check(&p->shadow, FE_KIND_ROUTINE, 0).head_end)
            {
                export_outer_imports(p, t); /* 08004F7D goes on at 08004F97 too */
            }
            kind = FE_KIND_TYPE_NAME;
            klass = FE_CLASS_ROUTINE;
        }
    }
    /* The statement list does not run the check for a type name (08004620: "not for kind 3"):
     * at state 4 the statement is an expression (0800469A), otherwise the declaration parser
     * runs it itself, 080063D4. */
    if (kind == FE_KIND_TYPE_NAME && p->shadow.state == FE_STATE_STATEMENTS)
    {
        return;
    }
    p->shadow_class = klass;
    p->shadow_entered_at = p->shadow_entered;
    p->shadow_tok = t;
    p->shadow_ndiags = p->res->ndiags;
    p->shadow_state = p->shadow.state;
    p->shadow_kind = kind;
    out = fe_order_check(&p->shadow, kind, klass);
    if (out.allowed && out.head_end)
    {
        export_outer_imports(p, t); /* 08004FB6-08005002 */
    }
    p->shadow_refused = !out.allowed;
    p->shadow_inistack = out.inistack_check;
}

/* The verdict of the real order check (08004C5A) on the statement that starts at t: 1 refused
 * (MISPLACED STATEMENT, 08004F9B), 0 allowed, -1 the check did not run on t (a list inside a
 * construct, a type name in parse state 4: shadow_begin left p->shadow_tok on another word). */
static int order_verdict(const parser *p, const planc_token *t)
{
    if (p->shadow_tok != t)
    {
        return -1;
    }
    return p->shadow_refused ? 1 : 0;
}

/* A name that is not declared where a statement starts is read by the real compiler as the
 * type of a declaration that is not known: NOT PREVIOUSLY DECLARED "name", then EXPECTS ":"
 * ILLEGAL SYNTAX "<next word>" and the warning IDENTIFIER ALREADY SPECIFIED/DECLARED "<next
 * word>", all on the line of the name; the next word is dropped and reading goes on after it
 * (nothing skipped). Probes: tests/oracle/dcl RB02, RB01, NPD01 (in a routine body: "i + j =:
 * k" gives it for i, j and k in turn), tests/oracle/be LR03 ("x RETURN"), tests/oracle/pre
 * MAC01 line 12. */
static void unknown_type_name(parser *p, char *buf, size_t cap);

static void unknown_type_statement(parser *p)
{
    const planc_token *name = tk(p);
    char buf[200];
    error_named(p, name, PLANC_D_NOT_DECLARED);
    p->failed = 0;
    next(p);
    /* The declaration reader the word went to moves parse state 1 to 2 (08006454, read in the
     * instruction trace of CMD08), so a MODULE after it is refused by the order check. */
    if (p->shadow.state == FE_STATE_HEAD)
    {
        p->shadow.state = FE_STATE_DECLS;
    }
    /* the name is now a type entry (kind 03, class 1): a later use finds it
     * (unknown-name-2026-10-15.md, section 3) */
    {
        fe_sym *y = declare(p, name, SY_TYPE, new_type(p, TY_ERROR));
        if (y)
        {
            y->unknown_type = 1;
        }
    }
    /* A ":" behind the word is taken ("] : qc", the K5 round of 2026-12-11: no EXPECTS, qc
     * is declared). Otherwise EXPECTS ":" and the word there is the first declared name. */
    if (!accept_op(p, PLANC_OP_COLON))
    {
        error_expects(p, ":");
    }
    unknown_type_name(p, buf, sizeof buf);
    /* The declared names are a list: each "," takes the next word as one more name, by the
     * same rule ("[1,2,3]" warns for each of the three numbers, "[qa, qb]" declares both
     * with no message, probes DCL05, FDCL05 and the K5 round of 2026-12-11). The list ends
     * at any other word, which starts the next statement on the same line: "[1 2]" left by
     * a start value gives MISPLACED STATEMENT "" for the 2.
     * Read in PLANC-100 F (nd100/PLANC-100-F00.PROG, word addresses of bank 1, traced with
     * nd100x -t on "[ qa, qb, 7, qc"): after a declared name the declaration reader reads the
     * next word (2DB5); a "," (kind 34h, 2DB7-2DB8) reads one more word (2DBA), puts it back
     * (2DBF) and goes round again for it as the next name (2DC1, 2DC7-2DC9, back to 29D8);
     * any other word is put back (2DC4) and the list ends (2DC6), so the word starts the next
     * statement. In the trace the loop ran for qb, 7 and qc, the warning only for the 7.
     * A "," at the end of a line: the end of statement behind it (kind 2Fh, 2DBC-2DBE) is not
     * put back, so the loop goes round with the first word of the next line ("[ qa," then
     * "qb" on the next line: qb is declared with no message, traced 2026-12-11). Only the
     * line end was measured; a ";" behind the "," is not, and is left as before. */
    while (accept_punct(p, ','))
    {
        if (p->res->opt.data_layout == 100 && tk(p)->kind == PLANC_TOK_EOS && tk(p)->sub == '\n')
        {
            next(p);
        }
        unknown_type_name(p, buf, sizeof buf);
    }
}

/* One declared name of unknown_type_statement: the word at the parser. A name that is not
 * declared, or a run of operator characters that is no operator, is declared with no message
 * (probes UNK02, UNK04; "qd ]" in the K5 round of 2026-12-11 gives no message for the "]");
 * any other word gets the warning IDENTIFIER ALREADY SPECIFIED/DECLARED with its name. The
 * word is dropped. */
static void unknown_type_name(parser *p, char *buf, size_t cap)
{
    const planc_token *eos = tk(p);
    if (eos->kind == PLANC_TOK_OP && eos->sub == PLANC_OP_UNKNOWN)
    {
        ;
    }
    else if (eos->kind == PLANC_TOK_IDENT && !lookup(p, eos->text))
    {
        /* another unknown name is taken as the declared name: a data element of the error type,
         * no warning (probes UNK02, UNK04) */
        fe_sym *v = declare(p, eos, SY_VAR, &p->ty_err);
        if (v)
        {
            v->unknown_type = 1;
        }
    }
    else
    {
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, cap, 0, tok_name(eos), NULL);
        diag_at(p, eos, PLANC_SEV_WARNING, PLANC_D_ALREADY_DECLARED, buf);
        if (eos->kind == PLANC_TOK_OP && eos->sub < PLANC_OP_COUNT)
        {
            p->op_overwritten[eos->sub] = 1;
        }
        if (eos->kind == PLANC_TOK_IDENT)
        {
            /* a name that is declared is taken as the declared name and its entry gets the type
             * that is not known (probe FUSE01, PLANC-100 F: "USING r1" with USING not declared) */
            fe_sym *o = lookup(p, eos->text);
            if (o && o->kind == SY_VAR)
            {
                o->type = &p->ty_err;
            }
        }
    }
    next(p);
}

/* A keyword the real statement table sends to ILLEGAL SYNTAX (stmt.c): the closing words of a
 * construct (ELSE, ELSIF, ENDIF, INCASE, ENDCASE, EXITFOR, EXITWHILE, ENDFOR, ENDON, THEN),
 * the type words POINTER, ARRAY, RANGE, and the error names. For the real order check the
 * closing words are "closers" (08004F42), allowed at state 4 only. Every keyword has its real
 * kind in shadow_kind (POINTER 05 to WRITE 0C included: probes dcl/K4P62-K4P64). */
static int stray_closer(parser *p)
{
    int klass;
    int kind;
    if (tk(p)->kind != PLANC_TOK_KEYWORD)
    {
        return 0;
    }
    kind = shadow_kind(p, tk(p), &klass);
    return fe_statement_route(kind).route == FE_ROUTE_ILLEGAL_SYNTAX;
}

/* What parse_statements does after one helper of its loop has run. */
typedef enum
{
    SL_GO,       /* nothing decided: the loop goes on with the next part */
    SL_CONTINUE, /* read the next statement */
    SL_BREAK     /* the list ends */
} sl_step;

/* The state of one statement list that its helpers share. */
typedef struct
{
    fe_node *block;
    int main_body;  /* the list is the body of the main program */
    int has_stack;  /* INISTACK has been seen in it */
    int decl_paren; /* "TYPE NAME (" starts a declaration here */
    int is_body;    /* the statement list of a routine body */
    int is_inner;   /* a list of IF, CASE, FOR, DO, WHILE or ON: table 080094E4 */
    int in_record;  /* the components of a record inside a routine: ENDRECORD returns */
} stmt_list;

static int orphan_routine_end(parser *p, const stmt_list *sl);

/* The word where a statement of a list inside IF, CASE, FOR, DO, WHILE or ON starts is one the
 * list's table (080094E4, jump at 080048CE) sends to 080049F2: the word is put back and the list
 * ends with no message (stmt.c, fe_inner_route); the construct then wants its end word (EXPECTS
 * "ENDIF" ILLEGAL SYNTAX "<word>") and the list around reads the word again. Followed in an
 * nd500x trace for ")" (probe tests/oracle/dcl FIC12) and MODULE (pre/CSX25); probes K4P01 to
 * K4P12 for ",", ".", ":", "?", INISTACK, TYPE, CONSTANT, IMPORT, EXPORT, RECORD, MODULE,
 * ENDMODULE; K4P66, K4P67, K4P71 for ENDRECORD, PACKED, POINTER. Punctuation or operators
 * shadow_kind does not name get a kind there by default, so only those it names are taken. */
static int inner_list_ends(parser *p)
{
    const planc_token *t = tk(p);
    int klass;
    int kind;
    if (t->kind == PLANC_TOK_PUNCT && strchr("@(),.", t->sub) == NULL)
    {
        return 0;
    }
    if (t->kind == PLANC_TOK_OP && t->sub != PLANC_OP_COLON && t->sub != PLANC_OP_QUESTION)
    {
        return 0;
    }
    if (t->kind != PLANC_TOK_PUNCT && t->kind != PLANC_TOK_OP && t->kind != PLANC_TOK_KEYWORD &&
        t->kind != PLANC_TOK_IDENT)
    {
        return 0;
    }
    kind = shadow_kind(p, t, &klass);
    return fe_inner_route(kind).route == FE_INNER_END;
}

/* In parse state 4 the statement table (08009344, 0800469A at 080046A8) reads a statement that
 * starts with kind 01, 03, 0F, 10 or 12 as an expression statement (0800D33C); its first
 * operand goes through the operand-start table (0800A55C), which sends 0F (RECORD) and 12
 * (ROUTINE) to ILLEGAL SYNTAX (0800F104); the expression's catcher (0800E41E) skips to a
 * symbol of kind 18H-2FH, which starts the next statement. Kind 01 (a name not declared) has
 * no entry in the operand-start table either: ILLEGAL SYNTAX "<name>" whatever follows ("x
 * =: n", "x + 1 =: n", "y" alone, "x : ...", "z (1) =: n"), and "x : n + 1 =: n ENDIF" and
 * "w ENDDO" give ILLEGAL SYNTAX "ENDIF" and "ENDDO" too (probes dcl/K4P130 to K4P133, G). */
static int expression_refuses_first_word(parser *p)
{
    int klass;
    int kind = shadow_kind(p, tk(p), &klass);
    return fe_statement_route(kind).route == FE_ROUTE_EXPR_OR_DECL &&
           fe_operand_start(kind) == FE_OPERAND_ILLEGAL_SYNTAX;
}

/* Words that end the list or that close nothing, at the start of a statement. */
static sl_step stmt_list_closers(parser *p, const stmt_list *sl)
{
    int klass;
    if (is_kw(p, PLANC_KW_ENDDO) && !p->loops)
    {
        /* an ENDDO that ends no DO, in the body of a routine: ILLEGAL SYNTAX "ENDDO",
         * the word goes and the routine goes on (probe tests/oracle/dcl MS03 line 9,
         * behind a misplaced WHILE: the OUTPUT and the ENDROUTINE that follow get no
         * message). The other closing words in this place are not measured. */
        error_syntax(p);
        next(p);
        return SL_CONTINUE;
    }
    if (sl->is_body && stray_closer(p))
    {
        /* A closing word that ends nothing, in the body of a routine. Parse state 3 (no
         * statement taken yet): the statement order check refuses it, MISPLACED
         * STATEMENT "<word>" (08004F42; probe INI07 line 7, ENDIF). State 4: it gets
         * through and is ILLEGAL SYNTAX "<word>" (08004848; probes LEX72 line 13, ENDIF;
         * T0610 lines 8 and 9, EXITFOR and ENDDO). The body's catcher then skips to the
         * end of statement. The real table sends all of them the same way (08009680:
         * ELSE, ELSIF, ENDIF, INCASE, ENDCASE, EXITFOR, EXITWHILE, ENDFOR, ENDON);
         * measured for ENDIF, EXITFOR and ENDDO (ENDDO is above). */
        shadow_begin(p, tk(p), -1, 0); /* this branch is above the check of the loop */
        if (p->shadow_refused)
        {
            error_named(p, tk(p), PLANC_D_MISPLACED);
        }
        else
        {
            error_syntax(p);
        }
        next(p);
        if (catcher_skip(p, 1))
        {
            p->escape = 1;
            return SL_BREAK;
        }
        return SL_CONTINUE;
    }
    if (!sl->is_body && tk(p)->kind == PLANC_TOK_KEYWORD &&
        (tk(p)->sub == PLANC_KW_ASSERTFALSE || tk(p)->sub == PLANC_KW_OVERFLOW ||
         tk(p)->sub == PLANC_KW_POINTERERROR || tk(p)->sub == PLANC_KW_RANGEERROR ||
         tk(p)->sub == PLANC_KW_ROUTINEERROR || tk(p)->sub == PLANC_KW_STACKERROR))
    {
        /* A condition word (symbol kind 2EH, see stops_catcher) where a statement of the
         * list inside a construct starts ends that list with no message; the construct
         * then wants its end word (EXPECTS "ENDIF" ILLEGAL SYNTAX "OVERFLOW") and the body
         * around says ILLEGAL SYNTAX "OVERFLOW" and skips the statement. Measured on
         * PLANC-500 G: "IF a = 1 THEN OVERFLOW", "DO OVERFLOW", "IF a = 1 THEN 1 =:
         * ROUTINEERROR" (docs/measurements/condition-word-in-inner-list-2026-12-11.md).
         * Before, the list left the word where it was and read it again forever. */
        return SL_BREAK;
    }
    if (!sl->is_body && (is_punct(p, ')') || is_kw(p, PLANC_KW_MODULE)))
    {
        /* ")" behind "INTEGER ARRAY", which the array value reader puts back with no error
         * (type_value_operand), reaches the table too: trace of FIC12. MODULE: CSX25. Both
         * were taken in every list that is not a body before the table was built, so the
         * body of a USING keeps them. */
        return SL_BREAK;
    }
    if (sl->is_inner && inner_list_ends(p))
    {
        return SL_BREAK; /* MODULE: also pre/CSX25 (EXPECTS "ENDFOR" ILLEGAL SYNTAX "MODULE") */
    }
    if (sl->is_inner && tk(p)->kind == PLANC_TOK_KEYWORD &&
        fe_inner_route(shadow_kind(p, tk(p), &klass)).route == FE_INNER_ENDROUTINE)
    {
        /* kind 2D (ENDROUTINE) in a list inside a construct: the table sends it to 080049B5,
         * which sets the frame word b.18 and raises MISSING KEYWORD with the text at 080094D8
         * (error code 0, 0800500A). The list's catcher (08004892) puts the word back and,
         * b.18 being set, passes the error to the construct (080048A7, retk): the construct
         * does not look for its end word. The list around it gets the error code 0 and goes
         * on (080048AD), so it reads the ENDROUTINE again - one MISSING KEYWORD for each
         * construct open (probes TYP13-TYP15); the body's catcher (08004628, state 4) skips
         * to the ENDROUTINE and the body reads it (probes LEX31, dcl/K4P14). */
        missing_end(p);
        p->inner_endroutine = 1;
        return SL_BREAK;
    }
    if (sl->in_record && is_kw(p, PLANC_KW_ENDRECORD))
    {
        /* The components of a record inside a routine (parse_record_body). ENDRECORD is kind
         * 2C; the order check passes it in parse state 2 or 3 while the record flag is set
         * (08004E53) and the statement table returns from the list for it (08009344, kind
         * 2C); the record body takes the word (080087E2). After a statement of the list
         * (state 4) the check refuses it: MISPLACED STATEMENT "ENDRECORD" and the body's
         * catcher (08004628) skips the statement, so the record goes on (probes dcl/K4P86
         * line 12, K4P87 line 10). */
        shadow_begin(p, tk(p), -1, 0);
        if (!p->shadow_refused)
        {
            return SL_BREAK;
        }
        error_named(p, tk(p), PLANC_D_MISPLACED);
        next(p);
        if (catcher_skip(p, 1))
        {
            p->escape = 1;
            return SL_BREAK;
        }
        return SL_CONTINUE;
    }
    if (ends_block(p))
    {
        if (sl->main_body && !sl->has_stack && is_kw(p, PLANC_KW_ENDROUTINE) &&
            p->orphan_open == 0)
        {
            /* orphan_open > 0: G's 08008E38 is not 1, and the INISTACK check 080076A9 gives
             * no message (080076B9; dcl/K4P375 line 11) */
            diag_at(p, tk(p), PLANC_SEV_ERROR, PLANC_D_INISTACK_MISSING,
                    planc_message_text(PLANC_D_INISTACK_MISSING));
            p->module_broken = 1;
        }
        if (p->orphan_open > 0 && is_kw(p, PLANC_KW_ENDROUTINE) && !orphan_routine_end(p, sl))
        {
            fe_refuse(p->res, tk(p),
                      "ENDROUTINE in a list that is no body while a routine refused inside a "
                      "record is still entered (plan K4): not built");
            p->failed = 1;
        }
        return SL_BREAK;
    }
    return SL_GO;
}

/* MODULE, PROGRAM and INISTACK where the order check refuses them. */
/* PLANC-500 G, the routine declaration 08006EFA after the heading's name: inside a routine
 * (08008E34 = 2) a heading whose type word is PROGRAM (080070F9, 08007102: the entry 08011480
 * points to) gives WARNING ILLEGAL SYNTAX "<name>" (descriptor 08009BB0, warning path
 * 080050C9) while the routine around is still the current one. The parser is at the name. */
static void program_in_routine_warning(parser *p)
{
    char buf[160];
    planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 100, tok_name(tk(p)), NULL);
    diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_ILLEGAL_SYNTAX, buf);
}

/* A routine heading inside a record inside a routine; the cursor is on its first word (PROGRAM
 * or ROUTINE). PLANC-500 G runs no order check before a type name (08004620); the routine
 * declaration 08006EFA reads the heading (for PROGRAM: WARNING ILLEGAL SYNTAX "<name>",
 * program_in_routine_warning), enters the routine (08007219: 08008E68 = the routine, 08008E38
 * one deeper) and only then runs the order check with kind 03, class B (0800728E), which
 * refuses it in a record: MISPLACED STATEMENT "<name>", printed with the new routine's name.
 * The error goes up to the catcher of the record's list (080046C9), which drops the rest of the
 * statement, and nothing is put back: the routine stays entered with no list of its own
 * (traced on probes dcl/K4P90, K4P255, K4P256: docs/measurements/k4-routine-levels-2026-12-13.md).
 * PLANC-100 F gives the same for PROGRAM without the warning (tests/oracle100-fe/K4P256), and
 * for a ROUTINE heading the same as G (traced on nd100x: K4P373 equal; on K4P90, K4P255,
 * K4P370-K4P372 F stops with ASSERT VIOLATION at the second routine end of the same routine,
 * orphan_end_run). Returns 0 when it is refused by name. */
static int orphan_heading(parser *p, const planc_token *t)
{
    int is_program = is_kw(p, PLANC_KW_PROGRAM);
    int has_out = 0;
    if (p->norphans >= 8 || p->inline_skip || p->shadow.depth - p->orphan_open != 1)
    {
        /* a routine around that is not at the outer level of the module: its declaration
         * puts back another routine than 0 at 08007561, not traced */
        return 0;
    }
    if (!is_program)
    {
        /* only ROUTINE VOID,VOID was measured: another heading has an in- or out-value
         * whose routine end may give messages (08007873-08007900), not traced.
         * Measured since on G (docs/measurements/k4-routine-levels-2026-12-13.md): ROUTINE
         * VOID,VOID, VOID,INTEGER, INTEGER,VOID and INTEGER,INTEGER (dcl/K4P90, K4P370-K4P373).
         * The in-value plays no part; an out-value that is not VOID makes each routine end
         * that acts on this routine give ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN
         * (08007863: no RETURN read, 08008E88 = 0 at 080078A5; the word +18 of the type of
         * 08008E68 is not VOID 08011464 at 080078B5; bit 40H of byte +31 of the type clear at
         * 080078F1: the warning at 08007900; traced on K4P370, both routine ends of line 9).
         * Other types, attributes and parameters are not measured. */
        const planc_token *a = peek1(p);
        const planc_token *b = &p->t[p->i + 3];
        if (a->kind != PLANC_TOK_KEYWORD ||
            (a->sub != PLANC_KW_VOID && a->sub != PLANC_KW_INTEGER) ||
            p->t[p->i + 2].kind != PLANC_TOK_PUNCT || p->t[p->i + 2].sub != ',' ||
            b->kind != PLANC_TOK_KEYWORD ||
            (b->sub != PLANC_KW_VOID && b->sub != PLANC_KW_INTEGER) ||
            p->t[p->i + 4].kind != PLANC_TOK_OP || p->t[p->i + 4].sub != PLANC_OP_COLON)
        {
            return 0;
        }
        has_out = b->sub == PLANC_KW_INTEGER;
    }
    while (!is_eos(p) && !(tk(p)->kind == PLANC_TOK_OP && tk(p)->sub == PLANC_OP_COLON))
    {
        next(p);
    }
    if (is_eos(p) || peek1(p)->kind != PLANC_TOK_IDENT)
    {
        return 0; /* no name behind the ":": not measured */
    }
    next(p); /* the ":" */
    if (is_program && p->lay->machine != 100)
    {
        program_in_routine_warning(p);
    }
    p->orphans[p->norphans].name = tk(p);
    p->orphans[p->norphans].depth = p->shadow.depth;
    p->orphans[p->norphans].marked = 0;
    p->orphans[p->norphans].has_out = has_out;
    p->norphans++;
    p->orphan_open++;
    p->orphan_ptr = p->norphans;
    p->shadow.depth++;
    p->res->routine = tk(p)->text; /* the messages from here on carry its name */
    p->orphan_stmt = t;
    p->failed = 0;
    error_named(p, tk(p), PLANC_D_MISPLACED);
    skip_statement(p);
    (void)t;
    return 1;
}

/* An ENDROUTINE met by a statement list while G still has an orphan routine entered
 * (orphan_heading): G's list runs the routine end 08007863 (080047F2: 08008E38 > 0) and returns
 * (08004808) without taking the word. The routine end acts on 08008E68, which still points at
 * the last orphan entered (traced: K4P90 both ENDROUTINEs of line 9 find 08016C88, the routine
 * S), and takes 08008E38 one down (08007B50). For an orphan with no statements and no out-value
 * no message comes (K4P90, K4P255 line 9, K4P256 line 10); the order check of the ENDROUTINE
 * runs first (08004E0A, 08004E37: the state becomes 3, or 2 at depth 1). Returns 0 when the
 * case is not measured (the caller refuses it by name). */
static int orphan_end_run(parser *p, int is_body, int in_record)
{
    if (!is_body || p->orphan_ptr == 0)
    {
        return 0; /* a list inside IF, CASE, ...: not measured */
    }
    int again = p->orphans[p->orphan_ptr - 1].marked;
    p->orphans[p->orphan_ptr - 1].marked = 1;
    if (p->orphans[p->orphan_ptr - 1].has_out)
    {
        /* the routine end of a routine with an out-value and no RETURN read (08007900; the
         * list cleared 08008E88 at the start of this statement, 0800465C): K4P370, K4P372
         * line 9, twice; K4P373 line 10; before the record's EXPECTS "ENDRECOR". The same on
         * PLANC-100 F (its routine end 031214B gives the warning before the code at 031334B) */
        diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_RETURN_REQUIRED,
                planc_message_text(PLANC_D_RETURN_REQUIRED));
    }
    if (again && p->lay->machine == 100)
    {
        /* PLANC-100 F, the second routine end of the same routine (traced on nd100x --shell,
         * K4P90, K4P255, K4P370-K4P372 line 9; octal word addresses of PLANC-100-F00:PROG,
         * docs/measurements/k4-routine-levels-2026-12-13.md): the list's ENDROUTINE case
         * (016243B: depth word > 0) calls the routine end 031214B, which calls 104363B at
         * 031334B; down that chain 101672B reads word +14 of the current routine (left at the
         * refused one, as G's 08008E68). The first routine end found 0 there and stored a
         * nonzero word (101775B); the second reads word 1 of that address as an operation
         * code, 135535B finds it above 77B (136431B) and the compiler stops: ASSERT
         * VIOLATION AT 136747B, no summary line (docs/real-compiler-faults.md) */
        (void)stop_as_the_real_compiler(
            p, tk(p),
            "PLANC-100 F stops here (ASSERT VIOLATION AT 136747B: a second routine end of a "
            "routine refused inside a record)");
    }
    p->orphan_open--;
    (void)fe_order_check(&p->shadow, FE_KIND_ENDROUTINE, 0);
    p->shadow.depth--;
    /* a record's list leaves the word to the record body (EXPECTS "ENDRECOR"); a routine body's
     * list leaves it to the routine declaration: routine_body_and_end */
    p->orphan_end_tok = in_record ? 0 : p->i + 1;
    return 1;
}

static int orphan_routine_end(parser *p, const stmt_list *sl)
{
    return orphan_end_run(p, sl->is_body, sl->in_record);
}

static sl_step stmt_list_refused_word(parser *p, const stmt_list *sl, const planc_token *t)
{
    if (sl->is_body && !sl->in_record && p->shadow.state == FE_STATE_STATEMENTS &&
        is_kw(p, PLANC_KW_PROGRAM) && peek1(p)->kind == PLANC_TOK_OP &&
        peek1(p)->sub == PLANC_OP_COLON)
    {
        /* PROGRAM : name among the statements of a body (parse state 4). PLANC-500 G: the
         * list runs no order check for a type name (kind 03, 08004675), the table sends it to
         * the expression reader, which reads it as a declaration (08009377, 0800B79A); the
         * place of the declared name is chosen by the class of its type (08008D5B, the table
         * 08009E68), and class B (a routine type) gives MISPLACED STATEMENT "PROGRAM"
         * (08008E42, descriptor 08009E5C); the list's catcher drops the rest of the
         * statement. Probes dcl/K4P369 (a routine body; G and F the same) and K4P256 line 14
         * (on G and F). */
        error_named(p, t, PLANC_D_MISPLACED);
        skip_statement(p);
        return SL_CONTINUE;
    }
    if (sl->is_body && p->shadow_refused && is_kw(p, PLANC_KW_PROGRAM) &&
        p->shadow_state == FE_STATE_ROUTINE && peek1(p)->kind == PLANC_TOK_OP &&
        peek1(p)->sub == PLANC_OP_COLON)
    {
        /* PROGRAM : name in a record inside a routine (probes dcl/K4P90, K4P255, K4P256) */
        if (!orphan_heading(p, t))
        {
            fe_refuse(p->res, t,
                      "PROGRAM inside a record in a routine that is not measured (plan K4)");
            p->failed = 1;
        }
        return SL_CONTINUE;
    }
    if ((is_kw(p, PLANC_KW_MODULE) || is_kw(p, PLANC_KW_PROGRAM)) &&
        (!sl->is_body || p->shadow_refused))
    { /* the order check runs for a body only */
        error_named(p, t, PLANC_D_MISPLACED);
        skip_statement(p);
        return SL_CONTINUE;
    }
    if (sl->is_body && !p->shadow_refused && p->shadow_state == FE_STATE_STATEMENTS &&
        expression_refuses_first_word(p))
    {
        /* a word the expression statement of parse state 4 refuses at once: ILLEGAL SYNTAX
         * "RECORD" (probe K4P10, the word left by the list of an IF); the skip is the
         * expression's catcher, as in stmt_list_statement (probe K4P76) */
        error_syntax(p);
        expression_catcher_skip_word(p);
        return SL_CONTINUE;
    }
    if (sl->is_body && p->shadow_refused &&
        (is_kw(p, PLANC_KW_TYPE) || is_kw(p, PLANC_KW_CONSTANT) || is_kw(p, PLANC_KW_EXPORT)))
    {
        /* TYPE, CONSTANT, EXPORT after a statement of the body: the order check refuses
         * them, MISPLACED STATEMENT "<word>", and the rest of the line goes (probes K4P06,
         * K4P07, K4P09: the word left by the list of an IF) */
        error_named(p, t, PLANC_D_MISPLACED);
        skip_statement(p);
        return SL_CONTINUE;
    }
    if (sl->is_body && p->shadow_refused && t->kind == PLANC_TOK_IDENT && lookup(p, t->text) &&
        lookup(p, t->text)->std && strcmp(lookup(p, t->text)->key, "INISTACK") == 0)
    {
        /* INISTACK after a statement of the body: the order check refuses it, MISPLACED
         * STATEMENT "INISTACK", and the rest of the line is dropped (probes STI12,
         * STI15; the word declared again or not). A second INISTACK straight after the
         * first is taken (INI08): the check only refuses it in the state of the
         * statements. */
        error_named(p, t, PLANC_D_MISPLACED);
        skip_statement(p);
        return SL_CONTINUE;
    }
    return SL_GO;
}

/* A statement that is none of the special cases: INISTACK check, the statement itself and
 * the recovery flags it leaves. */
static sl_step stmt_list_plain(parser *p, stmt_list *sl, const planc_token *t)
{
    fe_node *block = sl->block;
    /* The INISTACK check 080076A9 gives INISTACK INVOCATION MISSING (080076E6) only when
     * 08008E34 is 2, 08008E38 is 1 and the type of 08008E68 is the main program's
     * (08011480). With a routine refused inside a record entered (orphan_heading) 08008E38
     * is 2: no message (080076C0; dcl/K4P375 lines 10 and 11, the same on F). */
    if (sl->main_body && !sl->has_stack && p->orphan_open == 0)
    {
        const fe_sym *first = t->kind == PLANC_TOK_IDENT ? lookup(p, t->text) : NULL;
        if (first && first->std && strcmp(first->key, "INISTACK") == 0)
        {
            sl->has_stack = 1;
        }
        else
        {
            /* The statement order check gives it before the statement is read
             * (080076A9 from 08004EB6) and leaves the parse state at 3; the body's
             * catcher skips the statement to its end (probe INI07: the IF of line 5
             * is gone, so its ENDIF is alone) */
            diag_at(p, t, PLANC_SEV_ERROR, PLANC_D_INISTACK_MISSING,
                    planc_message_text(PLANC_D_INISTACK_MISSING));
            if (sl->is_body)
            {
                if (catcher_skip(p, 1))
                {
                    p->escape = 1;
                    return SL_BREAK;
                }
                return SL_CONTINUE;
            }
        }
    }
    add(p, block, parse_statement(p));
    qualifiers_said(p); /* parse_var_operand */
    check_inistack(p, block->nkids ? block->kids[block->nkids - 1] : NULL);
    if (p->leave_list)
    {
        p->leave_list = 0;
        if (!sl->is_body)
        {
            return SL_BREAK; /* the CASE inside was given up: this list ends (NIC01) */
        }
    }
    if (p->go_lost)
    {
        if (!sl->is_body)
        {
            return SL_BREAK; /* the construct around says EXPECTS (go_lost_end) */
        }
        p->go_lost = NULL;
        skip_statement(p);
        return SL_CONTINUE;
    }
    return SL_GO;
}

/* One statement of the list, or one declaration at its start. */
static sl_step stmt_list_statement(parser *p, stmt_list *sl, const planc_token *t)
{
    fe_node *block = sl->block;
    int is_body = sl->is_body;
    /* parse state 4 of the real compiler: a statement has been taken (08004EEF) */
    int in_statements =
        is_body ? p->shadow.state == FE_STATE_STATEMENTS : block->nkids != block->ivalue;
    if (in_statements && expression_refuses_first_word(p))
    {
        /* A routine declared behind a statement of the routine around it: kind 12 in parse
         * state 4 is an expression statement that refuses its first word
         * (expression_refuses_first_word): ILLEGAL SYNTAX "ROUTINE", and only the rest of
         * that line is dropped - the body of the would-be routine is read as statements of
         * this one, and its ENDROUTINE ends this routine (probe tests/oracle/dcl RB01 on PLANC-500 G: messages at line 8
         * only, then line 11 is read at the outer level of the module; BUGS.md B7).
         * The skip is the expression's: ILLEGAL SYNTAX is raised by 0800F104 through 0800500A,
         * which always passes error code 0 (080050C6); the expression's catcher 0800E41E skips
         * to a symbol of kind 18H to 2FH and puts it back, and the statement's catcher 0800D344
         * ends the statement normally for code 0 (0800D34A-0800D355). So a word of kind 18H to
         * 2EH on the same line starts the next statement (probe dcl/K4P76: RECORD ... ENDRECORD
         * gives MISPLACED STATEMENT "ENDRECORD"). */
        error_syntax(p);
        expression_catcher_skip_word(p);
        return SL_CONTINUE;
    }
    if (!in_statements && is_body && is_kw(p, PLANC_KW_PROGRAM) && !p->shadow_refused &&
        peek1(p)->kind == PLANC_TOK_OP && peek1(p)->sub == PLANC_OP_COLON)
    {
        /* PLANC-100 F: "PROGRAM : main" among the declarations of a routine is a routine
         * declared inside it, with no message. The declaration reader (299F) takes PROGRAM as
         * a type of class B (29C0-29C8) and calls the routine declaration 2E95, which reads
         * the heading and the body (its statement list 1C36 at 315C); the INISTACK of that
         * body is then MISPLACED STATEMENT, as in a routine declared inside a routine.
         * Measured with the instruction trace of FTYN09 (line 5) and the probes "ROUTINE VOID,
         * VOID : xraddrof" followed by "PROGRAM : main" or by "ROUTINE VOID, VOID : main":
         * the same two messages (INISTACK and ENDMODULE), so it is read here as that
         * ROUTINE: no INISTACK is asked for (what F keeps in the type entry for PROGRAM was
         * not read). PROGRAM after a statement was not measured.
         * PLANC-500 G goes the same way: the type reader takes PROGRAM (kind 03, class B) and
         * the routine declaration 08006EFA reads the heading; then, inside a routine (08008E34
         * = 2, set at 080072D8 when a routine is entered from the module), a heading whose
         * type word is PROGRAM (the entry 08011480 points to, 08013EE0) gives WARNING ILLEGAL
         * SYNTAX "<name>" (080070F9-0800711E: descriptor 08009BB0, warning path 080050C9),
         * before the routine is entered, and the routine is read on as any other (probe
         * dcl/QM05: the INISTACK of its body is MISPLACED STATEMENT). */
        fe_type *rt = new_type(p, TY_ROUTINE);
        rt->in = rt->out = &p->ty_void;
        next(p);
        next(p); /* the ":" */
        if (p->lay->machine != 100 && tk(p)->kind == PLANC_TOK_IDENT)
        {
            program_in_routine_warning(p);
        }
        parse_routine(p, block, rt, 0);
        block->ivalue = block->nkids;
        return SL_GO;
    }
    if (is_body && !in_statements && !p->shadow_refused)
    {
        /* Parse state 3 (no statement of the body taken yet): the statement table (08009344)
         * picks by the kind of the first word (shadow_kind, fe_statement_route):
         *   13 TYPE goes to 08005F2E, 14 CONSTANT to 0800614B;
         *   01, 03, 0F, 10 and 12 go to 0800469A, which puts the word back and, the state not
         *   being 4 (080046A8), calls the declaration 080063D4; its type reader 08008130 picks
         *   by the kind (docs/measurements/unknown-name-2026-10-15.md sections 2 and 3):
         *     01, a name not declared: read as the type of an unknown declaration, NOT
         *         PREVIOUSLY DECLARED from 0800823A (probes NPD01, UNK02, UNK04, UNK05); a
         *         ":" or POINTER behind it is the declaration with the unknown type (TYN01,
         *         TYN08, starts_declaration);
         *     03, a type name: the declaration whatever follows it (probe UNK04 line 6 "aa
         *         cc"); "type (" in the routine's own body is the declaration too
         *         (starts_local_declaration; DCL33, DCL57);
         *     0F RECORD, 10 TYPEOF, 12 ROUTINE: the declaration whatever follows (probes
         *         dcl/K4P72-K4P75, K4P79; TYPEOF's part of the type reader is parse_named_type).
         * Every other kind goes on below to the statement it starts. */
        int tklass;
        int tkind = shadow_kind(p, t, &tklass);
        fe_route r = fe_statement_route(tkind);
        int decl = sl->decl_paren ? starts_local_declaration(p) : starts_declaration(p);
        if (r.route == FE_ROUTE_TARGET && r.target == 0x08005F2E)
        {
            parse_typedef(p, block);
            block->ivalue = block->nkids; /* ivalue counts the declarations */
            return SL_GO;
        }
        if (r.route == FE_ROUTE_TARGET && r.target == 0x0800614B)
        {
            parse_constant(p, block);
            block->ivalue = block->nkids;
            return SL_GO;
        }
        if (r.route == FE_ROUTE_EXPR_OR_DECL)
        {
            if (tkind == 0x01 && !decl)
            {
                unknown_type_statement(p);
                return SL_CONTINUE;
            }
            parse_decl_statement(p, block);
            block->ivalue = block->nkids;
            return decl ? SL_GO : SL_CONTINUE;
        }
        if (r.route == FE_ROUTE_ILLEGAL_SYNTAX &&
            !(sl->main_body && !sl->has_stack && p->shadow_inistack))
        {
            /* A kind the table sends to 08004848 (":", ")", "," ... - kinds the order check
             * passes with no INISTACK test, 08004F97): ILLEGAL SYNTAX "<word>" raised through
             * 0800500A with the descriptor 08009338, then the body's catcher (08004628) skips the
             * statement; the state stays 3. Probes dcl/K4P80, K4P81 (the ":" or ")" a TYPEOF
             * declaration leaves: the declaration puts it back, 08006D34). */
            error_syntax(p);
            next(p);
            if (catcher_skip(p, 1))
            {
                p->escape = 1;
                return SL_BREAK;
            }
            return SL_CONTINUE;
        }
    }
    if (!in_statements && (is_body || is_kw(p, PLANC_KW_TYPE) || is_kw(p, PLANC_KW_CONSTANT)) &&
        (sl->decl_paren ? starts_local_declaration(p) : starts_declaration(p)))
    {
        /* a body whose statement the order check refused, and TYPE or CONSTANT at the start of
         * a list that is no body */
        if (is_body)
        {
            /* Parse state 3 and the order check refused the first word. PLANC-500 G: the
             * statement list 08004620 runs the check (08004C5A) before its table 08009344, for
             * every kind but 03; a refusal (08004F97, 08004F9B) prints MISPLACED STATEMENT
             * through 0800500A, which always unwinds to a catcher, so the table is never asked
             * and no declaration is read (docs/measurements/order-check-2026-10-15.md section
             * 2). The kinds that come this far are the ones starts_declaration takes; in state
             * 3 the check's table refuses none of them (01, 0F, 10 at 08004F97 change
             * nothing; an ordinary kind 03 is allowed in state 3 at 08004CF2) except a routine
             * heading (kind 12, which shadow_begin checks as kind 03 class B, the check of the
             * routine start 0800728E) inside a record (R non-zero, 08008E44). G reads that
             * heading, enters the routine (08007219) and only then refuses it: MISPLACED
             * STATEMENT "<name>", and the routine stays entered while the record's list reads
             * on (orphan_heading; dcl/K4P90 and K4P255 line 8). Checked 2026-12-13 over
             * every .PLNC of tests/ on both targets: only that ROUTINE comes here. Any other
             * declaration here is refused by name. */
            if (p->shadow_kind == FE_KIND_TYPE_NAME && p->shadow_class == FE_CLASS_ROUTINE &&
                p->shadow.record && tk(p) == t && orphan_heading(p, t))
            {
                return SL_CONTINUE;
            }
            fe_refuse(p->res, t,
                      p->shadow_kind == FE_KIND_TYPE_NAME && p->shadow_class == FE_CLASS_ROUTINE
                          ? "a routine heading inside a record in a routine: the routine stays "
                            "entered while the record's list reads on (PLANC-500 G 0800728E): "
                            "not built"
                          : "a declaration in parse state 3 that the order check refused (the "
                            "check's table refuses no such kind in state 3, plan K4): not built");
            p->failed = 1;
            skip_statement(p);
            return SL_CONTINUE;
        }
        if (!is_body)
        {
            /* In the lists inside IF, CASE, FOR, DO, WHILE, ON the table 080094E4 sends TYPE
             * (13) and CONSTANT (14) to 080049F2 and the list ends before this point
             * (stmt_list_closers; probes dcl/K4P251-K4P254, equal on G and F). What reaches
             * here is TYPE or CONSTANT first in another list (a record, a USING list): its
             * table is not read, so it is refused by name (no probe of tests/ reaches it,
             * checked 2026-12-13). */
            fe_refuse(p->res, t,
                      "TYPE or CONSTANT at the start of a list that is no routine body and no "
                      "list of a construct (its statement table is not read, plan K4)");
            skip_statement(p);
            return SL_CONTINUE;
        }
    }
    if (is_kw(p, PLANC_KW_IMPORT) && (!is_body || p->shadow_refused))
    {
        /* IMPORT inside a routine is MISPLACED STATEMENT "IMPORT" wherever it
         * stands: as the first line of the body, after a local and after a
         * statement (probes IMP04, IMP05, IMP09). Until 2026-10-12 ours took it in
         * the declaration part. The rule for a module is in parse_module_items. */
        error_named(p, t, PLANC_D_MISPLACED);
        skip_statement(p);
        return SL_CONTINUE;
    }
    return stmt_list_plain(p, sl, t);
}

/* What follows a statement: a pending escape, a malformed token, a failed statement. */
static sl_step stmt_list_after(parser *p, const stmt_list *sl)
{
    fe_node *block = sl->block;
    int is_body = sl->is_body;
    if (p->escape)
    {
        /* the error of a malformed token came out of a routine declared in this body
         * (its declaration catcher passed it on): this list's catcher skips */
        p->escape = 0;
        if (catcher_skip(p, 1))
        {
            p->escape = 1;
            return SL_BREAK;
        }
        return SL_CONTINUE;
    }
    if (tk(p)->kind == PLANC_TOK_ERROR)
    {
        /* the statement stopped at a malformed token. An expression statement that met
         * one inside its expression has been ended by its own catchers already
         * (parse_expression_statement, 0800E41E and 0800D344, probe LEX106); what comes
         * here is a malformed token that other statements stopped at
         * (recovery-2026-10-15.md, LEX31) */
        return list_catches(p, is_body) ? SL_BREAK : SL_CONTINUE;
    }
    if (p->failed)
    {
        if (!is_body)
        {
            /* a list inside a construct: the error unwinds to the list's catcher, which
             * skips to a symbol of kind 18H to 2FH and leaves it (tutorial T0503:
             * "IF n <> 5 THEN ..." gives EXPECTS "ENDIF" ILLEGAL SYNTAX "THEN" after
             * the ILLEGAL SYNTAX "<>") */
            while (!is_eos(p) && !stops_catcher(tk(p)))
            {
                next(p);
            }
            if (is_kw(p, PLANC_KW_THEN))
            {
                return SL_BREAK; /* THEN ends the list; the construct says EXPECTS */
            }
            if (tk(p)->kind == PLANC_TOK_EOS)
            {
                next(p);
            }
            return SL_CONTINUE;
        }
        skip_statement(p);
        return SL_CONTINUE;
    }
    /* Nothing is needed between two statements: where an expression cannot go on, the
     * next statement starts. Measured: "a ++ b" is the statement "a" followed by "++ b"
     * (probe LEX44, one warning for the first), "a @ b" is three statements (three
     * warnings), and IF n < 3 THEN GO lab ENDIF sits on one line (probe DCL16). A token
     * that cannot start a statement is reported when the loop meets it. */
    /* INISTACK does not close the declaration part: declarations after it are accepted
     * (probes DCL16, LEX58), after an OUTPUT call they are not (probe DCL20). */
    if (block->nkids && block->kids[block->nkids - 1]->kind == N_EXPR &&
        block->kids[block->nkids - 1]->nkids &&
        block->kids[block->nkids - 1]->kids[0]->kind == N_CALL &&
        block->kids[block->nkids - 1]->kids[0]->sym &&
        block->kids[block->nkids - 1]->kids[0]->sym->std &&
        strcmp(block->kids[block->nkids - 1]->kids[0]->sym->key, "INISTACK") == 0 &&
        block->ivalue == block->nkids - 1)
    {
        block->ivalue = block->nkids;
    }
    return SL_GO;
}

static fe_node *parse_statements(parser *p)
{
    stmt_list sl;
    /*
     * "TYPE NAME (" STARTS A DECLARATION ONLY IN THE BODY OF A ROUTINE
     *
     * Rule: a statement list inside the body - behind THEN, ELSE, DO, WHILE, FOR .. DO,
     *   INCASE, the ELSE of a CASE, in a handler - reads "dset (tue) =: gs" as its first
     *   statement as a statement, a store of a set constant. Only as the first statement
     *   of the routine (or of the main program behind INISTACK) is it EXPECTS ":" ILLEGAL
     *   SYNTAX "(" (starts_local_declaration).
     * Why: PLANC-500 G compiles and runs it so. Ours gave the message in every block,
     *   so a program the real compiler takes was refused (BUGS.md B4, found with probe
     *   tests/oracle/be/CS03).
     * Evidence: tests/oracle/dcl FB01 - a set constant first in a handler, behind THEN,
     *   ELSE, DO, WHILE, FOR .. DO, INCASE and the ELSE of a CASE: 0 diagnostics, the
     *   program prints 2. The body of a routine: probes DCL33, DCL57.
     *   The same on PLANC-100 F (tests/oracle100-fe FIB01, FIB11).
     * A DECLARATION AT THE START OF AN INNER BLOCK IS NOT ONE
     *
     * Rule: "INTEGER : t", "INTEGER ARRAY : t(0:3)" and "INTEGER : t := 5" as the first
     *   line of such a list are read as a statement, like the same line after a statement:
     *   ILLEGAL SYNTAX ":" and the cascade of the name that was never declared. Both real
     *   compilers (probes FIB02 to FIB10, FIB12 to FIB14, run on PLANC-100 F and on
     *   PLANC-500 G with the same messages); a later line in the block is the same
     *   (FIB08, FIB09). TYPE and CONSTANT there end the list (table 080094E4 to 080049F2):
     *   EXPECTS "ENDIF" ILLEGAL SYNTAX "TYPE", then the body's MISPLACED STATEMENT "TYPE"
     *   (probes dcl/K4P251-K4P254, G and F alike; stmt_list_closers).
     */
    sl.block = node(p, N_BLOCK);
    sl.main_body = p->main_pending;
    sl.has_stack = 0;
    sl.decl_paren = p->body_pending;
    sl.is_body = p->body_pending; /* the statement list of a routine body */
    sl.is_inner = !sl.is_body && !p->using_list_pending;
    sl.in_record = p->record_list_pending;
    p->using_list_pending = 0;
    p->record_list_pending = 0;

    p->body_pending = 0;
    p->main_pending = 0; /* blocks inside are not the body */
    if (!sl.is_body)
    {
        p->list_nest++;
    }
    for (;;)
    {
        const planc_token *t;
        size_t first_sym;
        sl_step st;
        separators(p);
        /* The list of a construct (0800488A) asks its table for the next word after every
         * statement that returned to it, with no condition: each reader returns to 08004A24,
         * or, after an error with code 0, to the list's catcher 08004892, which puts the word
         * back (0800C618) and resumes at the same place. 08004A24 reads past the ends of
         * statement (kind 2F, 0800C652), puts the first other symbol back and goes to the
         * table at 080048B7 - also on the same line: "2 =: n POINTER" and "2 =: n INISTACK
         * stack" in an IF end the list there (probes dcl/K4P116, K4P118 on G and F). Behind a
         * statement that gave a message the catchers (expression 0800E41E, statement
         * 0800D344) have skipped to a symbol of kind 18H-2FH, and the table reads that word
         * ("2 + =: n ENDRECORD" in an IF: EXPECTS "ENDIF" ILLEGAL SYNTAX "ENDRECORD", then
         * the body's MISPLACED STATEMENT; probes dcl/K4P119 to K4P121 on G). An inner
         * declaration such as "INTEGER : t" fails at the ":" and its catchers skip to the
         * end of the statement before the table reads (probes dcl/FB08 to FB14). */
        if (p->ring_comma)
        {
            /* The "," a record value left in the symbol ring (record_value_without_paren) is
             * the next statement's first symbol: the table sends it to 08004848, ILLEGAL
             * SYNTAX "," on the line of the statement before (the ring holds no line), and
             * the body's catcher 08004628 skips this statement (probe dcl/K4P103 lines 10-11
             * and 16-17: "r1 5" behind it gets nothing, ENDROUTINE stops the skip). */
            const planc_token *at = p->ring_comma;
            p->stmt = tk(p);
            char buf[160];
            p->ring_comma = NULL;
            if (!sl.is_body)
            {
                fe_refuse(p->res, at,
                          "a record value with no \"(\" in a list that is no body (PLANC-500 G "
                          "08008D9B puts a \",\" in the symbol ring): not measured");
                p->failed = 1;
                break;
            }
            planc_message_put(PLANC_D_ILLEGAL_SYNTAX, buf, sizeof buf, 100, ",", NULL);
            error_text_at_force(p, at, PLANC_D_ILLEGAL_SYNTAX, buf);
            if (catcher_skip(p, 1))
            {
                p->escape = 1; /* as the route to 08004848 in stmt_list_statement */
                break;
            }
            continue;
        }
        p->failed = 0;
        st = stmt_list_closers(p, &sl);
        if (st == SL_BREAK)
        {
            break;
        }
        if (st == SL_CONTINUE)
        {
            continue;
        }
        t = tk(p);
        p->stmt = t; /* for the tools: sym_record */
        first_sym = p->res->nsymrecs;
        if (sl.is_body && t->kind != PLANC_TOK_ERROR)
        {
            shadow_begin(p, t, -1, 0);
        }
        if (t->kind == PLANC_TOK_ERROR)
        {
            /* a malformed token: its catcher (docs/measurements/recovery-2026-10-15.md;
             * list_catches) */
            if (list_catches(p, sl.is_body))
            {
                break;
            }
            continue;
        }
        st = stmt_list_refused_word(p, &sl, t);
        if (st == SL_GO)
        {
            st = stmt_list_statement(p, &sl, t);
        }
        if (st == SL_BREAK)
        {
            break;
        }
        if (st == SL_CONTINUE)
        {
            continue;
        }
        p->resume = 0;
        sym_close_statement(p, first_sym);
        st = stmt_list_after(p, &sl);
        if (st == SL_BREAK)
        {
            break;
        }
    }
    if (!sl.is_body)
    {
        p->list_nest--;
    }
    {
        /* the word the list stopped at: the first token that is not a comment (read
         * without tk(), which could carry out a macro call here) */
        size_t at = p->i;
        while (p->t[at].kind == PLANC_TOK_COMMENT)
        {
            at++;
        }
        sl.block->end_tok = (uint32_t)at;
    }
    return sl.block;
}

/* ---- modules ----------------------------------------------------------------------- */

static void parse_module(parser *p, fe_node *parent);

/* After MISPLACED STATEMENT the real compiler still reads the statement as the expression
 * it is, and says so when it stores nothing: at the outer level of a module, "abc" (a
 * data-element) and "5" each get the warning after the error (probe MAC04), "2 =: a" and
 * "INISTACK stack" get none (probes MAC19 line 8, LEX02). Called with the error already
 * given, so nothing else is said about the statement. */
/* A word behind a misplaced expression that starts the next statement instead of being
 * read into the expression: a type word (probe CSX20, "7 INTEGER : q"), MODULE (CSX07,
 * CSX21), IF ("7 IF"), ELSE, ENDIF, FOR, CASE, WHILE and ROUTINE (CSX23 to CSX27, CSX29: the
 * warning comes, the word starts the next statement; DO the same, probes dcl/K4P104 and
 * K4P105: "a > 1 DO b ENDDO" behind a WHILE NOT INSIDE LOOP). RETURN and OUTPUT are not among them
 * ("7 RETURN", CSX22, gives ILLEGAL DATA TYPE and no warning; "7 OUTPUT", CSX28, gives
 * EXPECTS "(" and no warning); other words are not measured. */
static int next_statement_word(parser *p)
{
    return tk(p)->kind == PLANC_TOK_KEYWORD &&
           (starts_type(p) || is_kw(p, PLANC_KW_MODULE) || is_kw(p, PLANC_KW_IF) ||
            is_kw(p, PLANC_KW_ELSE) || is_kw(p, PLANC_KW_ENDIF) || is_kw(p, PLANC_KW_FOR) ||
            is_kw(p, PLANC_KW_CASE) || is_kw(p, PLANC_KW_WHILE) || is_kw(p, PLANC_KW_ROUTINE) ||
            is_kw(p, PLANC_KW_DO));
}

/* A ":" or ":=" is the word a declaration stopped at (module_item_tail). */
static int colon_left(parser *p)
{
    return tk(p)->kind == PLANC_TOK_OP &&
           (tk(p)->sub == PLANC_OP_COLON || tk(p)->sub == PLANC_OP_INIT);
}

/* A number, or a list in brackets of numbers only (misplaced_value). */
static int sv_all_numbers(const fe_node *e)
{
    uint32_t i;
    if (e->kind == N_INT)
    {
        return 1;
    }
    if (e->kind != N_LIST)
    {
        return 0;
    }
    for (i = 0; i < e->nkids; i++)
    {
        if (!e->kids[i] || e->kids[i]->kind != N_INT)
        {
            return 0;
        }
    }
    return 1;
}

/*
 * NO MORE SPACE FOR LOCAL DATA-ELEMENTS (PLANC-500 G)
 *
 * Read in nd500/planc-500-g00.dom (nd500-dis) and on instruction traces of probes
 * dcl/K4P109 and K4P110:
 *   - The tree walker 080116EF, called for a complete expression (statement 0800D512),
 *     marks each node whose operation code (bits 20-25 of +24 of the operator entry,
 *     08011826) is 0FH to 18H and whose result is of class 6 (08011813-08011845): bit 11H of
 *     its word +4 (0801184B). Codes seen on the traces: ">" 0F, "=" 11, "><" 14; a IN 1:2
 *     reaches the walker as code 0C (AND) with the comparisons below it.
 *   - The code generator 08018193 tests that bit (080181B5) and takes a BOOLEAN work place
 *     through 0801C1FE and 0800B6D1. 0800B6D1 first looks for a free work place of the same
 *     type in the list 08008F38 (0800B6D7-0800B703: byte +9 bit 4 clear, same type at +24);
 *     only a new one is given room, through 0800B787 (byte +9 bit 8 clear).
 *   - The allocator 08009570: the new next local address is 08008E48 plus the alignment pad
 *     of 0800CE90 (080095CA); below 14H or above 7FFFFFFH, outside a record (08008E44 = 0,
 *     080095E2), it raises NO MORE SPACE FOR LOCAL DATA-ELEMENTS with no word (descriptor
 *     08009F40, 0800500A: the statement ends). Inside a record no message, and the place is
 *     marked as given room (08009609).
 *   - 08008E48 is 0 at the outer level of a module before any routine (trace of K4P109:
 *     0 + 0 at 080095CA); a routine entered from the module sets it to 14H (080072DF).
 * Measured on G: every comparison statement at the outer level before any routine gets the
 * message after its MISPLACED STATEMENT and, for a statement that is only a value, after
 * the warning (K4P109); none in a record, and the comparison behind the record takes the
 * record's free BOOLEAN place again: no message (K4P110); none after a routine (K4P111).
 * "a + 1", "t AND t =: t": no work place, no message (K4P109 lines 19, 20).
 * PLANC-100 F gives no such message for any of these probes; its allocator is not read.
 * Not read, refused by name: a comparison inside any other kind of operand (an index, a
 * routine's argument, a list), IN with anything but a range, and what else takes a work
 * place through the other callers of 0800B6D1 and 0801C1FE (a CASE selector was seen to).
 * The free list 08008F38 is emptied at a routine's end: the loop from 0800797E passes each
 * head to 08021122 and 0800BCD3 (neither read) until it is 0. It does not matter before the
 * first routine.
 */
static int local_space_inside(parser *p, const fe_node *e);

/* 0: the operand is a constant (a number, TRUE/FALSE, a character, a CONSTANT name); 1: the
 * name of a data element; 2: anything else */
static int local_space_operand(const fe_node *e)
{
    if (!e)
    {
        return 2;
    }
    switch (e->kind)
    {
    case N_INT:
    case N_REAL:
    case N_CHAR:
    case N_BOOL:
        return 0;
    case N_NAME:
        if (e->sym && e->sym->kind == SY_CONST)
        {
            return 0;
        }
        return e->sym && e->sym->kind == SY_VAR ? 1 : 2;
    default:
        return 2;
    }
}

/* A comparison takes a work place when one of its operands is a data element: "a > 1",
 * "a >= b", "r > 1.0", "t = t" (K4P109). Of two constants it takes none: "ka = 2" with ka a
 * CONSTANT and "1 > 2" give no message (probes pre/CSX04, dcl/K4P114). Where G tells the two apart, read
 * in nd500x traces of "1 > 2" and "a > 2" at module level: the operator routine 0801097A
 * (called from the operator loop, e.g. 0800F429) tests the entry (+6) of the first operand
 * (+0EH): kind 2 (bits 0-6 of +4, 080109C0-080109C7) goes on to the second operand (+12H,
 * 080109F9-08010A00), and when that is kind 2 too the operation is worked out while
 * compiling (08010AAF calls 08010CFD, which calls 0800CCF9): the result is a constant, the
 * tree walker 080116EF meets no comparison (08011813 never runs), so no BOOLEAN work place.
 * For "a > 2" the first operand is not kind 2 and its class is not 9 (080109CE-080109D5),
 * so the node stays and the walker marks it. Class 9 there is not read. An operand that is
 * itself worked out ("a + 1 > 2") is not measured: refused by name. */
static int local_space_operands(parser *p, const fe_node *e)
{
    int l = e->nkids == 2 ? local_space_operand(e->kids[0]) : 2;
    int r = e->nkids == 2 ? local_space_operand(e->kids[1]) : 2;
    if (l == 2 || r == 2)
    {
        fe_refuse(p->res, &p->t[e->tok],
                  "a comparison of a worked-out operand at the outer level of a module "
                  "(work place not read)");
        return 0;
    }
    return l == 1 || r == 1;
}

static int local_space_comparison(parser *p, const fe_node *e)
{
    uint32_t i;
    if (!e)
    {
        return 0;
    }
    switch (e->kind)
    {
    case N_INT:
    case N_REAL:
    case N_CHAR:
    case N_STRING:
    case N_BOOL:
    case N_NIL:
    case N_NAME:
    case N_TYPE:
    case N_ERROR:
        return 0;
    case N_BINARY:
        switch (e->op)
        {
        case PLANC_OP_GT:
        case PLANC_OP_LT:
        case PLANC_OP_EQ:
        case PLANC_OP_GE:
        case PLANC_OP_LE:
        case PLANC_OP_NE:
            return local_space_operands(p, e);
        default:
            break;
        }
        break;
    case N_UNARY:
    case N_STORE:
    case N_CHANGE:
        break;
    case N_CALL:
        if (!operator_word_call(e))
        {
            return local_space_inside(p, e);
        }
        if (fe_word_operator(e->sym->key) == PLANC_OP_IN)
        {
            if (e->nkids == 2 && e->kids[1] && e->kids[1]->kind == N_RANGE)
            {
                return 1;
            }
            fe_refuse(p->res, &p->t[e->tok],
                      "IN with no range at the outer level of a module (work place not read)");
            return 0;
        }
        break;
    default:
        return local_space_inside(p, e);
    }
    for (i = 0; i < e->nkids; i++)
    {
        if (local_space_comparison(p, e->kids[i]))
        {
            return 1;
        }
    }
    return 0;
}

/* A comparison inside an operand whose walk is not read: refused by name */
static int local_space_inside(parser *p, const fe_node *e)
{
    uint32_t i;
    for (i = 0; i < e->nkids; i++)
    {
        if (local_space_comparison(p, e->kids[i]))
        {
            fe_refuse(p->res, &p->t[e->tok],
                      "a comparison inside this operand at the outer level of a module "
                      "(work place not read)");
            return 0;
        }
    }
    return 0;
}

/* Called for an expression read at the outer level of a module with no error of its own,
 * at the place where the code generator would make it (after the warning, if any). `at` is
 * the first word of the statement. */
static void local_space_check(parser *p, const fe_node *e, const planc_token *at)
{
    if (p->res->opt.target_machine == 100 || p->local_next_set)
    {
        return;
    }
    if (!local_space_comparison(p, e))
    {
        return;
    }
    if (p->shadow.record)
    {
        p->bool_place = 1; /* 080095E2: no message in a record; 08009609 marks the place */
        return;
    }
    if (p->bool_place)
    {
        return; /* 0800B6D1 takes the free place again, 0800B787 is not called */
    }
    diag_at(p, at, PLANC_SEV_ERROR, PLANC_D_NO_LOCAL_SPACE,
            planc_message_text(PLANC_D_NO_LOCAL_SPACE));
}

/* local_space_check for the expression of a refused statement (misplaced_value). Measured
 * only for one expression that ends its statement; a list of values or a word behind the
 * expression with a comparison in it is refused by name. */
static void misplaced_local_space(parser *p, const fe_node *e, const planc_token *first,
                                  int commas)
{
    if (commas || !is_eos(p))
    {
        if (p->res->opt.target_machine != 100 && !p->local_next_set &&
            local_space_comparison(p, e))
        {
            fe_refuse(p->res, first,
                      "a comparison in a list or before another statement at the outer "
                      "level of a module (work place not read)");
        }
        return;
    }
    local_space_check(p, e, first);
}

static int misplaced_value(parser *p)
{
    const planc_token *first = tk(p);
    fe_node *e;
    int commas = 0;
    int numbers; /* every item of the list so far is a number */

    /* $TARGET-MACHINE is read as the number it stands for: the warning after the error
     * (probe pre/QG10) */
    int target = first->kind == PLANC_TOK_DIRECTIVE && first->sub == PLANC_CMD_TARGET_MACHINE;
    /* "@" too: "@ + 1 RETURN" at the outer level gives MISPLACED STATEMENT "@" and then
     * ILLEGAL DATA TYPE "+" from the expression, nothing more (probes QK21, QK25 line 4) */
    int invalue = first->kind == PLANC_TOK_PUNCT && first->sub == '@';
    /* An operator: the refused statement goes to the expression statement 0800D33C as any
     * other, and the operand reader takes the operator (fe_operand_start, table 0800A55C):
     * "* 2", "/ 2", "+ 2", "><" 2 give ILLEGAL DATA TYPE "<operator>" (parse_operand_op),
     * "- 2" the warning, "++ n" with n not declared yet ILLEGAL SYNTAX "N" (probes dcl/K4P33,
     * K4P49, K4P50, K4P52, K4P54, K4P55; PLANC-100 F the same). */
    int op = first->kind == PLANC_TOK_OP;
    /* a real number is read as a value as an integer one is (probe dcl/K4P98 line 9) */
    int number = first->kind == PLANC_TOK_INT || first->kind == PLANC_TOK_REAL;
    if (first->kind != PLANC_TOK_IDENT && !number && first->kind != PLANC_TOK_STRING &&
        !target && !invalue && !op && !(first->kind == PLANC_TOK_PUNCT && first->sub == '('))
    {
        return 0;
    }
    /* "(1:3)" left over from "INTEGER : n(1:3)" is read as a value too (probe DCL66) */
    if (first->kind == PLANC_TOK_PUNCT || number || first->kind == PLANC_TOK_STRING || target)
    {
        int gave_error;
        const planc_token *saved_stmt = p->stmt;
        p->ranges++;
        p->failed = 0;
        /* "(7,8,9)" here is the bracket operand (0800E47D calls 0800E416 with 0: a "," inside
         * is an operator, 0800F15D); the rule of parse_paren_operand for a statement that
         * starts with "(" in a routine (probes SET01-SET04) is not taken. Trace of the
         * compile of probe dcl/QL16: MISPLACED STATEMENT "(" (08004FAF), then 0800D33C,
         * 0800E47D, five "," operators, the ")" at 0800E493, the warning. */
        if (first->kind == PLANC_TOK_PUNCT && first->sub == '(')
        {
            p->stmt = NULL;
        }
        e = parse_expr(p, 1);
        p->stmt = saved_stmt;
        gave_error = p->failed;
        p->failed = 1;
        p->ranges--;
        if (gave_error && e && tk(p)->kind == PLANC_TOK_EOS)
        {
            /* the expression gave its own error and the expression's catcher (0800E41E)
             * took the statement to its end: no warning. "7 OUTPUT": OUTPUT is a routine
             * word after a value, its parameter list is read by 0800FC5B, which expects "("
             * (trace of probe pre/CSX28: 0800C67E called from 0800FD94, then ILLEGAL SYNTAX
             * from the operand reader 0800F104). */
            return 0;
        }
        /* not after an error of the expression itself: "@ + 1 RETURN" gives ILLEGAL DATA
         * TYPE "+" and nothing for the RETURN (probes QK21, QK25 line 4) */
        if (e && !gave_error && is_kw(p, PLANC_KW_RETURN) && !p->res->routine)
        {
            /* "7 RETURN" before any routine: RETURN after a value is an operator word
             * (0800F2B5); its versions are those of the routine being compiled
             * (08008E7C, 0800F2D7), and with no routine there are none: the version check
             * gives ILLEGAL DATA TYPE with no name (0800A74A; trace of probe pre/CSX22),
             * and stores no value, so no warning (0800D33C) */
            p->failed = 0;
            error_text(p, tk(p), PLANC_D_ILLEGAL_DATA_TYPE,
                       planc_message_head_str(PLANC_D_ILLEGAL_DATA_TYPE));
            return 0;
        }
    }
    else
    {
        p->failed = 0;
        e = parse_expr(p, 1);
        if (p->failed)
        {
            return 0; /* the expression gave its own error (probes DCL65, ENM04) */
        }
        p->failed = 1;
    }
    if (!e)
    {
        return 0;
    }
    /* a comma goes on with another expression of the same statement; a name that is not
     * declared there is ILLEGAL SYNTAX and ends the statement without the warning (probes
     * ENM01, ENM03, ENM05: "x3, x3)" gives the warning and ILLEGAL SYNTAX ")", "x3, zz)"
     * gives ILLEGAL SYNTAX "ZZ" only). A list of numbers goes on past the second comma with
     * no message: the operator loop takes each "," as a binary operator (0800F3D0) and its
     * version check passes (0800F3E3, 0800A1BA; traces of the compiles of probes dcl/QL15
     * and QL16, "1,2,3,4,5,6)" left by a start value). */
    numbers = sv_all_numbers(e);
    while (is_punct(p, ','))
    {
        if (commas++ >= 1 && !numbers)
        {
            /* a list on the left of the second comma: ILLEGAL DATA TYPE "," and nothing else
             * (probe ADP10, "ADDR ia(2,3,4)") */
            p->failed = 0;
            error_named(p, tk(p), PLANC_D_ILLEGAL_DATA_TYPE);
            return 0;
        }
        next(p);
        p->failed = 0;
        if (tk(p)->kind == PLANC_TOK_IDENT && !lookup(p, tk(p)->text))
        {
            error_syntax(p);
            return 0;
        }
        e = parse_expr(p, 1);
        if (!e || p->failed)
        {
            return 0;
        }
        numbers = numbers && sv_all_numbers(e);
        p->failed = 1;
    }
    /* a ")" that closes nothing ends the expression; the statement list reads it as the next
     * statement (probe TYN12: "1:3)" gives the warning, then ILLEGAL SYNTAX ")"). A name
     * behind the expression starts the next statement (probe ENM02: "x3 zz)") */
    /* a number behind the expression starts the next statement too (probes CSX05, CSX10),
     * and so does a run of operator characters that is no operator: "2 ]" gives the warning
     * and the "]" is read as the next statement (PLANC-100 F, the K5 round of 2026-12-11,
     * ":= [1 2]" on an array) */
    if (!is_eos(p) && !is_punct(p, ')') && tk(p)->kind != PLANC_TOK_IDENT &&
        tk(p)->kind != PLANC_TOK_INT && !next_statement_word(p) &&
        !(tk(p)->kind == PLANC_TOK_OP && tk(p)->sub == PLANC_OP_UNKNOWN))
    {
        return 0;
    }
    if ((e->kind == N_STORE || e->kind == N_CHANGE || e->kind == N_CALL || e->kind == N_ERROR ||
         (e->kind == N_UNARY && e->op != PLANC_OP_MINUS)) &&
        !operator_word_call(e))
    {
        misplaced_local_space(p, e, first, commas);
        return 0;
    }
    diag_no_store(p, first);
    misplaced_local_space(p, e, first, commas);
    return is_punct(p, ')') || tk(p)->kind == PLANC_TOK_IDENT || tk(p)->kind == PLANC_TOK_INT ||
           next_statement_word(p) ||
           (tk(p)->kind == PLANC_TOK_OP && tk(p)->sub == PLANC_OP_UNKNOWN);
}

/* A FOR, CASE or WHILE refused before the module, after its MISPLACED STATEMENT. The order
 * check raises the error (08004FAF), the catcher of the module's statement list (08004628)
 * sees parse state 1 or 2 and jumps back behind the call of the order check (0800463A,
 * 0800465A to 08004692) without skipping anything, and the statement's own handler runs all
 * the same (jump table at 08004694). Traces of the probes pre/CSX25 (FOR, 08009B27),
 * pre/CSX26 (CASE, 08009752) and pre/CSX27 (WHILE, 08009D1F). The other statement words
 * there are not measured. Returns 1 when it took the statement. */
static int misplaced_construct(parser *p)
{
    const planc_token *t = tk(p);
    p->failed = 0;
    if (is_kw(p, PLANC_KW_WHILE))
    {
        /* no loop is open (08008E8C zero): WHILE NOT INSIDE LOOP and the error goes out to
         * the module's catcher, which resumes behind the WHILE (08009D2D-08009D3A) */
        error_text(p, t, PLANC_D_WHILE_NOT_IN_LOOP, planc_message_text(PLANC_D_WHILE_NOT_IN_LOOP));
        next(p);
        p->failed = 0;
        return 1;
    }
    if (is_kw(p, PLANC_KW_FOR))
    {
        (void)parse_for_statement(p, t);
        p->failed = 0;
        return 1;
    }
    if (is_kw(p, PLANC_KW_CASE))
    {
        (void)parse_case_statement(p, t);
        p->failed = 0;
        return 1;
    }
    p->failed = 1;
    return 0;
}

/* The statement of the name a failed $CONSTANT put back (CMD21, CST01-CST03), after its
 * MISPLACED STATEMENT. Read in the instruction trace of CMD21: the scanner has no line left
 * and hands the expression reader a token of kind 0x3B, which the reader takes as an
 * operator after the name; what is read next must be an operand (0800E416, 0800F104-
 * 0800F119). The rule is fitted to the four probes: a number, a name or a type word is the
 * operand - then the end of statement gives EXPRESSION DOES NOT STORE A VALUE (CST02: "7"),
 * any other word is ILLEGAL SYNTAX (CMD21: MODULE; CST01: the ":" after INTEGER) - and the
 * rest of the line is dropped. Not verified for other tokens. */
static void after_put_back(parser *p)
{
    const planc_token *o;
    p->dropped_line = 0;
    p->failed = 0; /* the MISPLACED STATEMENT before did not end the line */
    next(p);       /* the name */
    o = tk(p);
    if (!p->put_back_touches)
    {
        /* "$CONSTANT cc = 2" with cc taken, inside a module (probe exp/QF30): nothing of
         * the line is left behind the name. Instruction trace: the expression reader reads
         * the name (0800E416), the operator loop (0800F143-0800F1B0) gets the next line's
         * first word (INTEGER, kind 3), which goes on no operator, so the expression ends
         * there (0800FBE2 puts the word back) and the statement gives EXPRESSION DOES NOT
         * STORE A VALUE (0800D45A-0800D467, through 080050C9) on the line of that word; the
         * word then starts the next statement. With "cc=2" the "=" is left (the case
         * below; measured: the same probe with "cc=2" gives ILLEGAL SYNTAX ":" on line 4).
         * Before the module only "ka=2" is measured (CMD21, CST01-CST03). */
        diag_at(p, o, PLANC_SEV_WARNING, PLANC_D_NO_STORE, planc_message_text(PLANC_D_NO_STORE));
        return;
    }
    if (p->module_read && o->kind == PLANC_TOK_KEYWORD && starts_type(p))
    {
        /* "$CONSTANT cc=2" with cc taken, inside a module, and the next line "INTEGER ARRAY
         * : stack(0:300)" (probe exp/QF44). Instruction trace of PLANC-500 G, the tokens in
         * order: the "=" (kind 3B) is the operator after the name; the operand reader puts
         * INTEGER back (0800E708) and the type reader reads INTEGER and ARRAY (08008149,
         * 08008388); the start-value reader (08008F46) reads ":" where it wants "(" and gives
         * ILLEGAL SYNTAX ":" (0800C777), putting ":" back (0800C738); the operator loop then
         * reads ":" as an operator (0800F143) and the operand reader reads STACK, a name not
         * declared, and gives ILLEGAL SYNTAX "STACK" (0800E46F to 0800F104-0800F119, 08008E2C
         * zero). Nothing more on the line. Only this shape is built: a type word, one or
         * more ARRAY, ":", an unknown name. Any other shape goes on to the rule below. */
        size_t save = p->i;
        int arrays = 0;
        next(p);
        while (is_kw(p, PLANC_KW_ARRAY))
        {
            arrays++;
            next(p);
        }
        if (arrays > 0 && tk(p)->kind == PLANC_TOK_OP && tk(p)->sub == PLANC_OP_COLON &&
            peek1(p)->kind == PLANC_TOK_IDENT && !lookup(p, peek1(p)->text))
        {
            error_syntax(p);
            p->failed = 0;
            next(p);
            error_syntax(p);
            skip_statement(p);
            return;
        }
        p->i = save;
    }
    if (o->kind == PLANC_TOK_INT || o->kind == PLANC_TOK_IDENT ||
        (o->kind == PLANC_TOK_KEYWORD && starts_type(p)))
    {
        next(p);
        if (is_eos(p))
        {
            diag_at(p, o, PLANC_SEV_WARNING, PLANC_D_NO_STORE,
                    planc_message_text(PLANC_D_NO_STORE));
        }
        else
        {
            error_syntax(p);
        }
    }
    else
    {
        /* The word that is not an operand is put back after its ILLEGAL SYNTAX (0800C618 at
         * 08004878 in the trace of CMD21) and the statement list reads it again: a MODULE
         * starts the module (08005169) and nothing more is said about the rest of the file. */
        if (!is_eos(p))
        {
            error_syntax(p);
        }
        return;
    }
    skip_statement(p);
}

/* What parse_module_items does after one item: go on to the common end of the item, take the
 * next item, stop the module, or (inside the helpers) no branch was meant. */
enum
{
    MI_TAIL = 0,
    MI_NEXT = 1,
    MI_STOP = 2,
    MI_NONE = 3
};

/* The start of an item: the end of the file, a malformed token, ENDROUTINE and ENDMODULE, and the
 * statements of a routine an error left. */
static int module_item_head(parser *p, const planc_token *t, int in_module, size_t first_sym)
{
    if (t->kind == PLANC_TOK_EOF)
    {
        shadow_end(p);
        return MI_STOP;
    }
    if (t->kind != PLANC_TOK_ERROR)
    {
        shadow_begin(p, t, -1, 0);
    }
    if (p->rec_list && is_kw(p, PLANC_KW_ENDRECORD) && !p->shadow_refused)
    {
        /* the body of a record: ENDRECORD (kind 2C) passes the order check while the record
         * flag is set (08004E73) and the statement table returns from the list for it
         * (08009344, kind 2C); the record body then takes the word (080087E2) */
        return MI_STOP;
    }
    if (t->kind == PLANC_TOK_ERROR)
    {
        /* a malformed token where a statement starts: the module's catcher
             * (recovery-2026-10-15.md) */
        next(p);
        module_catches(p);
        return MI_NEXT;
    }
    if (routine_left(p) && is_kw(p, PLANC_KW_ENDROUTINE))
    {
        /* the ENDROUTINE of the routine an error left: it closes it (parse state 4
             * to 2, 08004E40) */
        next(p);
        return MI_NEXT;
    }
    if (is_kw(p, PLANC_KW_ENDMODULE))
    {
        if (in_module && !routine_left(p))
        {
            return MI_STOP;
        }
        /* in parse state 4 (a routine left by an error is still open) ENDMODULE is
             * misplaced, and the catcher skips (probe LEX67) */
        error_named(p, t, PLANC_D_MISPLACED);
        if (routine_left(p))
        {
            next(p);
            module_catches(p);
        }
        else
        {
            skip_statement(p);
        }
        return MI_NEXT;
    }
    if (routine_left(p) && !starts_declaration(p))
    {
        /* parse state 4: the statements of the routine an error left are still read
             * as statements, with their messages (probes LEX60, LEX61: "2 =: a" after the
             * chain gets no message). Not measured: whether they see the routine's own
             * names (here the routine's scope is closed already). */
        fe_node *lost = node(p, N_BLOCK);
        add(p, lost, parse_statement(p));
        sym_close_statement(p, first_sym);
        if (tk(p)->kind == PLANC_TOK_ERROR)
        {
            next(p);
            module_catches(p);
        }
        else if (p->failed)
        {
            skip_statement(p);
        }
        return MI_NEXT;
    }
    return MI_TAIL;
}

static void misplaced_import_export(parser *p, const planc_token *t)
{
    /* WHERE IMPORT AND EXPORT MAY STAND (BUGS.md A6, closed 2026-10-12;
             * docs/measurements/frontend-2026-10-12.md section 2): only before the
             * first data-element, routine or main program of the module. After one of
             * those the statement is MISPLACED STATEMENT "IMPORT" / "EXPORT" (probes
             * IMP01 after a data-element, IMP03 after a routine, IMP07 an IMPORT of a
             * routine, IMP08 EXPORT; the chat source CHAT got it twenty-six times,
             * docs/measurements/backend-2026-10-11.md 1.17). TYPE, CONSTANT, EXPORT and
             * other IMPORT statements in front of it are fine (IMP02, IMP06).
             * After MISPLACED STATEMENT "EXPORT" the real compiler gives one more
             * message for the name (IMP08, BUGS.md B2).
             * Not measured: whether a predeclaration ("name ?") counts as the first
             * data declaration - here it does - and PLANC-100. */
    error_named(p, t, PLANC_D_MISPLACED);
    if (p->shadow_tok == t && p->shadow_state <= FE_STATE_DECLS && p->sc->kind == SC_MODULE)
    {
        /* In parse state 1 or 2 the module's catcher (08004628) returns at once after the
         * MISPLACED STATEMENT (0800463A) and the list sends the word through its table all
         * the same (08004692): IMPORT to its reader 08005B13, EXPORT to 08005D6C, which read
         * the statement as in the head. Measured (equal on PLANC-100 F): IMP01, IMP03, IMP07
         * (an IMPORT of new names, no more message), IMP08, MS13 (EXPORT of a data-element
         * declared before it: the reader's ILLEGAL SYNTAX "<name>", parse_export), K4P206
         * (the IMPORT of an exported name: ILLEGAL SYNTAX "E1", then ILLEGAL TO EXPORT at the
         * ENDMODULE), K4P230, K4P211, K4P212, K4P214 (inside a module read
         * on after MISPLACED STATEMENT "MODULE": the EXPORT takes the name with no message;
         * the IMPORT name goes out at the inner ENDMODULE and is ILLEGAL TO IMPORT at the
         * outermost one). */
        fe_node *lost = node(p, N_BLOCK);
        p->failed = 0;
        if (is_kw(p, PLANC_KW_IMPORT))
        {
            parse_import(p, lost);
        }
        else
        {
            parse_export(p, lost);
        }
        if (p->failed)
        {
            skip_statement(p);
        }
        return;
    }
    if (is_kw(p, PLANC_KW_EXPORT) && peek1(p)->kind == PLANC_TOK_IDENT)
    {
        /* ... and behind a misplaced EXPORT the name that follows is ILLEGAL
                 * SYNTAX "name", on the same line (probes IMP08 "EXPORT n", MS13 "EXPORT
                 * a"; BUGS.md B2 and B8 row 2). A misplaced IMPORT has no second message
                 * (IMP01, IMP03, IMP07). */
        next(p);
        p->failed = 0;
        error_syntax(p);
    }
    skip_statement(p);
}

static int parse_program_item(parser *p, fe_node *parent)
{
    /* A main program without INISTACK: parse_statements gives the real
             * compiler's INISTACK INVOCATION MISSING. */
    fe_type *rt = new_type(p, TY_ROUTINE);
    p->sc->data_seen = 1;
    rt->in = rt->out = &p->ty_void;
    rt->mods = MOD_MAIN;
    next(p);
    if (!is_op(p, PLANC_OP_COLON) && (tk(p)->kind == PLANC_TOK_KEYWORD || is_punct(p, '(')))
    {
        /*
                 * A TYPE OR A PARAMETER LIST BETWEEN PROGRAM AND THE COLON
                 *
                 * Rule: EXPECTS ":" ILLEGAL SYNTAX "<word>", then the word where the colon
                 *   should be is taken as the name of the program - the word PROGRAM
                 *   itself when it is "(" - and as it is a name in use, the ERROR
                 *   IDENTIFIER ALREADY SPECIFIED/DECLARED "<that name>"; the heading is
                 *   dropped, so the body stands at the outer level of the module: its
                 *   INISTACK, its statements and its ENDROUTINE are MISPLACED STATEMENT.
                 * Evidence: PLANC-500 G, tests/oracle/dcl MPG02 "PROGRAM (INTEGER) :
                 *   main(k)" (names PROGRAM), MPG03 "PROGRAM INTEGER, INTEGER : main"
                 *   (INTEGER), MPG04 and MPG05 "PROGRAM VOID, VOID ..." (VOID); BUGS.md B2.
                 *   Not measured: a plain name there ("PROGRAM main").
                 */
        const planc_token *w = tk(p);
        char buf[200];
        error_expects(p, ":");
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 0,
                          is_punct(p, '(') ? "PROGRAM" : tok_name(w), NULL);
        p->failed = 0;
        error_text(p, w, PLANC_D_ALREADY_DECLARED, buf);
        skip_statement(p);
        return MI_NEXT;
    }
    expect_op(p, PLANC_OP_COLON);
    if (!p->failed)
    {
        parse_routine(p, parent, rt, 0);
    }
    return MI_TAIL;
}

static int module_item_keyword(parser *p, fe_node *parent, const planc_token *t, int in_module)
{
    if (is_kw(p, PLANC_KW_MODULE))
    {
        /* The order check refuses the word (parse state 2 after an unknown-name
             * declaration, CMD08) and says MISPLACED STATEMENT, and the module handler
             * (08005169) runs all the same: the instruction trace of CMD08 goes from the
             * message (08004FAF) through 0800468C and 080047CE to 08005169 and reads the
             * module's name and body with no further message. */
        if (p->shadow_refused)
        {
            error_named(p, t, PLANC_D_MISPLACED);
            p->failed = 0;
        }
        parse_module(p, parent);
        return MI_TAIL;
    }
    if (is_kw(p, PLANC_KW_TYPE))
    {
        parse_typedef(p, parent);
        return MI_TAIL;
    }
    if (is_kw(p, PLANC_KW_CONSTANT))
    {
        parse_constant(p, parent);
        if (!p->failed && colon_left(p))
        {
            /* After a name the CONSTANT routine (0800614B) calls 0800C786 with kind 2F: a
             * word that is not "," is put back (0800C618) and 0800C67E expects the end of
             * the statement, which gives ILLEGAL SYNTAX for that word and leaves it. The
             * module's catcher skips nothing, so the word then starts the next statement
             * (module_item_tail) and gets ILLEGAL SYNTAX once more. Probe pre/QG10,
             * "CONSTANT c := $TARGET-MACHINE": ILLEGAL SYNTAX ":=" twice, MISPLACED
             * STATEMENT "", the warning. Only ":" and ":=" are taken here: the
             * statement made of another word left there is not measured. */
            error_syntax(p);
            p->failed = 0;
            p->decl_left = 1;
        }
        return MI_TAIL;
    }
    if (!in_module && p->shadow_refused)
    {
        error_named(p, t, PLANC_D_MISPLACED);
        if (p->dropped_line)
        {
            after_put_back(p);
        }
        else if (misplaced_construct(p))
        {
        }
        else if (!misplaced_value(p))
        {
            if (is_kw(p, PLANC_KW_ELSE) || is_kw(p, PLANC_KW_ENDIF))
            {
                /* ELSE and ENDIF with no construct open: MISPLACED STATEMENT, then
                 * ILLEGAL SYNTAX with the word (08004848, statement table; probes CSX23
                 * and CSX24 behind "7"). The other closing words are not measured. */
                p->failed = 0;
                error_syntax(p);
            }
            /* before the module the refused statement is read as an expression too:
                 * the warning, and what stands behind it is the next statement (probes
                 * CSX01, CSX04, CSX05, CSX10; plain "7" and "7 7", probes CSX11, CSX12;
                 * docs/measurements/csx-constant-name-2026-10-19.md) */
            skip_statement(p);
        }
        return MI_NEXT;
    }
    if ((is_kw(p, PLANC_KW_IMPORT) || is_kw(p, PLANC_KW_EXPORT)) && p->shadow_refused)
    {
        misplaced_import_export(p, t);
        return MI_NEXT;
    }
    if (is_kw(p, PLANC_KW_IMPORT))
    {
        parse_import(p, parent);
        return MI_TAIL;
    }
    if (is_kw(p, PLANC_KW_EXPORT))
    {
        parse_export(p, parent);
        return MI_TAIL;
    }
    if (is_kw(p, PLANC_KW_PROGRAM))
    { /* PROGRAM : name ... ENDROUTINE (M-009) */
        return parse_program_item(p, parent);
    }
    if (is_kw(p, PLANC_KW_LABEL))
    {
        /* LABEL is a declaration of class LABEL: the order check allows it in parse state 3
         * only (08004D6E), which the outer level of a module never is, so it refuses it
         * there - MISPLACED STATEMENT "LABEL", the rest of the statement skipped (probe
         * DCL24). Where the check lets it through, the real LABEL declaration reader is not
         * read: refused by name. */
        if (order_verdict(p, t) == 1)
        {
            error_named(p, t, PLANC_D_MISPLACED);
        }
        else
        {
            fe_refuse(p->res, t,
                      "LABEL where the order check allows it (the declaration reader is not "
                      "read, plan K4)");
        }
        skip_statement(p);
        return MI_NEXT;
    }
    return MI_NONE;
}

/* The readers the statement table 08009344 sends the statement words to (08004746-080047BD). */
static int misplaced_reader(unsigned target)
{
    return target == 0x0800960E || target == 0x08009752 || target == 0x08009B27 ||
           target == 0x08009C66 || target == 0x08009D1F || target == 0x08009FCA ||
           target == 0x0800A029 || target == 0x0800A060;
}

/* The statement was refused at the outer level of a module (MISPLACED STATEMENT). */
static void misplaced_statement(parser *p, const planc_token *t)
{
    error_named(p, t, PLANC_D_MISPLACED);
    if (p->dropped_line)
    {
        after_put_back(p);
        return;
    }
    if (misplaced_value(p))
    {
        return; /* the ")" starts the next statement */
    }
    if (p->shadow_tok == t && p->shadow_state <= FE_STATE_DECLS &&
        fe_statement_route(p->shadow_kind).route == FE_ROUTE_ILLEGAL_SYNTAX)
    {
        /* In parse state 1 or 2 the catcher of the list (08004628: state <= 2 at 0800463A)
         * returns at once after the MISPLACED STATEMENT, and the list sends the word through
         * its table all the same (08004692). A kind the table sends to 08004848 gets ILLEGAL
         * SYNTAX (raised through 0800500A; the same catcher returns again); the word is gone,
         * the ends of statement behind it are read (08004863 to 08004876) and the next word
         * starts the next statement (put back at 08004878, list again at 08004662). Probe
         * dcl/K4P14 line 11: ENDIF after the routine was closed. */
        p->failed = 0;
        error_syntax(p);
        next(p);
        return;
    }
    if (t->kind == PLANC_TOK_KEYWORD && p->shadow_tok == t &&
        p->shadow_state <= FE_STATE_DECLS &&
        misplaced_reader(fe_statement_route(shadow_statement_word(t)).target))
    {
        /* The same in parse state 1 or 2 for a statement word: the catcher 08004628 returns
         * at 0800463A after the MISPLACED STATEMENT, the list goes on at 08004692 and the
         * table 08009344 sends the word to its reader (08004746-080047BD: IF 0800960E, CASE
         * 08009752, FOR 08009B27, DO 08009C66, WHILE 08009D1F, GO 08009FCA, ASSERT
         * 0800A029, ON 0800A060), which reads the statement as in a body (probes dcl/K4P104,
         * K4P105, K4P106). */
        fe_node *lost = node(p, N_BLOCK);
        if (is_kw(p, PLANC_KW_WHILE) && !p->loops)
        {
            /* no loop open: WHILE NOT INSIDE LOOP, and the next statement starts behind the
             * WHILE (08009D2D-08009D3A; the catcher returns in state 1 or 2) */
            (void)misplaced_construct(p);
            return;
        }
        p->failed = 0;
        add(p, lost, parse_statement(p));
        if (tk(p)->kind == PLANC_TOK_ERROR)
        {
            next(p);
            module_catches(p);
        }
        else if (p->failed)
        {
            skip_statement(p);
        }
        return;
    }
    /* The real compiler parses the refused statement as an expression statement
             * all the same (0800D33C). A malformed token in it raises the error there: the
             * expression's catcher skips from it to an end word or the end of statement and
             * leaves that, and the statement's catcher (0800D344) ends the statement
             * (tutorial T0209: "1 =: count_" - the ENDROUTINE on the next line is then
             * MISPLACED STATEMENT "ENDROUTINE"). */
    while (!is_eos(p) && tk(p)->kind != PLANC_TOK_ERROR)
    {
        next(p);
    }
    if (tk(p)->kind == PLANC_TOK_ERROR)
    {
        expression_catcher_skip(p);
        return;
    }
    skip_statement(p);
}

/* A declared TYPE name alone on a line at the outer level of a module ("TYPE t = INTEGER", then
 * "t"): the statement list gets symbol kind 3 (a type), puts it back (0800469A) and, the parse
 * state not being 4 (080046A8), reads a declaration (080063D4), not an expression: EXPECTS ":"
 * ILLEGAL SYNTAX "END OF STATEMENT" and the warning IDENTIFIER ALREADY SPECIFIED/DECLARED "END
 * OF STATEMENT". Trace of "t" on line 3 of such a module (the same two messages); the same after
 * "$KILL t" of a TYPE, which gives UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME and leaves the
 * name for the next statement (probe exp/QJ06). The kind decides, not the word behind the name:
 * "address = nd := (20, 10)" with a record type ADDRESS goes the same way as "INTEGER = nd":
 * EXPECTS ":" ILLEGAL SYNTAX "=", the "=" is the declared name (the warning), and ND starts the
 * next statement (probe dcl/QN03, the same 8 messages on PLANC-500 G and PLANC-100 F; BUGS.md
 * B15). Only the outer level of a module is measured; parse state 4 is not taken here. */
static int type_name_statement(parser *p)
{
    const fe_sym *y;
    if (tk(p)->kind != PLANC_TOK_IDENT || p->shadow.state == FE_STATE_STATEMENTS)
    {
        return 0;
    }
    y = lookup(p, tk(p)->text);
    return y && y->kind == SY_TYPE;
}

static int module_item_other(parser *p, fe_node *parent, const planc_token *t)
{
    if (t->kind == PLANC_TOK_OP && (t->sub == PLANC_OP_EQ || (t->sub == PLANC_OP_COLON && p->resume)))
    {
        /* "=" where a statement should start: only the "=" is dropped and what
             * follows is read as the next statement. Seen after CONSTANT and TYPE with a
             * name that is taken - "CONSTANT x1 = 3" is the error for the name, then
             * ILLEGAL SYNTAX "=", then MISPLACED STATEMENT "" for the 3 (probes DCL42,
             * DCL62). The same for ":" behind the ")" that a REAL PRECISION with a value
             * that is not constant leaves unread (probe RD51 lines 10 and 11: ILLEGAL
             * SYNTAX ":", then the name behind it starts the next statement). Other
             * operators in this place are not measured. */
        error_syntax(p);
        next(p);
        return MI_NEXT;
    }
    {
        /* The statement table (08009344) on the kind of the first word: 01, 03, 0F, 10 and 12
         * go to 0800469A, which puts the word back and, the parse state not being 4
         * (080046A8), calls the declaration 080063D4 - whatever follows the word. Its type
         * reader 08008130 takes a kind 01 (a name not declared, or a run that is no operator)
         * as the type of an unknown declaration (unknown_type_statement below, unless a ":"
         * or POINTER behind it makes it the declaration with the unknown type). */
        int klass;
        int kind = shadow_kind(p, t, &klass);
        if (fe_statement_route(kind).route == FE_ROUTE_EXPR_OR_DECL &&
            p->shadow.state != FE_STATE_STATEMENTS && (kind != 0x01 || starts_declaration(p)))
        {
            p->sc->data_seen = 1; /* IMPORT is misplaced from here on */
            parse_decl_statement(p, parent);
            p->decl_left = !p->failed && colon_left(p);
            p->decl_done = !p->failed && !p->decl_left;
            return MI_TAIL;
        }
    }
    if (starts_declaration(p) || type_name_statement(p))
    {
        fe_refuse(p->res, t,
                  "a declaration at the outer level of a module whose first word the statement "
                  "table does not send to the declaration (plan K4)");
        skip_statement(p);
        return MI_NEXT;
    }
    if ((t->kind == PLANC_TOK_IDENT && !lookup(p, t->text) && predeclared_kind(p, t) != FE_KIND_TYPEOF) ||
        (t->kind == PLANC_TOK_OP && t->sub == PLANC_OP_UNKNOWN))
    {
        /*
             * A run of operator characters that is no operator ("[", "]") is read the same
             * way as a name that is not declared: NOT PREVIOUSLY DECLARED "[" and the rest
             * below (PLANC-100 F, the K5 round of 2026-12-11: a line "[1,2,3]", "[qa, qb] :
             * qc", "] , INTEGER : zq" and "[INTEGER : qd]" at the outer level of a module;
             * PLANC-500 G and F give the same nine messages for DCL05, where the "[" is
             * left by a start value, declare_init).
             *
             * A NAME THAT IS NOT DECLARED, ALONE ON A LINE AT THE OUTER LEVEL OF A MODULE
             *
             * Rule: it is read as the type of a declaration that is not known - NOT
             *   PREVIOUSLY DECLARED "name" - with the colon and the name missing: EXPECTS
             *   ":" ILLEGAL SYNTAX "END OF STATEMENT", and the warning IDENTIFIER ALREADY
             *   SPECIFIED/DECLARED "END OF STATEMENT"; all three on the line of the name.
             * Evidence: PLANC-500 G, tests/oracle/dcl RB02 line 5 ("nosuch" before any
             *   routine) and RB01 line 11 ("inner" behind a routine, BUGS.md B7). A name
             *   that IS declared gets MISPLACED STATEMENT and EXPRESSION DOES NOT STORE A
             *   VALUE (RB03, the branch below). The same three messages when a keyword
             *   follows the name, the second and third naming it: tests/oracle/be LR03
             *   line 11, "x RETURN" - EXPECTS ":" ILLEGAL SYNTAX "RETURN". Not measured:
             *   such a name inside a routine, and other tokens behind it.
             */
        unknown_type_statement(p);
        return MI_NEXT;
    }
    if (!p->shadow_refused && fe_statement_route(p->shadow_kind).route == FE_ROUTE_ILLEGAL_SYNTAX)
    {
        /* the order check lets the word through and the statement table sends its kind to
             * ILLEGAL SYNTAX (08004848): a ":" that starts a statement (probe MAC01 line 12,
             * ": i,j" left alone by the macro) */
        error_syntax(p);
        next(p); /* only the word goes; the module's catcher (state 1 or 2)
                                           skips nothing (MAC01: "i,j" is read after the colon) */
        module_catches(p);
        return MI_NEXT;
    }
    if (order_verdict(p, t) == 1)
    {
        /* the order check refused the statement (08004F9B): MISPLACED STATEMENT */
        misplaced_statement(p, t);
        return MI_NEXT;
    }
    /* The order check let the statement through (or did not run on it), and none of the
     * branches above took it: the real compiler then sends it through the statement table
     * (08004694), which is not built for this word (plan K4). Refused by name, not guessed. */
    fe_refuse(p->res, t,
              "a statement at the outer level of a module that the order check allows and no "
              "branch of the parser reads (plan K4)");
    skip_statement(p);
    return MI_NEXT;
}

/* The end of an item that was parsed: the recovery after a routine or a malformed token. */
static void module_item_tail(parser *p, size_t first_sym)
{
    int decl_done = p->decl_done;
    p->decl_done = 0;
    sym_close_statement(p, first_sym);
    if (p->ended_in_record)
    {
        return; /* code 3 from an ENDMODULE in a record body: no recovery, the list returns */
    }
    if (decl_done)
    {
        /* A declaration that ended with no error ends where its form ends; the module's
         * list goes on with no end of statement needed (08004863-08004886: words of kind
         * 2F are read and the next one is put back), so any word behind it on the line
         * starts the next statement, with no message for the declaration. Probes dcl/K4P94
         * (module level: "INTEGER : a 5" gives MISPLACED STATEMENT "" and EXPRESSION DOES
         * NOT STORE A VALUE, "INTEGER : d INTEGER : e" nothing, "INTEGER : c ENDRECORD"
         * MISPLACED STATEMENT "ENDRECORD"), K4P95 (the same in a record body, where
         * ENDRECORD ends the record), ROL02; PLANC-100 F the same (tests/oracle100-fe K4P94,
         * K4P95). Inside a routine the statement list does the same (stmt_list_after;
         * K4P85). */
        return;
    }
    if (p->decl_left)
    {
        /* The declaration ended at a ":" or ":=" behind a name: that word starts the next
         * statement, gets ILLEGAL SYNTAX and only it is dropped, as a ":" that starts a
         * statement does (probe MAC01); what follows is read as the next statement.
         * Probes dcl/QD07 ("r1:5": ILLEGAL SYNTAX ":", MISPLACED STATEMENT "" and
         * EXPRESSION DOES NOT STORE A VALUE for the 5), dcl/QD29 ("i2 = i1 := 3", the same
         * with ":="), pre/QG10 (after CONSTANT). Other words left there are not measured
         * and still go to the ILLEGAL SYNTAX below, which skips the statement. */
        p->decl_left = 0;
        error_syntax(p);
        next(p);
        p->failed = 0;
        return;
    }
    if (p->resume)
    {
        if (p->resume == 2 && !is_eos(p))
        {
            error_syntax(p);
            p->failed = 0;
        }
        p->resume = 0;
        return;
    }
    if (p->escape)
    {
        /* a routine was left by the error of a malformed token and its declaration
             * catcher passed it on: the module is in parse state 3 or 4 until an
             * ENDROUTINE, and its catcher skips */
        p->escape = 0;
        module_catches(p);
        return;
    }
    if (tk(p)->kind == PLANC_TOK_ERROR)
    {
        /* the declaration stopped at a malformed token: its catcher (080063DC) skips
             * to the end of statement and passes the error on to the module's */
        next(p);
        catcher_skip(p, 0); /* a second one met here: the module's catcher skips on
                                       from behind it */
        module_catches(p);
        return;
    }
    if (p->failed)
    {
        skip_statement(p);
        return;
    }
    if (is_punct(p, '('))
    {
        /* probe DCL66 line 6, "INTEGER : n(1:3)": the declaration ends at the name
             * (no ARRAY word, so parse_declaration reads no bounds) and "(1:3)" is the
             * next statement, with nothing between them. The loop meets the "(" next
             * and gives MISPLACED STATEMENT "(" and, through misplaced_value, the
             * warning EXPRESSION DOES NOT STORE A VALUE - the real compiler's two
             * messages. Without this line the "(" would be ILLEGAL SYNTAX below. */
        return;
    }
    if (!is_eos(p) && !p->eos_back && p->endroutine_next == p->i + 1)
    {
        /* Probe QR02, "ENDROUTINE main": PLANC-500 G gives MISPLACED STATEMENT "MAIN"
         * only. The ENDROUTINE word ends the routine at once (statement table `08009344`,
         * kind 2D: `08007863`, then return), so what follows it on the line is the next
         * statement, read with nothing between, and the order check judges it. */
        return;
    }
    if (!is_eos(p))
    {
        error_syntax(p);
        skip_statement(p);
        return;
    }
}

/* What may stand at the outer level of a module, and at file level before any module
 * (M-004, M-007, M-032). */
static void parse_module_items(parser *p, fe_node *parent, int in_module)
{
    for (;;)
    {
        const planc_token *t;
        size_t first_sym;
        int r;
        qualifiers_said(p); /* those of the statement before (parse_var_operand) */
        if (p->ended_in_record)
        {
            return; /* the catcher 08004628 passes a code other than 0 up (retk, 08004632) */
        }
        separators(p);
        p->failed = 0;
        t = tk(p);
        p->stmt = t; /* for the tools: sym_record */
        first_sym = p->res->nsymrecs;
        r = module_item_head(p, t, in_module, first_sym);
        if (r == MI_STOP)
        {
            return;
        }
        if (r == MI_NEXT)
        {
            continue;
        }
        r = module_item_keyword(p, parent, t, in_module);
        if (r == MI_NONE)
        {
            r = module_item_other(p, parent, t);
        }
        if (r == MI_NEXT)
        {
            continue;
        }
        module_item_tail(p, first_sym);
    }
}

/* The name after MODULE: looked up, not declared (BUGS.md A6). Returns the index of the
 * module's entry for the tools. */
static int32_t module_name(parser *p)
{
    int32_t sym_index = -1;

    const planc_token *name = tk(p);
    if (name->kind == PLANC_TOK_KEYWORD || lookup(p, name->text))
    {
        char buf[120];
        char key[PLANC_IDENT_SIGNIFICANT + 1];
        make_key(key, name->text);
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 0, key, NULL);
        diag_at(p, name, PLANC_SEV_ERROR, PLANC_D_ALREADY_DECLARED, buf);
        p->module_broken = 1;
    }
    if (!p->module_broken)
    {
        p->shadow.level++; /* the real MODULE statement stops at the error (MOD01) */
    }
    /* for the tools: a module has no symbol in the compiler; it has an entry */
    sym_index = sym_record(p, tk(p), PLANC_SYM_MODULE, NULL);
    next(p);
    if (sym_index >= 0)
    {
        fe_symrec *sr = &p->res->symrecs[sym_index];
        uint32_t end = prev_token_end(p, sr->info.file);
        sr->block = 1;
        sr->head_length = end > sr->info.decl_offset ? end - sr->info.decl_offset : 0;
    }
    return sym_index;
}

/* At the end of a module: the names whose declaration failed are named once more. */
static void late_undeclared_names(parser *p)
{
    /* The names whose declaration failed for want of bounds are named once more
     * when the module ends, as names that were never declared - a warning (probe
     * DCL66: NOT PREVIOUSLY DECLARED "ZZ" and "M3" on the line of the ENDMODULE).
     * The same for a data-element predeclared with ? and never declared (probe QD41:
     * `INTEGER : y?`, the warning on the ENDMODULE line). Read: ENDMODULE `080053FF`
     * walks the module's hash chains; an entry of kind 4 with flag byte +9 bits 1 and 3
     * clear and bit 0 set gets NOT PREVIOUSLY DECLARED (`08005600`-`08005626`, descriptor
     * `080098E0`, a warning). A predeclared routine never declared is not measured and
     * left out; the order of several names is not read (here: declaration order). */
    const fe_sym *late[64]; /* our own limit: the 65th such name of one module is not
                               named again */
    const fe_sym *y;
    int n = 0;
    for (y = p->sc->syms; y; y = y->next)
    {
        if ((y->pending == 2 || y->end_lost || (y->pending == 1 && y->kind == SY_VAR && !y->import_taken)) &&
            n < 64)
        {
            late[n++] = y;
        }
    }
    while (n-- > 0)
    { /* the scope lists the newest first */
        char buf[120];
        planc_message_put(PLANC_D_NOT_DECLARED, buf, sizeof buf, 0, late[n]->key, NULL);
        diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_NOT_DECLARED, buf);
    }
}

/* Takes y out of the name list *list; returns 1 when it was there. */
static int unlink_sym(fe_sym **list, const fe_sym *y)
{
    fe_sym **at;
    for (at = list; *at; at = &(*at)->next)
    {
        if (*at == y)
        {
            *at = y->next;
            return 1;
        }
    }
    return 0;
}

/* At the end of a module: the warnings for the names of its EXPORT, in the order they were
 * exported. */
static void exports_not_declared(parser *p, int32_t sym_index)
{
    /* PLANC-500 G, ENDMODULE 080053FF, the loop 080054CF-08005552 over the module's EXPORT
     * list (+20 of the module entry, next at +14): each name is looked up in the module's own
     * table (0800BD99); then
     *   not found                        IDENTIFIER IN EXPORT, BUT NO DECLARATION (08005537,
     *                                    descriptor 080098D4; an inner module's name does not
     *                                    count: probes EXQ01-EXQ05, K4P188, tutorial T1403);
     *   kind 4 or 2 with flag 8 of +9    no message (a data-element or routine declared here:
     *                                    EXS05, K4P184);
     *   any other entry                  ILLEGAL TO EXPORT THIS IDENTIFIER (0800551A,
     *                                    descriptor 080098A0): a TYPE (K4P181, QR20), a
     *                                    CONSTANT (K4P182), a name of this module's IMPORT
     *                                    (K4P183, K4P191; a routine: K4P208), an outer module's IMPORT name taken
     *                                    by this EXPORT and not declared (K4P202).
     * All warnings, on the ENDMODULE line, the same on PLANC-100 F. What flag 8 is in G was
     * not read; the forms above are the measured ones. A data-element predeclared with ? and
     * never declared, and the other kinds (label, enumeration value, macro), are not measured
     * and are refused by name. */
    const planc_result *res = p->res;
    size_t k;
    for (k = 0; k < res->nexports; k++)
    {
        char buf[160];
        fe_sym *y;
        planc_diag_id id;
        if (res->exports[k].module != sym_index)
        {
            continue;
        }
        y = find_in(p->sc->syms, res->exports[k].key);
        if (!y)
        {
            id = PLANC_D_EXPORT_NOT_DECLARED;
        }
        else if (y->import_taken == 2)
        {
            snprintf(buf, sizeof buf,
                     "EXPORT of \"%s\", an IMPORT name the module around had (not measured)",
                     y->key);
            fe_refuse(p->res, tk(p), buf);
            continue;
        }
        else if (y->import_taken)
        {
            if (!y->pending)
            {
                continue; /* declared in this module after it was taken (K4P199) */
            }
            id = PLANC_D_EXPORT_ILLEGAL; /* K4P202 */
        }
        else if (y->kind == SY_TYPE || y->kind == SY_CONST ||
                 ((y->kind == SY_VAR || y->kind == SY_ROUTINE) && y->import_depth > 0))
        {
            id = PLANC_D_EXPORT_ILLEGAL;
        }
        else if ((y->kind == SY_VAR || y->kind == SY_ROUTINE) && !y->pending)
        {
            continue;
        }
        else
        {
            snprintf(buf, sizeof buf,
                     "EXPORT of \"%s\", a name of a kind not measured for EXPORT", y->key);
            fe_refuse(p->res, tk(p), buf);
            continue;
        }
        planc_message_put(id, buf, sizeof buf, 0, res->exports[k].key, NULL);
        diag_at(p, tk(p), PLANC_SEV_WARNING, id, buf);
    }
}

/* The head of an inner module ends: its own IMPORT names meet the names of the module around it. */
static void import_meets_outer(parser *p, const planc_token *t, scope *up)
{
    /* PLANC-500 G 08004A4B, the first loop (08004A5C-08004B6C), before the EXPORT loop: every
     * entry of this module's table (128 buckets) in the IMPORT state (+4 bits 16-18 = 4) of
     * this module's level (+4 bits 23-27 = 08008E30) is looked up in the table of the module
     * around (0800BD99 with +1C of 08008E0C). When it is there, 08005819 compares the two:
     * no message when both are data-elements (kind 4) of one type (0800AE7A, 0800578F), or
     * both constants (kind 2) of class 4 or 5 with the same value (08005859-080058AB); in
     * every other case the WARNING CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT
     * "<name>" (descriptor 0800991C, through 080050C9) and the outer entry takes the inner
     * one's type word (+14, 080058C1-080058C7). Then the inner entry is taken out and
     * thrown away (0800BD40, 0800BC29) and the outer entry is moved into this module's
     * table (0800BD40, 0800BCD3).
     * Measured (equal on PLANC-100 F): on the line of the first statement behind the head
     * (K4P209: the ENDMODULE; K4P229: a declaration), an outer IMPORT INTEGER against an inner
     * IMPORT REAL (K4P209) or a CONSTANT (K4P213) gives it, INTEGER against INTEGER does not
     * (K4P210, K4P229 for the second name); after it the outer name has the inner type: a
     * REAL stored into it in the outer module has no message (K4P225; with no inner IMPORT
     * the same store is ILLEGAL DATA TYPE, K4P226). An inner declaration of the name before
     * this point does not look in the outer table (declare_find_old). Refused by name: two
     * names that both get the message (G gives them in its bucket order), a routine, two
     * data-elements whose types differ in more than their kind; and the outer entry when it
     * is not an IMPORT of the module around: G moves it into the inner table and the inner
     * ENDMODULE throws a non-IMPORT entry away (0800562D), yet the outer name still has no
     * message behind the inner module (K4P224) - how is not read; here it stays where it was. */
    fe_sym *list[64]; /* our own limit: names after the 64th are not followed */
    fe_sym *y;
    int n = 0;
    int said = 0;
    for (y = p->sc->syms; y; y = y->next)
    {
        if ((y->kind == SY_VAR || y->kind == SY_ROUTINE) && y->import_depth == p->modules_open &&
            !y->import_taken && n < 64)
        {
            list[n++] = y;
        }
    }
    while (n-- > 0)
    {
        fe_sym *o;
        int conflict;
        y = list[n]; /* the oldest first: the order of the IMPORT */
        o = find_in(up->syms, y->key);
        if (!o)
        {
            continue;
        }
        if (y->kind != SY_VAR)
        {
            fe_refuse(p->res, t, "an IMPORT routine of an inner module that the module around has "
                                 "(not measured)");
            continue;
        }
        conflict = o->kind != SY_VAR;
        if (!conflict && !predeclared_same_type(p->lay, o->type, y->type))
        {
            if (!o->type || !y->type || o->type->kind == y->type->kind)
            {
                fe_refuse(p->res, t,
                          "an IMPORT name of an inner module whose type differs from the outer "
                          "one's in more than its kind (not measured)");
                continue;
            }
            conflict = 1;
        }
        if (conflict)
        {
            char buf[160];
            if (said++)
            {
                fe_refuse(p->res, t,
                          "two CONFLICTING DATA TYPES messages at one module head (their order "
                          "is G's bucket order, not built)");
            }
            planc_message_put(PLANC_D_IMPORT_CONFLICT, buf, sizeof buf, 0, y->key, NULL);
            diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_IMPORT_CONFLICT, buf);
            if (o->kind == SY_VAR)
            {
                o->type = y->type; /* 080058C1: the outer entry takes the inner type word */
            }
        }
        unlink_sym(&p->sc->syms, y);
        if (o->kind == SY_VAR && o->import_depth > 0 && !o->pending && unlink_sym(&up->syms, o))
        {
            /* back into the outer table at the inner ENDMODULE (module_end_imports) */
            o->next = p->sc->syms;
            p->sc->syms = o;
            o->import_taken = 2; /* 2: taken by the inner IMPORT (exports_not_declared) */
        }
        else
        {
            fe_refuse(p->res, t,
                      "an IMPORT name of an inner module that the module around has as no "
                      "IMPORT of its own (what becomes of the outer entry is not read)");
        }
    }
}

/* The head of an inner module ends: its EXPORT takes the IMPORT names of the module around it. */
static void export_outer_imports(parser *p, const planc_token *t)
{
    /* PLANC-500 G 08004A4B, called from the order check (08005002) when the parse state
     * leaves the module head (08004FB6-08004FCB) in a module that is not the outermost
     * (08008E30 not 1, 08004FD5) and outside a record (08008E44, 08004FCD). The loop
     * 08004B73-08004C03 goes over the module's EXPORT list in order; each name is looked up
     * in the table of the module around it (0800BD99 with +1C of 08008E0C). An entry of an
     * outer level (+4 bits 23-27 below the export's, 08004BAF) in the IMPORT state (+4 bits
     * 16-18 = 4, 08004BB3) gets the warning EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE
     * "<name>" (descriptor 08009674) and is moved into this module's table (0800BD40,
     * 0800BCD3) in state 5. Measured (probes dcl/K4P199-K4P204, equal on PLANC-100 F): the
     * warning is on the line of the first statement behind the head (K4P200: not the
     * declaration of the name) or of the ENDMODULE (K4P202), in EXPORT order (K4P203); a
     * later declaration of the name with the same type has no message (K4P199), with another
     * type IDENTIFIER ALREADY SPECIFIED/DECLARED (K4P204), as a data-element predeclared with
     * ? (declare_how); never declared, ILLEGAL TO EXPORT at the ENDMODULE (K4P202). Here the
     * entry is moved with pending = 1 for that. Only the table of the module just around
     * is looked in, as G does; an IMPORT name of a routine is not measured (only data-elements
     * carry import_depth). The first loop of 08004A4B comes before: import_meets_outer. */
    const planc_result *res = p->res;
    scope *up = p->sc->up;
    size_t k;
    if (p->modules_open <= 1 || p->shadow.record || p->sc->kind != SC_MODULE || !up ||
        up->kind != SC_MODULE)
    {
        return;
    }
    import_meets_outer(p, t, up);
    for (k = 0; k < res->nexports; k++)
    {
        char buf[160];
        fe_sym *y;
        if (res->exports[k].module != p->sym_module)
        {
            continue;
        }
        y = find_in(up->syms, res->exports[k].key);
        if (!y || y->kind != SY_VAR || y->import_depth <= 0 ||
            y->import_depth >= p->modules_open || y->pending)
        {
            continue;
        }
        planc_message_put(PLANC_D_EXPORT_IMPORTED_OUTER, buf, sizeof buf, 0, y->key, NULL);
        diag_at(p, t, PLANC_SEV_WARNING, PLANC_D_EXPORT_IMPORTED_OUTER, buf);
        if (unlink_sym(&up->syms, y))
        {
            y->next = p->sc->syms;
            p->sc->syms = y;
            y->import_taken = 1;
            y->pending = 1;
        }
    }
}

/* At the end of a module: what becomes of the names of IMPORT statements. */
static void module_end_imports(parser *p)
{
    /* PLANC-500 G, ENDMODULE 080053FF, the loop 080055C6-080056EB takes each entry out of the
     * module's table. An entry from an IMPORT (flag 2 of +9, 080055FE):
     *   in an inner module (08008E30 above 1, 08005639): an entry of this level or an outer
     *   one (+4 bits 23-27 not above 08008E30, 08005642) goes into the table of the module
     *   around (0800BCD3, 0800565A); an entry of a deeper level is dropped (0800BC29).
     *   in the outermost module (08005671): a data-element (kind 4) not declared (flag 8 of
     *   +9 clear, flag 1 set) of a level above 1 gets the warning ILLEGAL TO IMPORT THIS
     *   IDENTIFIER "<name>" (descriptor 08009910) on the ENDMODULE line.
     * So an inner module's IMPORT name that no module around it declares is warned about at
     * the end of the outermost module (probes dcl/K4P185, K4P189, K4P190; equal on PLANC-100
     * F); the outermost module's own IMPORT names get nothing (K4P186), and a declaration of
     * the name in the outer module behind the inner one is IDENTIFIER ALREADY
     * SPECIFIED/DECLARED (a data-element meets a data-element, declare_clash; K4P187) and no
     * ILLEGAL TO IMPORT. The order of several names is G's hash order (bucket by bucket);
     * here it is the order of the IMPORT (K4P189 gives both the same). An inner name
     * declared again in its own module is not measured and refused by name; an IMPORT of a
     * routine in an inner module is not followed (it is dropped as before, not measured). */
    scope *up = p->sc->up;
    int depth = p->modules_open;
    fe_sym *list[64]; /* our own limit: names after the 64th are not followed */
    fe_sym *y;
    int n = 0;
    for (y = p->sc->syms; y; y = y->next)
    {
        if (y->kind == SY_VAR && y->import_depth > 0 && n < 64)
        {
            list[n++] = y;
        }
    }
    if (depth > 1)
    {
        int k;
        if (!up || up->kind != SC_MODULE)
        {
            return;
        }
        for (k = n - 1; k >= 0; k--)
        { /* the oldest first, so the outer list keeps the order of the IMPORT */
            y = list[k];
            if (find_in(p->sc->syms, y->key) != y)
            {
                char buf[160];
                snprintf(buf, sizeof buf,
                         "the IMPORT name \"%s\" of an inner module declared again in it", y->key);
                fe_refuse(p->res, tk(p), buf);
                continue;
            }
            if (y->import_depth > depth && !y->import_taken)
            {
                continue; /* from a deeper module: dropped (0800BC29) */
            }
            unlink_sym(&p->sc->syms, y);
            y->next = up->syms;
            up->syms = y;
            if (y->import_taken)
            {
                y->import_taken = 0;
                y->pending = 0;
            }
        }
        return;
    }
    while (n-- > 0)
    {
        char buf[160];
        y = list[n];
        if (y->import_depth <= 1 || find_in(p->sc->syms, y->key) != y)
        {
            continue;
        }
        planc_message_put(PLANC_D_IMPORT_ILLEGAL, buf, sizeof buf, 0, y->key, NULL);
        diag_at(p, tk(p), PLANC_SEV_WARNING, PLANC_D_IMPORT_ILLEGAL, buf);
    }
}

/* The name behind MODULE. Returns the symbol record index of the module, or -1 when it has no
 * name; kw_module is the MODULE word, for the message when the name is missing. */
static int32_t module_head_name(parser *p, const planc_token *kw_module)
{
    int32_t sym_index = -1;

    if (tk(p)->kind == PLANC_TOK_IDENT || tk(p)->kind == PLANC_TOK_KEYWORD)
    {
        /* THE NAME OF A MODULE IS LOOKED UP AND NOT DECLARED (BUGS.md A6, closed
         * 2026-10-12; docs/measurements/frontend-2026-10-12.md section 5).
         * A name that already means something is the ERROR IDENTIFIER ALREADY
         * SPECIFIED/DECLARED "<name>": a word of the language (BITS: ch05/T0508; INTEGER:
         * probe MOD06), a standard routine (CONVERT: MOD01), a CONSTANT declared in
         * front of the module (MOD07). The real compiler then reads the module without
         * another message, says MISPLACED STATEMENT "ENDMODULE" at its end and never
         * prints its summary line; ours gives the same two messages and ends
         * (module_broken).
         * The module does not take the name: a data-element with the same name inside
         * it, a second module of the same name, a main program named like its module
         * and a module inside with the same name get no message (MOD02, MOD03, MOD04,
         * MOD08), and a store into the module's name is the message for a name that
         * is not declared (MOD05).
         * Believed before: "the name of a module is never looked up"; a word of the
         * language there was ILLEGAL SYNTAX. */
        sym_index = module_name(p);
    }
    else if (is_eos(p))
    {
        /* MODULE with no name on its line (newline or ";"): the error is IDENTIFIER ALREADY
         * SPECIFIED/DECLARED "MODULE" - the word itself is the name - on the MODULE line,
         * and nothing else is said; the module stays open and what follows is read inside
         * it (probes CSX16 to CSX18; CSX19 never finished; the line end is not taken for the
         * name). Not measured: the end of the source behind MODULE. */
        char buf[120];
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 0, "MODULE", NULL);
        diag_at(p, kw_module, PLANC_SEV_ERROR, PLANC_D_ALREADY_DECLARED, buf);
    }
    else
    {
        error_syntax(p);
    }
    return sym_index;
}

/* MODULE name ... ENDMODULE (M-003). Modules nest (M-033); each has its own scope. */
static void parse_module(parser *p, fe_node *parent)
{
    fe_node *m = node(p, N_MODULE);
    int32_t sym_index = -1;
    int32_t saved_parent = p->sym_parent;
    int32_t saved_module = p->sym_module;
    int saved_broken = p->module_broken;
    struct module_ctx ctx;
    const planc_token *kw_module = tk(p);
    next(p);
    add(p, parent, m);
    p->module_broken = 0;
    p->module_read = 1;
    p->modules_open++;
    if (p->modules_open == 1)
    {
        p->outer_module = m;
    }
    if (p->modules_open == 1 && p->library_mode)
    {
        m->flags |= NF_LIBRARY_MODE; /* $LIBRARY-MODE ON before the outer module (CMD06) */
    }
    if (p->modules_open == 1 && p->squeeze)
    {
        m->flags |= NF_SQUEEZE; /* $OPTION SQUEEZE before the outer module (OPT2, QG11) */
    }
    if (p->real_double)
    {
        m->flags |= NF_REAL_DOUBLE; /* every REAL of this module is a REAL8 (RD56 to RD73) */
    }
    sym_index = module_head_name(p, kw_module);
    push_scope(p);
    p->sc->kind = SC_MODULE;
    p->sym_parent = p->sym_module = sym_index;
    ctx.up = p->mod;
    ctx.sym_index = sym_index;
    ctx.saved_parent = saved_parent;
    ctx.saved_module = saved_module;
    ctx.saved_broken = saved_broken;
    ctx.sc = p->sc;
    ctx.ended = 0;
    p->mod = &ctx;
    {
        int saved_rec_list = p->rec_list; /* a module inside: its list is no record body */
        p->rec_list = 0;
        parse_module_items(p, m, 1);
        p->rec_list = saved_rec_list;
    }
    p->mod = ctx.up;
    if (ctx.ended)
    {
        /* its end ran at an ENDMODULE inside a record body (record_list); the record body
         * has put back the scope around the record, the module's own */
        p->sc = ctx.sc->up;
        return;
    }
    module_tail(p, &ctx);
}

/* The end of a module, in the order of G's ENDMODULE (080053FF), and the ENDMODULE word.
 * Run by parse_module, or by record_list at an ENDMODULE inside a record body, where the
 * scope open is the record's: the checks then look in the module's scope and the record's
 * stays open. */
static void module_tail(parser *p, struct module_ctx *c)
{
    scope *here = p->sc;
    int32_t sym_index = c->sym_index;
    int early = here != c->sc;
    c->ended = 1;
    p->sc = c->sc;
    p->sym_parent = c->saved_parent;
    p->sym_module = c->saved_module;
    /* the order of G's ENDMODULE (080053FF): the forward types (loop 08005405), the EXPORT
     * names (080054CF), then each entry with NOT PREVIOUSLY DECLARED or ILLEGAL TO IMPORT
     * (080055C6) */
    forward_types_left(p); /* probe TYN08: on the ENDMODULE */
    exports_not_declared(p, sym_index);
    late_undeclared_names(p);
    module_end_imports(p);
    pop_scope(p);
    if (early)
    {
        p->sc = here; /* the record body goes on in its own scope */
    }
    if (p->module_broken && is_kw(p, PLANC_KW_ENDMODULE))
    {
        /* the module's name was taken, or its main program has no INISTACK: see the
         * two places that set module_broken */
        p->failed = 0;
        error_named(p, tk(p), PLANC_D_MISPLACED);
        p->failed = 0;
    }
    p->module_broken = c->saved_broken;
    shadow_end(p);
    if (p->shadow.level > 0 && !p->module_broken)
    {
        p->shadow.level--;
    }
    if (tk(p)->kind == PLANC_TOK_EOF && !tk(p)->sub)
    {
        /* The source ends with no ENDMODULE and no $EXIT: PLANC-500 G gives no message and no
         * summary line (probes EOF01 after the last routine, EOF02 inside one). The message
         * ILLEGAL MODULE TERMINATION belongs to the $EXIT (below). Summary line: not built. */
    }
    else if (!accept_kw(p, PLANC_KW_ENDMODULE))
    { /* M-041 */
        p->failed = 0;
        error_text(p, tk(p), PLANC_D_MODULE_END, planc_message_text(PLANC_D_MODULE_END));
    }
    else if (sym_index >= 0)
    {
        fe_symrec *sr = &p->res->symrecs[sym_index];
        uint32_t end = prev_token_end(p, sr->info.file);
        sr->info.decl_length = end > sr->info.decl_offset ? end - sr->info.decl_offset : 0;
    }
    if (sym_index >= 0)
    {
        p->res->symrecs[sym_index].closed = 1;
    }
    p->modules_open--;
    if (p->modules_open == 0)
    {
        p->outer_module = NULL;
    }
}

static void init_type(fe_type *t, ty_kind kind)
{
    memset(t, 0, sizeof *t);
    t->kind = kind;
}

void fe_parse(planc_result *res)
{
    /* the parser state holds the built-in types, which nodes point at: it lives in the
     * result, not on the stack */
    parser *p = fe_alloc(res, sizeof *p);

    memset(p, 0, sizeof *p);
    p->res = res;
    fe_order_init(&p->shadow);
    p->lay = fe_layout(res->opt.data_layout); /* the sizes of the machine compiled for */
    p->t = res->tokens;
    p->n = res->ntokens;
    init_type(&p->ty_int, TY_INTEGER);
    init_type(&p->ty_bool, TY_BOOLEAN);
    init_type(&p->ty_void, TY_VOID);
    init_type(&p->ty_err, TY_ERROR);
    init_type(&p->ty_byte, TY_BYTE);
    init_type(&p->ty_real, TY_REAL);
    init_type(&p->ty_real8, TY_REAL);
    p->ty_real8.bits = 64;
    init_type(&p->ty_label, TY_LABEL);
    init_type(&p->ty_string, TY_STRING);
    /* ty_any is what a standard routine gives and takes when nothing was measured about
     * it: kind TY_ERROR, so class_of says C_UNKNOWN and no type check ever fires on it
     * (the rule of types.inc: no message for a case that was not measured). */
    init_type(&p->ty_any, TY_ERROR);
    p->sym_parent = p->sym_module = -1;
    /* Two scopes, in this order: the outermost holds the predeclared names, the second
     * what the source declares outside every module. A program's own MOD or OUTPUT is
     * then found as "taken" in a scope around it and gets the warning the real compiler
     * gives (probe LEX58), not a silent second name. */
    push_scope(p);
    predeclare(p);
    push_scope(p);
    res->root = node(p, N_FILE);
    parse_module_items(p, res->root, 0);
}
