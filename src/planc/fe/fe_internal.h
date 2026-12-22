/*
 * fe_internal.h - what the front-end phases share with each other. Not part of the
 * public interface (that is planc.h).
 */
#ifndef FE_INTERNAL_H
#define FE_INTERNAL_H

#include "planc.h"

struct planc_source
{
    char *name;
    char *text; /* a private copy, len bytes, followed by a NUL */
    size_t len;
};

/* Memory owned by a result is handed out from blocks that are freed together. */
typedef struct fe_block
{
    struct fe_block *next;
    size_t used;
    size_t cap;
    /* the bytes follow */
} fe_block;

/* One declaration, as planc_symbol_get hands it out (planc.h). Made by the parser while
 * it reads the declaration; the texts are filled in when the analysis is done. */
typedef struct
{
    planc_symbol_info info;
    const struct fe_sym *sym; /* NULL for a module */
    uint32_t head_length;     /* a module, routine or program with a body: bytes of the
                                   heading, counted from decl_offset */
    int block;                /* 1: it has a body, the end is set at ENDMODULE /
                                   ENDROUTINE */
    int closed;               /* 1: decl_length is final */
    uint16_t text_file;       /* the file the offsets are places in (for from_macro:
                                   the file of the call) */
    char key[PLANC_IDENT_SIGNIFICANT + 1];
} fe_symrec;

/* A name in the source and what the parser bound it to. */
typedef struct
{
    uint16_t file;
    uint32_t offset;
    uint32_t length;
    const struct fe_sym *sym; /* NULL: a name in an EXPORT list, `export_id` says which */
    size_t export_id;
} fe_bind;

/* A name in an EXPORT statement: it is declared later in the same module. */
typedef struct
{
    int32_t module; /* index of the module's fe_symrec, or -1 */
    char key[PLANC_IDENT_SIGNIFICANT + 1];
    const char *alias; /* the first ALIAS text, or NULL */
} fe_export;

/* One item of a USING whose item is a record or a record pointer, for an editor
 * (planc_using_components in planc.h). Made by parse_using in parse.c. `start` is the
 * end of the item list, `end` the start of the word that closed the block (ENDUSING,
 * or the word that ended it without one); both are places in `file`. `start` == `end`:
 * the range is not known (the list and the end word lie in different files). The
 * entries are in the order the items were read: an outer USING before the ones inside
 * it, and the items of one USING in the order written. */
typedef struct
{
    uint16_t file;
    uint32_t start;
    uint32_t end;
    const struct fe_type *rec; /* the record type the item is or points at */
} fe_using;

/* A compiler command the parser read that changes what the real compiler makes and that
 * this compiler does not carry out (directives.inc, command). The front end takes the
 * command as the real compiler does - the linter and the language server must not
 * complain about a correct source - and planc_lower turns every entry into the error
 * "not compiled yet: ..." and makes no code. The token is a copy: the token list is
 * replaced when a $INCLUDE is read. */
typedef struct fe_refusal
{
    struct fe_refusal *next;
    planc_token at;
    const char *what;
} fe_refusal;

struct planc_result
{
    const planc_source *src;
    fe_refusal *refused; /* in the order read */
    fe_refusal *refused_last;
    fe_symrec *symrecs;
    size_t nsymrecs;
    size_t capsymrecs;
    fe_bind *binds;
    size_t nbinds;
    size_t capbinds;
    fe_export *exports;
    size_t nexports;
    size_t capexports;
    int predecl_alias; /* a routine predeclaration "r? ALIAS 'x'" was read: the parser drops
                          the text (PLANC-500 G puts it nowhere, probe QJ10); the lowering
                          marks the unit (ir_unit.export_alias) for the other back ends */
    fe_using *usings;
    size_t nusings;
    size_t capusings;
    planc_options opt;
    fe_block *blocks;
    planc_token *tokens;
    size_t ntokens;
    size_t captokens;
    planc_diag *diags;
    size_t ndiags;
    size_t capdiags;
    struct fe_node *root;
    struct fe_sym **data; /* module-level data-elements in the order they lie */
    size_t ndata;
    const planc_source **files; /* [0] the source given, [1..] included files (owned) */
    size_t nfiles;
    uint8_t *file_is_macro; /* per file: 1 = the text of a macro call, no host file
                               (fe_add_macro_text; planc_file_name) */
    uint16_t *diag_file; /* per diagnostic: the file it is in */
    uint8_t *diag_lex;   /* per diagnostic: 1 = made by the lexer, which runs over
                                       a whole file before the parser reads it */
    int lexing;          /* > 0 while the lexer runs */
    int include_ran_out; /* set by the lexer: the included file it has just
                                       read ended without $EOF (include_file in
                                       directives.inc takes and clears it) */
    int include_stop_later; /* 1 while include_file lexes a file: an ILLEGAL
                                       CHARACTER there does not stop the lexer; the
                                       parser ends the file when it reads the token
                                       (stop_included_file in directives.inc; probe
                                       tests/oracle/pre/LKN20) */
    void **kept;         /* token arrays replaced by a $INCLUDE splice; old
                                       pointers into them stay valid until planc_free */
    size_t nkept;
    const char *routine; /* name of the routine being parsed, for diagnostics */
    /* Set by the parser where PLANC-500 G leaves the compile (an error chain past the
     * module's catcher; planc_options.max_chained_illegal_characters not 0). Every message
     * made after that moment, and every message of the lexer that lies behind the token
     * that did it, is taken out of the list when the analysis is done (planc_analyse).
     * Set in leave_compile (parse.c), read in order_diagnostics (support.c); the two must
     * stay in step (docs/measurements/recovery-2026-10-15.md; PLAN.md "Decided by
     * Ronny"). */
    int bool2;             /* $OPTION BOOLEAN2-ENUMERATION2 (not OFF) was read for the ND-500
                              (directives.inc): the lowering refuses every BOOLEAN value, the
                              code for a 2-byte BOOLEAN is not measured */
    int two_bank;          /* $SEPARATE-DATA ON was read for the ND-100 (directives.inc); every
                                       unit of the file gets it (ir_unit.two_bank) */
    int quiet;             /* 1: the compile was left */
    size_t quiet_ndiags;   /* how many messages there were at that moment */
    uint16_t quiet_file;   /* the malformed token that reached the limit: */
    uint32_t quiet_offset; /*   its file and its place in that file */
};

/* A growable byte buffer for building one token's text. */
typedef struct
{
    char *p;
    uint32_t n;
    uint32_t cap;
} fe_buf;

/**
 * @brief Sets a buffer to empty, with no storage.
 *
 * @param b The buffer.
 */
void fe_buf_init(fe_buf *b);

/**
 * @brief Appends one byte to a buffer; the buffer grows as needed.
 *
 * Out of memory ends the program (support.c).
 *
 * @param b The buffer.
 * @param c The byte, taken as a char.
 */
void fe_buf_put(fe_buf *b, int c);

/**
 * @brief Frees the storage of a buffer and sets it to empty.
 *
 * @param b The buffer.
 */
void fe_buf_free(fe_buf *b);

/**
 * @brief Takes memory that lives as long as the result.
 *
 * The block is aligned to 8 bytes and is not cleared. It is freed with the result.
 * Out of memory ends the program (support.c).
 *
 * @param res The result that owns the block.
 * @param n   Size in bytes.
 * @return The block; never NULL.
 */
void *fe_alloc(planc_result *res, size_t n);

/**
 * @brief Copies n bytes and adds a NUL. The bytes may themselves contain NULs.
 *
 * @param res The result that owns the copy.
 * @param s   The bytes.
 * @param n   Number of bytes.
 * @return The copy, owned by the result; never NULL.
 */
char *fe_strndup(planc_result *res, const char *s, size_t n);

/**
 * @brief Appends a token to the token list of the result.
 *
 * @param res The result.
 * @param t   The token, copied.
 */
void fe_push_token(planc_result *res, const planc_token *t);

/**
 * @brief Puts the tokens in source order.
 *
 * Comment tokens found while a longer token (a string with a comment inside it) was being
 * read are pushed before that token.
 *
 * @param res  The result.
 * @param from Index of the first token of the source to sort.
 */
void fe_sort_tokens(planc_result *res, size_t from);

/**
 * @brief Adds a message to the result.
 *
 * @param res           The result.
 * @param sev           Severity.
 * @param id            Message id.
 * @param from_compiler 1 when the text is one of the real compiler, 0 when it is ours.
 * @param at            The token the message is about; its place is the place of the message.
 * @param text          The text, copied.
 */
void fe_diag(planc_result *res, planc_severity sev, planc_diag_id id, int from_compiler,
             const planc_token *at, const char *text);

/**
 * @brief Adds a source to the list of files of the result.
 *
 * @param res The result.
 * @param src The source; the result frees it when it is not file 0.
 * @return The index of the file in the list.
 */
int fe_add_file(planc_result *res, const planc_source *src);
int fe_add_macro_text(planc_result *res, const planc_source *src);

/**
 * @brief Notes that the compile must fail because of the command at `at` (fe_refusal above).
 *
 * @param res  The result.
 * @param at   The token of the command.
 * @param what Why, copied.
 */
void fe_refuse(planc_result *res, const planc_token *at, const char *what);

/**
 * @brief Hands a malloc block to the result, which frees it with planc_free().
 *
 * @param res   The result.
 * @param block The block; its pointer stays valid until planc_free().
 */
void fe_keep(planc_result *res, void *block);

/* ---- types ---------------------------------------------------------------------------- */

typedef struct fe_type fe_type;
typedef struct fe_sym fe_sym;

/* The dimensions of an array whose bounds a symbol keeps (fe_sym.bound_lo). Three
 * dimensions are measured on PLANC-500 G and PLANC-100 (probe DA3D: the last index counts
 * fastest, as with two); more are kept, their order in memory is not measured. */
#define FE_MAX_BOUNDS 8
typedef struct fe_node fe_node;

typedef enum
{
    TY_ERROR, /* something went wrong earlier; never reported twice */
    /* TY_REAL is parsed and type-checked. The ND-500 back end makes code for a 32-bit REAL
     * data-element (BUGS.md B3, first slice); a REAL literal is worked out at the lowering
     * from its text (src/planc/fe/realnum.c, BUGS.md B3 third slice). */
    TY_VOID,
    TY_INTEGER,
    TY_REAL,
    TY_BOOLEAN,
    TY_LABEL,
    TY_BYTE,
    TY_ENUM,    /* fields = the literals, in order */
    TY_POINTER, /* base = what it points at */
    TY_ARRAY,   /* base = element type; one TY_ARRAY per dimension (RM 4696), as the
                     source has one ARRAY word per dimension: INTEGER ARRAY ARRAY :
                     m(1:2,1:3) (probes DCL66, TYP01) */
    TY_RECORD,  /* fields = the components; base = base record of a variant */
    TY_SET,     /* base = member type */
    TY_ROUTINE, /* in, out, params */
    TY_STRING,  /* a string literal before it meets a BYTES */
    TY_TYPE     /* the "value" of a type name used in an expression (CONVERT, SIZE, NEW) */
} ty_kind;

#define ACC_READ  1
#define ACC_WRITE 2

#define MOD_INLINE    1
#define MOD_STANDARD  2
#define MOD_REFERENCE 4
#define MOD_SPECIAL   8
#define MOD_MAIN      16 /* not a word of the language: marks the PROGRAM */
#define MOD_DOMAIN    32
#define MOD_NATIVE    64

struct fe_type
{
    ty_kind kind;
    int bits;      /* INTEGER: 0 = plain INTEGER, 8, 16, 32. REAL: 0 = REAL, 64 */
    int has_range; /* INTEGER RANGE (lo:hi) */
    int access;    /* ACC_ bits; 0 = not stated */
    int packed;
    int of_error; /* TY_POINTER: the address of a data-element of the error type (probe FUSE01) */
    fe_type *base;
    fe_sym *fields; /* chain through fe_sym.next */
    fe_type *in;
    fe_type *out;
    fe_type **params;
    int nparams;     /* -1: any number (OUTPUT, MONITOR_CALL, ...) */
    int mods;        /* MOD_ bits */
    int params_dropped; /* a STANDARD routine with an in-value: its parameter list is read and
                         * dropped (parse_routine_type, RS35) */
    int range_known; /* INTEGER RANGE: lo and hi are known at compile time */
    int32_t lo;
    int32_t hi;
    uint32_t rec_size; /* TY_RECORD: bytes, set when the body has been read */
    const char *name;  /* TY_ENUM declared with TYPE: its name, for messages that name
                              the type of a value (probe TYP17); else NULL */
    int forward;       /* 1: the empty type of a name that was written as the target
                              of a pointer and is not declared yet (forward_type in
                              parse.c). The TYPE statement that comes later copies the
                              real type over it, which clears this. */
};

/* ---- symbols -------------------------------------------------------------------------- */

typedef enum
{
    SY_VAR,
    SY_CONST,
    SY_TYPE,
    SY_ROUTINE,
    SY_LABEL,
    SY_ENUMLIT,
    SY_FIELD,
    SY_MODULE,
    SY_MACRO,    /* a $MACRO: it shares the names with everything else (probes MAC04, MAC15) */
    SY_USING,    /* the name of a record component inside USING ... ENDUSING: it stands
                     for using_ptr.using_field (RM 6763; probes USE01, USE02) */
    SY_COMPONENT /* the name of a record component, in the scope the record type was
                     declared in. The real compiler keeps the components among the other
                     names: a data-element declared later with the same name is warned
                     about, and the name used alone is QUALIFIER REQUIRED FOR THIS RECORD
                     COMPONENT (probes DCL39, DCL43, DCL58). `type` is the component's. */
} sy_kind;

/* A macro (RM 10790-10850; docs/measurements/macros-using-2026-10-12.md section 1). The
 * body is kept as text, because a call puts text into the source: "INTEGER" and "2" from
 * two parameters make the one word INTEGER2 (probe MAC20). A byte of the body with bit 7
 * set stands for a formal parameter, number (byte & 0x7F); the source text itself is 7-bit
 * here (the parity bit is taken off when the body is copied). */
typedef struct fe_macro
{
    int nformals;
    const char *body;
    uint32_t body_len;
} fe_macro;

struct fe_sym
{
    fe_sym *next;                          /* in its scope, or in a record or enumeration */
    const char *name;                      /* upper case, as written */
    char key[PLANC_IDENT_SIGNIFICANT + 1]; /* what the name is compared by: its
                                                       first ten characters (RM 3801;
                                                       probe LEX06). Code that asks for
                                                       a long predeclared name compares
                                                       with the cut form, "MONITOR_CA" */
    sy_kind kind;
    fe_type *type;
    int prio;         /* SY_ROUTINE: strength of a call (11 unless it is an operator) */
    int std;          /* SY_ROUTINE: 1 = a standard routine or word operator */
    int store_operand; /* SY_ROUTINE, std: as the target of a store the word is ILLEGAL OPERAND FOR
                          STORE OPERATOR (STG01-STG11, STH01-STH21) */
    int keeps_meaning; /* SY_ROUTINE, std: a data-element declared with this name does not take
                          the name over (A6, probes STD01-STD12, STE01-STE48, STF01-STF36) */
    int unknown_type; /* SY_TYPE: made from a name that was not declared, read as the type of
                                a declaration (unknown-name-2026-10-15.md): an operand is NOT
                                PREVIOUSLY DECLARED */
    int end_lost;     /* SY_ROUTINE: PLANC-500 G's routine end of it ran with no routine
                         (08008E68 = 0, parse.c routine_body_and_end), so bit 3 of its byte
                         +9 is never set (080133DE) and the ENDMODULE walk (080055F8,
                         08005609) names it: NOT PREVIOUSLY DECLARED
                         (probes dcl/K4P90, K4P255, K4P256) */
    int pending;      /* 1: declared with ?: the real declaration has not come yet.
                                2: an array of the module whose declaration failed for
                                want of bounds (parse_declaration in parse.c): it gets no
                                place, and parse_module names it once more at the
                                ENDMODULE with the warning NOT PREVIOUSLY DECLARED
                                (probe DCL66).
                                3: SY_TYPE only - the name was written as the target of
                                a pointer before any declaration of it ("rb POINTER :
                                pb"). The real compiler takes that (probes TYN07, FWD07,
                                FWD13); the TYPE statement that comes later fills in
                                the SAME type object, so the pointers made before it
                                see the components (declare_how, parse_typedef in
                                parse.c). */
    int forward_uses; /* pending == 3: how many warnings DATA TYPE NOT PREVIOUSLY
                                SPECIFIED the name gets if it is never declared - one
                                per place it was written with POINTER while unknown, two
                                when that place is the type of a TYPE statement (probes
                                FWD01, FWD02, FWD12) */
    int import_depth; /* SY_VAR, SY_ROUTINE declared by IMPORT: the depth of the module of that IMPORT
                         (1 = the outermost module); 0 for every other name. PLANC-500 G keeps
                         it in bits 23-27 of +4 of the entry, with flag 2 of byte +9 for "from
                         an IMPORT" (ENDMODULE 080053FF; module_end_imports in parse.c) */
    int import_taken; /* 1: an IMPORT name of an outer module that the EXPORT of an inner
                         module took into its own scope (G 08004A4B; export_outer_imports in
                         parse.c); 2: one that an IMPORT of the same name in the inner module
                         took (import_meets_outer in parse.c). Either goes back to the outer
                         module at the inner ENDMODULE */
    int label_placed;   /* SY_LABEL: 1 once "name :" has been read (PLANC-500 G: bits 1AH-1DH
                           of the entry's word +24 not 0, 0800D39B; parse_label_statement) */
    int label_unplaced; /* SY_LABEL: 1 from its declaration until "name :" is read in
                           front of a statement; such a label is named at the ENDROUTINE
                           (routine_undeclared_names in parse.c; probe QD35). Not set for
                           a LABEL READ (probe QD34) or a label that took over a name
                           already declared (probe DCL63): neither is named there. */
    int infix_type;   /* SY_ROUTINE: 1 = the parameter is a data type (CONVERT, FORCE) */
    int has_value;    /* SY_CONST: the value is known at compile time */
    int32_t value;
    int is_bool; /* SY_CONST with has_value: TRUE or FALSE */
    const fe_node *real_def; /* SY_CONST of a REAL: the literal it is defined as (N_REAL, or the
                                   minus of one); the value is not worked out by the front end
                                   (BUGS.md B3, probe RD70) */
    /* where a data-element lies (SY_VAR at module level: in the data area of its module;
     * SY_FIELD: in its record). `count` is the number of elements its bounds give, 1 for a
     * data-element without bounds. `placed` is 0 when the size is not known at compile time. */
    uint32_t offset;
    uint32_t size;
    uint32_t count;
    int placed;
    uint8_t data_align; /* SY_VAR at module level that is placed: the multiple of bytes
                                its place starts on (1, 2 or 4), as place() in layout.inc
                                worked it out. `offset` already holds to it; a back end
                                that lays the data area out again needs the number itself
                                (ir.h, ir_var.align) */
    /* SY_FIELD in a RECORD PACKED (layout_record in layout.inc has the measured rule):
     * `bit_width` 0: the component is whole bytes at `offset`, like any other. Else it is
     * `bit_width` bits of the PACK WORD that starts at `offset` (4 bytes on the ND-500, 2
     * on the ND-100), and `bit_first` is the number of its LOWEST bit, counted from the
     * least significant bit of that word (bit 0 is the bottom bit of the word's last
     * byte) - the number the ND-500 instructions GETBF and PUTBF take. `at_word_top`:
     * the component starts at the top bit of a pack word. `word_at`: where the pack word
     * that holds a simple component of a packed record starts, in bytes from the start of
     * the record - also for one that is reached as plain bytes (layout.inc, rule 6: 32
     * bits declared "= a byte component" are that word). */
    uint8_t bit_width;
    uint8_t bit_first;
    uint8_t at_word_top;
    uint32_t word_at;
    /* SY_FIELD: "name MOD n" in a record (RM 5167, 5257). `field_mod` 0: no MOD; 1: MOD
     * with the value `mod_value` (bytes; 0 allowed); 2: MOD whose value is no constant the
     * front end can work out, or is below 0 - not measured, the record gets no size.
     * The measured rule: layout_record in layout.inc (probes tests/oracle/dcl QF04,
     * MD01-MD05; tests/oracle100 RMD1-RMD4). */
    uint8_t field_mod;
    uint32_t mod_value;
    fe_sym *same_as; /* SY_VAR, SY_FIELD declared with "= name" (an equivalence,
                                RM 4541): the data-element or component it shares its
                                place with; NULL: none, or the right side was no name */
    int formal;      /* SY_VAR: a formal parameter of a routine */
    /* SY_ROUTINE INLINE with a body (parse_routine, inline_expand in parse.c): the body is
     * not read at the declaration; the tokens from index inline_from - 1 (the end of the
     * heading) up to and with inline_to - 1 (its ENDROUTINE) are read again at every
     * invocation. 0: no body kept. inline_formals: the formal names of the heading. */
    size_t inline_from;
    size_t inline_to;
    const planc_token **inline_formals;
    int inline_nformals;
    /* SY_VAR, SY_FIELD that are arrays: the bounds written in the declaration - the lowest
     * and the highest index of each dimension, the first one first - when every one of them
     * is known at compile time. `nbounds` is the number of dimensions; 0: no array, more than
     * FE_MAX_BOUNDS dimensions, or a bound that is not known. The lowering indexes arrays of
     * at most three (MAX_DIMS in lower.c); the debugger's type text has at most three
     * (dbg_array_put). The lowering needs them for an array that
     * is a component of a record (CP 7.2): a component has no declaration node of its own
     * left when the record type is done. An array that takes its size from its start value
     * is counted from 0 (probe GEN03). */
    int nbounds;
    int32_t bound_lo[FE_MAX_BOUNDS];
    int32_t bound_hi[FE_MAX_BOUNDS];
    fe_macro *macro;     /* SY_MACRO: the body */
    fe_sym *using_ptr;   /* SY_USING: the hidden pointer to the record, set at the USING */
    fe_sym *using_field; /* SY_USING: the component */
    int family;          /* SY_ROUTINE: several routines share this name (R-014) */
    int empty;           /* SY_VAR: an array without elements - its start value is the
                                empty string (probe DCL67). `count` and `size` are 0 and
                                the bounds are 0 and -1. */
    uint32_t decl_id;    /* 1 + the index of its newest entry in planc_result.symrecs
                                (planc_symbol_get), or 0: it has no declaration in the
                                source. A copy of the symbol (the components a variant
                                record takes over) keeps the number. */
};

/* ---- syntax tree ---------------------------------------------------------------------- */

typedef enum
{
    N_ERROR,
    N_FILE,
    N_MODULE,
    N_ROUTINE,
    N_PROGRAM,
    N_DECL,
    N_TYPEDEF,
    N_CONSTDEF,
    N_IMPORT,
    N_EXPORT,
    N_DIRECTIVE,
    N_IF,
    N_CASE,
    N_INCASE,
    N_FOR,
    N_DO,
    N_WHILE,
    N_ON,
    N_GO,
    N_ASSERT,
    N_RETURN,
    N_ERRETURN,
    N_LABELLED,
    N_USING,
    N_BLOCK,
    N_EXPR,
    N_INT,
    N_REAL,
    N_CHAR,
    N_STRING,
    N_BOOL,
    N_NIL,
    N_NAME,
    N_INVALUE,
    N_ERRCODE,
    N_BINARY,
    N_UNARY,
    N_STORE,
    N_CHANGE,
    N_CALL,
    N_INDEX,
    N_FIELD,
    N_TYPE,
    N_RANGE,
    N_LIST
} node_kind;

/* N_USING (RM 6723-6819, S-062..S-065; probes USE01-USE06): the kids are, for every item
 * of the list in the order written, an N_DECL of a hidden pointer and an N_EXPR that
 * stores the address of the item's record into it (NIL for an item that is no record,
 * probe USE03); the last kid is the N_BLOCK of the statements. A component named inside
 * is an N_FIELD whose first kid is the N_NAME of the hidden pointer, the same tree that
 * "pointer.component" gives. */

/* fe_node.flags */
#define NF_REVERSE   1u /* N_FOR: FOR x IN REVERSE ... */
#define NF_EXITFOR   2u /* N_BLOCK: the group after EXITFOR */
#define NF_EXITWHILE 4u /* N_BLOCK: the group after EXITWHILE */
/* N_ON: the conditions written between ON and DO, one bit each; `ivalue` counts them */
#define NF_ON_ROUTINEERROR 0x10u
#define NF_ON_ASSERTFALSE  0x20u
#define NF_ON_OVERFLOW     0x40u
#define NF_ON_RANGEERROR   0x80u
#define NF_ON_POINTERERROR 0x100u
#define NF_ON_STACKERROR   0x200u
#define NF_ON_OTHER        0x400u /* a word that is none of the six */
/* The next two are kept only so that the lowering (src/planc/fe/lower.c) can refuse the
 * construct by name: what PLANC-500 G writes into the object for either is not measured
 * (docs/measurements/backend-2026-10-11.md 1.11). */
#define NF_ALIAS  0x800u  /* N_EXPORT: a name has an ALIAS */
#define NF_SYSTEM 0x1000u /* N_IMPORT: IMPORT (SYSTEM) or IMPORT (COMMON); N_EXPORT: EXPORT (SYSTEM) */
#define NF_USING_NAME                                                                              \
    0x2000u /* N_FIELD: a component named alone inside USING (the
                                       parser made pointer.component of it): the lowering
                                       tells the ND-500 back end, which does such a place
                                       in place and a written "pointer.component" not
                                       (BUGS.md C10, probe USE06) */

/* N_MODULE: a $REAL-PRECISION of 8 or more stood before the module, so every REAL of it is a
 * REAL8 (probes RD56 to RD73, docs/measurements/real8-2026-10-19.md section 6) */
#define NF_REAL_DOUBLE 0x4000u

/* N_INDEX: read while $OPTION ARRAY-INDEX-CHECK ON held (parse.c postfix_index). The
 * lowering writes the test of each index in front of the statement (lower.c,
 * index_check_statement); the ND-500 builds it, the ND-100 refuses the option. */
#define NF_INDEX_CHECK 0x8000u

/* N_MODULE, outer level only: $LIBRARY-MODE was ON at the MODULE line or while the module was
 * open (parse.c parse_module, directives.inc). PLANC-500 G writes no library mark for a module
 * that exports nothing (probes CMD06, CMD28, QG13: the object is the one without the command);
 * the lowering refuses a marked module that exports, the host and the ND-100 refuse it. */
#define NF_LIBRARY_MODE 0x10000u

/* N_MODULE, outer level only: $OPTION SQUEEZE (not OFF) was read before the module or while it
 * was open, on the ND-500 (directives.inc option_command). PLANC-500 G's object is the one
 * without the option (probes OPT2, OPT6, OPT8, QG11); the host refuses it by name. */
#define NF_SQUEEZE 0x20000u
/* N_CALL: "value =: rtn", a routine as the target of a store (parse.c, store_into_routine;
 * RM p.183). The value of the node is the in-value (kid 0), not the out-value. */
#define NF_STORE_INTO 0x40000u

struct fe_node
{
    node_kind kind;
    int op;           /* N_BINARY, N_UNARY: planc_op */
    uint32_t flags;   /* NF_ bits */
    fe_sym **formals; /* N_ROUTINE with a body: the formal parameters, in order */
    uint32_t nformals;
    uint32_t tok; /* index of the token the node starts at */
    uint32_t end_tok; /* N_BLOCK: index of the token the statement list stopped at, the word
                         that closes it (ELSIF, ELSE, ENDIF, ENDFOR, ENDDO, EXITFOR, INCASE,
                         ENDCASE, ...). Lowering gives the labels and jumps made at that word
                         its line (lower.c, end_line). 0 for every other node. */
    fe_node **kids;
    uint32_t nkids;
    uint32_t capkids;
    fe_sym *sym;
    fe_type *type;
    uint32_t ivalue;
    const char *text; /* N_DIRECTIVE of a "$*" line for PLANC-500 G: the instruction (asm500.inc) */
    fe_node *inline_body; /* N_CALL of an INLINE routine: the body as it was read again at
                             this invocation (parse.c inline_expand), an N_ROUTINE whose
                             formals are the formal names of that reading; lower.c lowers it
                             in place of the call. Its tokens are those of the declaration's
                             body. NULL: none. */
};

/* Phases */

/**
 * @brief Lexes one source and appends its tokens (ending with an end-of-file token) to
 *        res->tokens.
 *
 * @param res         The result.
 * @param src         The source.
 * @param file        Its index in res->files.
 * @param global_base The number of lines the compiler has read before this file's first line.
 * @return The number of lines read.
 */
uint32_t fe_lex(planc_result *res, const planc_source *src, int file, uint32_t global_base);

/**
 * @brief Lexes the text a macro call stands for and appends its tokens (ending with an
 *        end-of-file token).
 *
 * Every token and every message gets the line of `call` (probe MAC03).
 *
 * @param res  The result.
 * @param src  The text of the expansion.
 * @param file The index of `src` in res->files.
 * @param call The token of the macro call.
 */
void fe_lex_expansion(planc_result *res, const planc_source *src, int file,
                      const planc_token *call);

/**
 * @brief Parses and binds the token list of the result; messages are added to the result.
 *
 * @param res The result, after fe_lex().
 */
void fe_parse(planc_result *res);

/**
 * @brief Fills in the texts of the symbols (name, type_text, alias, exported) once the
 *        parser is done: support.c.
 *
 * @param res The result, after fe_parse().
 */
void fe_symbols_finish(planc_result *res);
/*
 * The sizes of data on one target machine: one row of the table in layout.inc. Sizes are
 * in bytes; 0 means "not measured on this machine yet" - such a data-element gets no place
 * and the compiler refuses to make code for it.
 */
typedef enum
{
    LK_INTEGER, /* plain INTEGER */
    LK_INTEGER1,
    LK_INTEGER2,
    LK_INTEGER4,
    LK_RANGE8,  /* INTEGER RANGE that fits 8 bits: (0:255), (-128:127) */
    LK_RANGE16, /* ... that fits 16 bits */
    LK_RANGE32, /* any other range */
    LK_BYTE,
    LK_BOOLEAN,
    LK_ENUM,
    LK_REAL,
    LK_REAL8,
    LK_POINTER,       /* to anything but an array */
    LK_ARRAY_POINTER, /* to an array or to BYTES: an array descriptor */
    LK_RANGE_EMPTY,   /* INTEGER RANGE whose lowest bound is above its highest: (5:1) */
    LK_VOID,          /* VOID as a data-element: "VOID : v" */
    LK_COUNT
} layout_kind;

typedef struct target_layout
{
    int machine;               /* 500 or 100 */
    uint8_t simple[LK_COUNT];  /* a data-element that is not in an array */
    uint8_t element[LK_COUNT]; /* one element of an array */
    uint8_t max_align;         /* nothing starts on a multiple of more than this */
    uint8_t unit;              /* every data-element starts on a multiple of this:
                                       1 on the ND-500 (byte addresses), 2 on the ND-100
                                       (word addresses) */
    uint8_t set_word;          /* a set is whole words of this many bytes; 0: not
                                       measured */
    uint8_t records;           /* 1: how a record is laid out is measured */
    /* THE FRAME OF A ROUTINE (its stack element), per machine. The intermediate form
     * gives every parameter, value slot and local a byte offset from the START of the
     * stack element; these four numbers say how that element is made on the machine.
     * Evidence and the full table: the comment "THE FRAME PER MACHINE" in lower.c. */
    uint8_t frame_head;    /* bytes in front of the first parameter: 20 on the
                                       ND-500 (PREVB, RETA, FREES, ERRCODE, N), 12 on the
                                       ND-100 (six words: LINK, PREVB, FREES, EOS, SYS,
                                       ERRCODE) */
    uint8_t frame_errcode; /* offset of ERRCODE in the head: 12 / 10 */
    uint8_t frame_desc;    /* bytes of an array or BYTES parameter (its
                                       descriptor); 0: not measured, refused */
    uint8_t frame_addr;    /* bytes of a parameter that is an address (a record,
                                       a STANDARD parameter); 0: not measured, refused */
    /* THE ORDER OF CODE that differs between the two real compilers and that a back end
     * cannot put right afterwards (lower_for_range in lower.c has the evidence): */
    uint8_t for_start_first; /* FOR v IN lo:hi - 1: the start value is stored into v
                                       before the limit is worked out (PLANC-100 F); 0: the
                                       limit is worked out first (PLANC-500 G) */
} target_layout;

/**
 * @brief Gives the row of sizes for a target machine.
 *
 * @param data_layout The value of planc_options.data_layout: 0 and 500 are the ND-500, 100
 *                    the ND-100.
 * @return The row; static, never freed.
 */
const target_layout *fe_layout(int data_layout);

/**
 * @brief Gives the ND-500 row of sizes under $OPTION BOOLEAN2-ENUMERATION2: a BOOLEAN of
 *        2 bytes (PLANC-500 G, probe QF27; layout.inc).
 *
 * @return The row; static, never freed.
 */
const target_layout *fe_layout_bool2(void);

/**
 * @brief Gives the unused byte in front of BYTES with an odd lowest index (ND-100), layout.inc.
 *
 * @param L The row of the target machine.
 * @param y The data-element.
 * @return 0 or 1.
 */
uint32_t fe_bytes_pad(const target_layout *L, const fe_sym *y);

/**
 * @brief Tells if an array type is an INTEGER1 ARRAY PACKED that the ND-100 lays out and
 *        reaches as BYTES (layout.inc; BUGS.md A20).
 *
 * @param L The row of the target machine.
 * @param t The array type.
 * @return 1 on the ND-100 for INTEGER1 ARRAY PACKED, else 0.
 */
int fe_int1_packed_bytes(const target_layout *L, const fe_type *t);

/**
 * @brief Tells which row entry a simple type is.
 *
 * @param t The type.
 * @param k Out: the entry.
 * @return 1 on success; 0 for a type that is none of them (an array, a record, a set) or
 *         an INTEGER RANGE whose bounds are not known.
 */
int fe_layout_kind(const fe_type *t, layout_kind *k);

/**
 * @brief Tells where element `index` of a BOOLEAN ARRAY PACKED (BITS) lies.
 *
 * The rule and its probes: layout.inc.
 *
 * @param L     The row of the target machine.
 * @param y     The data-element.
 * @param index The index of the element.
 * @param byte  Out: the byte counted from the start of the array.
 * @param bit   Out: the bit counted from the top of that byte.
 * @return 1 on success; 0 when there is no such array or the index is outside its bounds.
 */
int fe_bit_element(const target_layout *L, const fe_sym *y, int32_t index, uint32_t *byte,
                   uint32_t *bit);

/**
 * @brief Tells whether a component of a RECORD PACKED is a range with a negative bound
 *        that its bits cannot all hold - the width PLANC-500 G gives it (BUGS.md A19,
 *        pack_width_integer in layout.inc).
 *
 * @param f The component, laid out.
 * @return Its width in bits when the range does not fit them; 0 otherwise.
 */
int fe_packed_range_short(const fe_sym *f);

/* planc_lower (planc_lower.h) is the next phase; only the compiler driver runs it. */

#endif /* FE_INTERNAL_H */
