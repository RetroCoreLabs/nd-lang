/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* npl.h - the NPL (NORD PL) compiler: NPL source text in, MAC assembly text out.
 *
 * This is a re-implementation of the 1979 compiler (NPL-1896D). Its output is compared byte
 * for byte with what the real compiler wrote on the ND-100 oracle lane (tests/npl/probes,
 * *.mac golden files made by tools/oracle/run-probes-npl.sh). See docs/npl/plan.md.
 *
 * The compiler shares no code with src/planc/fe (the PLANC front end).
 */
#ifndef NPL_H
#define NPL_H

#include <stddef.h>

/* One message of the compiler, as a record: what an editor, a test or a log works from. The text of the console is written
 * from the same record. Lines and columns are 1-based; end_col is one past the last character of the range, or 0 when the
 * range runs to the end of the line. */
enum
{
    NPL_DIAG_ERROR = 1,
    NPL_DIAG_WARNING = 2,
    NPL_DIAG_NOTE = 3
};
typedef struct
{
    int severity; /* NPL_DIAG_ERROR, NPL_DIAG_WARNING, NPL_DIAG_NOTE */
    char code
        [8]; /* fixed code of the message, "NPL001" ...; npl_error_info_at gives the whole table */
    int line, col;         /* where the range starts */
    int end_line, end_col; /* where it ends */
    char message[160];     /* plain modern text */
    char classic[128];     /* the text of the real compiler (NPL-1896D) without its line number */
    char routine[24];      /* the SUBR the message was found in, or empty */
    char element[8]; /* the name the message is about, as the real compiler shows it, or empty */
} npl_diag;

/* The table of messages: code, text of the real compiler, plain text. */
typedef struct
{
    const char *code;
    char classic[128];
    const char *plain;
} npl_error_info;
size_t npl_error_count(void);
void npl_error_info_at(size_t i, npl_error_info *out);

/* Everything the compiler knows about the words of NPL (reserved words by class, registers, operators, @ commands, the
 * words of MAC, the messages) as one JSON text, from the compiler's own tables; npl --grammar prints it and the editor
 * colouring is made from it. The caller frees the text. */
char *npl_grammar_json(void);

/* The tokens the compiler's lexer reads from a text, as JSON (npl --tokens FILE): for every token its line, its column and end
 * column (0-based, end exclusive; -1 when it runs to the end of the line) and its class: word:type, word:declaration,
 * word:control, word:operator, register, name, number, float, operator, quote (a "..." data expression, not read further),
 * string ('text'), command (@ ...), commandArg (the rest of an @ line) and mac (a * line). The colouring grammar is tested against
 * these classes. The caller frees the text. */
char *npl_tokens_json(const char *src, size_t len);

/* The same words as lists, for completion and hover: the reserved words with their class ("type", "declaration", "control",
 * "operator"), the registers, and a test for the words of MAC (a SUBR, label or variable with such a name gets a comma in the
 * MAC text). `name` is the first five letters, upper case. */
typedef struct
{
    const char *text;
    const char *cls;
} npl_word;
size_t npl_word_count(void);
void npl_word_at(size_t i, npl_word *out);
size_t npl_register_count(void);
const char *npl_register_at(size_t i);
int npl_is_mac_word(const char *name);

/* The forward compiler's own tables, for the reverse program (src/npl/reverse, docs/npl/reverse-npl.md), which reads them
 * backwards instead of keeping a copy. A register is named as NPL writes it ("A", "AD", "TAD").
 * Memory instructions: the mnemonic of a register and an operation ('L' load, 'S' store, '+', '-', '*', '/', '&' and,
 * '|' or). */
typedef struct
{
    const char *reg;
    char op;
    const char *mn;
} npl_mem_form;
size_t npl_mem_form_count(void);
void npl_mem_form_at(size_t i, npl_mem_form *out);
/* the words a variable must have to be loaded or stored by a register (1, 2, 3), 0 when any width is taken */
int npl_reg_words(const char *reg);
/* The relations: the SKP condition that skips the jump when the test is TRUE / FALSE, and whether the sides are exchanged. */
typedef struct
{
    const char *rel, *cc_true, *cc_false;
    int swap;
} npl_rel_form;
size_t npl_rel_form_count(void);
void npl_rel_form_at(size_t i, npl_rel_form *out);
/* The jump instructions written for a test against zero instead of SKP and JMP; near_only: only to a label not seen yet. */
typedef struct
{
    const char *reg;
    int on_true;
    const char *rel;
    int near_only;
    const char *mn;
} npl_jump_form;
size_t npl_jump_form_count(void);
void npl_jump_form_at(size_t i, npl_jump_form *out);

/* One name the compiler entered, for the editor (outline, go to definition, hover, completion). The records come from the
 * compiler's own symbol table, read when a name dies at RBUS or at the end of the text. Lines and columns are 1-based. */
enum
{
    NPL_SYM_SUBR = 1,
    NPL_SYM_ENTRY,
    NPL_SYM_LABEL,
    NPL_SYM_VAR,
    NPL_SYM_SYMBOL,
    NPL_SYM_FIELD
};
typedef struct
{
    int kind; /* NPL_SYM_SUBR: the body of a SUBR (line to end_line); NPL_SYM_ENTRY: an entry name of a SUBR; LABEL; VAR; SYMBOL: a
                               constant (value); FIELD: a name declared in a DISP */
    char name[8]; /* the name as the compiler keeps it: the first five characters, upper case */
    int line, col,
        end_col;  /* where the name stands where it was entered (end_col is one past it) */
    int end_line; /* NPL_SYM_SUBR: the line of its RBUS (0 when there is none) */
    int words;    /* VAR and FIELD: 1 INTEGER, 2 DOUBLE, 3 TRIPLE or REAL */
    int is_array, is_pointer;
    int defined;      /* LABEL: the label was written */
    long value;       /* SYMBOL */
    char routine[24]; /* the SUBR the name belongs to, or empty for a global name */
} npl_sym;

typedef struct
{
    char *mac; /* the MAC text, as the real compiler writes it to the object file */
    size_t mac_len;
    char *diag; /* the console text of the compile (messages and the end lines) */
    size_t diag_len;
    int errors;   /* number of errors; the compile is "n ERRORS DETECTED" */
    int *linemap; /* source line of every line of the text (for the tools that compare), or NULL */
    size_t nlinemap;
    npl_diag
        *diags; /* every message, in the order they were found (owned; npl_result_free frees it) */
    size_t ndiags;
    char *
        list; /* the listing file (NAME.LIST of the real compiler): the source lines with the messages after them */
    size_t list_len;
    npl_sym *
        syms; /* every name entered, SUBR bodies included, in the order they died or the text ended (owned) */
    size_t nsyms;
} npl_result;

/* Compile one NPL source (the lines of one @DEV unit; no @DEV line is needed). The result
 * strings are NUL terminated and owned by the caller; free them with npl_result_free.
 * Returns 0 when there were no errors in the source, 1 when there were, and -1 when memory ran out (the result is
 * then empty: all its pointers are NULL and its counts are 0). */
int npl_compile(const char *src, size_t len, npl_result *out);

/* Options. The default (npl_compile, or opt NULL) writes the console text exactly as the real compiler does; that form is
 * the one that is compared with NPL-1896D byte for byte and it never changes with an option. */
typedef struct
{
    int modern_messages; /* 1: console text as  file:line: error: plain words [NPL-1896D text]  and "n errors" */
    const char *file_name; /* the name shown in the modern messages (NULL: <input>) */
} npl_options;
int npl_compile_ex(const char *src, size_t len, const npl_options *opt, npl_result *out);
void npl_result_free(npl_result *r);

#endif
