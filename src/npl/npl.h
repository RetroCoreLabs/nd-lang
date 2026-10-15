/* npl.h - the NPL (NORD PL) compiler: NPL source text in, MAC assembly text out.
 *
 * This is a re-implementation of the 1979 compiler (NPL-1896D). Its output is compared byte
 * for byte with what the real compiler wrote on the ND-100 oracle lane (tests/npl/probes,
 * *.mac golden files made by tools/oracle/run-probes-npl.sh). See docs/npl/plan.md.
 *
 * The compiler shares no code with src/fe (the PLANC front end).
 */
#ifndef NPL_H
#define NPL_H

#include <stddef.h>

/* One message of the compiler, as a record: what an editor, a test or a log works from. The text of the console is written
 * from the same record. Lines and columns are 1-based; end_col is one past the last character of the range, or 0 when the
 * range runs to the end of the line. */
enum { NPL_DIAG_ERROR = 1, NPL_DIAG_WARNING = 2, NPL_DIAG_NOTE = 3 };
typedef struct {
    int severity;           /* NPL_DIAG_ERROR, NPL_DIAG_WARNING, NPL_DIAG_NOTE */
    char code[8];           /* fixed code of the message, "NPL001" ...; npl_error_info_at gives the whole table */
    int line, col;          /* where the range starts */
    int end_line, end_col;  /* where it ends */
    char message[160];      /* plain modern text */
    char classic[128];      /* the text of the real compiler (NPL-1896D) without its line number */
    char routine[24];       /* the SUBR the message was found in, or empty */
    char element[8];        /* the name the message is about, as the real compiler shows it, or empty */
} npl_diag;

/* The table of messages: code, text of the real compiler, plain text. */
typedef struct {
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

typedef struct {
    char *mac;       /* the MAC text, as the real compiler writes it to the object file */
    size_t mac_len;
    char *diag;      /* the console text of the compile (messages and the end lines) */
    size_t diag_len;
    int errors;      /* number of errors; the compile is "n ERRORS DETECTED" */
    int *linemap;    /* source line of every line of the text (for the tools that compare), or NULL */
    size_t nlinemap;
    npl_diag *diags; /* every message, in the order they were found (owned; npl_result_free frees it) */
    size_t ndiags;
    char *list;      /* the listing file (NAME.LIST of the real compiler): the source lines with the messages after them */
    size_t list_len;
} npl_result;

/* Compile one NPL source (the lines of one @DEV unit; no @DEV line is needed). The result
 * strings are NUL terminated and owned by the caller; free them with npl_result_free. */
int npl_compile(const char *src, size_t len, npl_result *out);

/* Options. The default (npl_compile, or opt NULL) writes the console text exactly as the real compiler does; that form is
 * the one that is compared with NPL-1896D byte for byte and it never changes with an option. */
typedef struct {
    int modern_messages;     /* 1: console text as  file:line: error: plain words [NPL-1896D text]  and "n errors" */
    const char *file_name;   /* the name shown in the modern messages (NULL: <input>) */
} npl_options;
int npl_compile_ex(const char *src, size_t len, const npl_options *opt, npl_result *out);
void npl_result_free(npl_result *r);

#endif
