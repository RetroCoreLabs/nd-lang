/*
 * lint.h - what the linter and the language server share: reading files, finding
 * $INCLUDE files on the host, and the list of findings for one source.
 *
 * Everything here uses the front end through planc.h only.
 */
#ifndef PLANC_LINT_H
#define PLANC_LINT_H

#include <stddef.h>
#include <stdint.h>

#include "json.h"
#include "planc.h"

/* ---- files ------------------------------------------------------------------------- */

/* One text that was analysed: the source itself or a file it includes. */
typedef struct
{
    char *name; /* the name the front end was given for it */
    char *text;
    size_t len;
} tool_file;

/* The texts read for one analysis, and the directories $INCLUDE files are looked for in. */
typedef struct
{
    tool_file *files;
    size_t count;
    char **dirs; /* searched in this order */
    size_t ndirs;
    int failed; /* 1: the memory ran out somewhere */
} tool_files;

/**
 * @brief Starts an empty list.
 *
 * @param tf  out: the list
 */
void tool_files_init(tool_files *tf);

/**
 * @brief Frees the texts and the directories and clears `failed`.
 *
 * @param tf  the list; it is empty afterwards
 */
void tool_files_free(tool_files *tf);

/**
 * @brief Forgets the texts but keeps the directories.
 *
 * @param tf  the list
 */
void tool_files_clear_texts(tool_files *tf);

/**
 * @brief Forgets the directories but keeps the texts.
 *
 * @param tf  the list
 */
void tool_files_clear_dirs(tool_files *tf);

/**
 * @brief Adds a directory $INCLUDE files are looked for in, after the ones there are.
 *
 * @param tf   the list
 * @param dir  the directory; it is copied
 * @return 1 on success; 0 if the memory ran out, and then `tf->failed` is set.
 */
int tool_files_add_dir(tool_files *tf, const char *dir);

/**
 * @brief Keeps a copy of a text under a name.
 *
 * @param tf    the list
 * @param name  the name; it is copied
 * @param text  the text; it is copied
 * @param len   its length in bytes
 * @return 1 on success; 0 if the memory ran out, and then `tf->failed` is set.
 */
int tool_files_add_text(tool_files *tf, const char *name, const char *text, size_t len);

/**
 * @brief Finds a kept text by its name.
 *
 * @param tf    the list
 * @param name  the name it was added under
 * @return the entry, which stays valid until the list changes; NULL if there is none.
 */
const tool_file *tool_files_find(const tool_files *tf, const char *name);

/**
 * @brief Reads a whole file, byte for byte.
 *
 * @param path  the file
 * @param len   out: the number of bytes read
 * @return the bytes with a NUL after them (the caller frees them); NULL if the file
 *         cannot be read or the memory ran out.
 */
char *tool_read_file(const char *path, size_t *len);

/**
 * @brief The directory part of a path ("." if there is none). Both / and \ end a directory.
 *
 * @param path  the path
 * @param out   out: the directory, ending in a zero byte (cut to fit)
 * @param cap   the size of `out` in bytes; 0 writes nothing
 */
void tool_dir_of(const char *path, char *out, size_t cap);

/**
 * @brief Turns a SINTRAN file name as written after $INCLUDE into a host file name.
 *
 *     (TCP-IP)SLIB:IMPT   ->  SLIB.IMPT      the "(user)" part is dropped
 *     XMP-B02:DEFS        ->  XMP-B02.DEFS   ":" becomes "."
 *     screen              ->  SCREEN.SYMB    the default type is SYMB (RM 10695)
 *
 * Letters are made upper case, as SINTRAN does. This is the same rule the unit tests of
 * the front end use (tests/unit/test_files.c). The compiler driver has a third copy
 * (find_include in src/planc/driver/planc.c); the three must give the same name. What this
 * mapping does NOT do that SINTRAN does (the user's directory, then SYSTEM) is said at
 * the function in tool_files.c.
 *
 * @param written  the name as written in the source
 * @param out      out: the host file name
 * @param cap      the size of `out` in bytes
 * @return nonzero on success; 0 if the name does not fit.
 */
int tool_include_file_name(const char *written, char *out, size_t cap);

/**
 * @brief The planc_options.include function.
 *
 * The file is looked for in each directory of the list in turn, and the text that is
 * found is kept in the list under its host path, which is also the name the front end
 * gets for it.
 *
 * @param user  a tool_files
 * @param name  the name as written after $INCLUDE
 * @return the source; NULL if no file was found (the front end then reports F1003).
 */
planc_source *tool_include(void *user, const char *name);

/* ---- findings ---------------------------------------------------------------------- */

/* One line of output: a diagnostic of the front end or the result of a lint rule.
 * Lines and columns are 1-based and count bytes; the end is the position just after
 * the last character. (Bytes, not characters of some wider coding: PLANC source is
 * 7-bit with an optional parity bit, so a byte is a character. The language server
 * relies on that for its positions - the note POSITIONS at the top of
 * src/planc/lsp/server.c.) */
typedef struct
{
    planc_severity severity;
    char id[12];       /* see docs/tools/lint-rules.md: C..., F... or L...  */
    int from_compiler; /* 1: the text is the real compiler's own            */
    int from_front_end; /* 1: a message of the front end (id C... or F...);
                           0: a lint rule of ours (id L...)                 */
    planc_diag_id diag; /* the front end's message id when from_front_end;
                           its PLANCnnn code: planc_message_of(diag)->code  */
    char *file;       /* the name of the text the position is in           */
    uint32_t line;
    uint32_t column;
    uint32_t end_line;
    uint32_t end_column;
    uint32_t global_line; /* the line number the real compiler prints          */
    uint32_t seq;         /* the order the finding was made in: for a message of
                             the front end the order the compiler gives them,
                             which the sort by position does not keep          */
    char *text;
    /* Where to show the finding in the source that was analysed. For a finding in the
     * source itself (in_source = 1) this is the position above once more. For a finding
     * in an included file it is the $INCLUDE command of the source through which the
     * file came in. An editor shows one file at a time, and this is the place in it. */
    int in_source;
    uint32_t src_line;
    uint32_t src_column;
    uint32_t src_end_line;
    uint32_t src_end_column;
} lint_finding;

typedef struct
{
    lint_finding *v;
    size_t n;
    size_t cap;
    int failed; /* 1: the memory ran out; the list is not complete   */
} lint_findings;

/**
 * @brief Starts an empty list of findings.
 *
 * @param f  out: the list
 */
void lint_findings_init(lint_findings *f);

/**
 * @brief Frees the findings and the list.
 *
 * @param f  the list; it is empty afterwards
 */
void lint_findings_free(lint_findings *f);

/**
 * @brief Runs the front end on one source and then the lint rules on its tokens.
 *
 * The findings are added to `out` in the order of the lines as the compiler reads them
 * (through the included files). `files` gives the include directories; the texts that are
 * read are added to it, the source itself under `name`.
 *
 * RULE: every malformed token is reported. The front end is run with no limit on
 * chained ILLEGAL CHARACTER errors (planc_options.max_chained_illegal_characters = 0);
 * only the compiler driver gives up after four as the real compiler does (decided
 * 2026-10-12, docs/measurements/lexer-2026-10-11.md). The language server calls this
 * function for its diagnostics, so there is one place to keep that true.
 * LIMIT: the lint rules see tokens only. What a name is bound to, its type and where
 * it is used are not asked for (docs/tools/needed-from-front-end.md).
 *
 * @param name    the name of the source
 * @param text    the source
 * @param len     its length in bytes
 * @param files   the include directories; the texts that are read are added to it
 * @param target  100, 500 or 0 for the default
 * @param out     the list the findings are added to
 * @return nonzero normally; 0 only when the memory ran out.
 */
int lint_analyse(const char *name, const char *text, size_t len, tool_files *files, int target,
                 lint_findings *out);

/* One name a file exports or imports, as the ND-100 BRF loader sees it: for the pass over
 * all files of one lint run (rules L005 and L007, lint_cross_file_exports_100). */
typedef struct
{
    char *file;      /* the name of the source, as given to lint_analyse_exports      */
    char *name;      /* the declared name, as written                                 */
    char *type_text; /* the declaration's text (planc_symbol_info.type_text), or NULL */
    int imported;    /* 1: an IMPORT (L007 only); 0: a declaration named in an EXPORT */
    int has_key;     /* 1: type_key holds planc_symbol_type_key for the ND-100        */
    char type_key[256];
    char linked[8];/* the linked name: ALIAS text, else the name in upper case, cut to 7 */
    uint32_t line;
    uint32_t column;
    uint32_t end_line;
    uint32_t end_column;
    uint32_t global_line;
} lint_export;

typedef struct
{
    lint_export *v;
    size_t n;
    size_t cap;
    int failed; /* 1: the memory ran out; the list is not complete */
} lint_exports;

/**
 * @brief Starts an empty list of exported names.
 *
 * @param e  out: the list
 */
void lint_exports_init(lint_exports *e);

/**
 * @brief Frees the names and the list.
 *
 * @param e  the list; it is empty afterwards
 */
void lint_exports_free(lint_exports *e);

/**
 * @brief lint_analyse, and with target 100 also keeps the names the source exports.
 *
 * Does what lint_analyse does. When `target` is 100 and `exports` is not NULL, every
 * declaration of the source itself that is named in an EXPORT (the same names rule L004
 * compares) is added to `exports` with its linked name, and so is every IMPORT of the
 * source itself (for rule L007), each with its ND-100 type key. With another target nothing is
 * added: PLANC-500 G has no 7-character limit.
 *
 * @param exports  the list the exported names are added to, or NULL
 * @return nonzero normally; 0 only when the memory ran out.
 */
int lint_analyse_exports(const char *name, const char *text, size_t len, tool_files *files,
                         int target, lint_findings *out, lint_exports *exports);

/**
 * @brief Rules L005 and L007, over all files of one lint run (ND-100).
 *
 * `exports` holds the names of all files, the files in the order they were given.
 * L005: an export whose linked name an export of an EARLIER file already has gets one
 * finding at its name. Two exports of the same file are not compared here (that is L004).
 * L007: an IMPORT whose linked name is first exported (the files in the order given) by
 * ANOTHER file, under a type key that differs, gets one finding at its name. An IMPORT
 * whose first export is in its own file is left to L006.
 * The findings are added to the end of `out`, all L005 ones first.
 *
 * @param exports  the names of all files, from lint_analyse_exports
 * @param out      the list the findings are added to
 */
void lint_cross_file_exports_100(const lint_exports *exports, lint_findings *out);

/**
 * @brief Where a stretch of text ends.
 *
 * A line ends with CR LF, LF or CR, as the front end reads them.
 *
 * @param text        the text
 * @param len         its length in bytes
 * @param offset      the byte where the stretch starts
 * @param length      the length of the stretch in bytes
 * @param line        the line of `offset` (1-based)
 * @param column      the column of `offset` (1-based)
 * @param end_line    out: the line just after the last character
 * @param end_column  out: the column just after the last character
 */
void tool_end_position(const char *text, size_t len, uint32_t offset, uint32_t length,
                       uint32_t line, uint32_t column, uint32_t *end_line, uint32_t *end_column);

/* ---- modern messages ---------------------------------------------------------------- */

/* One message as the modern form prints it (lint_render_modern). */
typedef struct
{
    const char *file;
    uint32_t line;
    uint32_t column;
    uint32_t end_line;
    uint32_t end_column; /* just after the last character; on another line: to the line end */
    planc_severity severity;
    const char *code; /* C004, F1003, L001 ... */
    const char *text; /* the modern text */
    const char *help; /* "" or NULL: no help line */
    const char *src;  /* the text of `file`, or NULL: no source line is printed */
    size_t src_len;
} lint_modern_msg;

/**
 * @brief Writes one message in the modern form:
 *
 *     file:line:column: error[C004]: 'B' is not declared
 *        3 |   B := 1
 *          |   ^
 *     help: declare it before it is used, for example 'INTEGER : B'
 *
 * The source line and the marker line only when the text of the file is given and has the
 * line; the help line only when there is one. The compiler (src/planc/driver/planc.c) and
 * planc --lint write their messages with this function.
 *
 * @param out  the output
 * @param m    the message
 */
void lint_render_modern(sbuf *out, const lint_modern_msg *m);

/**
 * @brief The help line of a front-end finding, from its text and its source line.
 *
 * @param diag  the front end's message id
 * @param text  the real text
 * @param src   the text of the file, or NULL
 * @param len   its length
 * @param line  the finding's line
 * @param buf   out: the help, "" when none
 * @param n     the size of buf
 */
void lint_modern_help(planc_diag_id diag, const char *text, const char *src, size_t len,
                      uint32_t line, char *buf, size_t n);

/**
 * @brief planc_line_part() for a line of a whole text.
 *
 * @param src     the text, or NULL (gives 0)
 * @param len     its length
 * @param line    the line, 1-based
 * @param column  the column, 1-based
 * @return the statement of the line the column is in, 0 for the first
 */
uint32_t lint_line_part(const char *src, size_t len, uint32_t line, uint32_t column);

/**
 * @brief The text planc --explain CODE prints: the code, the modern text, the long help (the
 * table's plain sentence), the help line and the real compiler's text.
 *
 * @param out   the output
 * @param code  the code as typed: C004, F1003 or PLANC004
 * @return 1 when the code is in the table; 0 (nothing written) when it is not.
 */
int lint_explain(sbuf *out, const char *code);

/* ---- the command ------------------------------------------------------------------- */

/**
 * @brief The whole of planc --lint except printing.
 *
 * @param argc  the number of arguments
 * @param argv  the arguments; argv[0] is skipped
 * @param out   gets what belongs on standard output
 * @param err   gets what belongs on standard error
 * @return the exit status: 0 no errors (there may be warnings); 1 at least one error;
 *         2 a file could not be read, or the arguments were wrong.
 */
int planc_lint_run(int argc, char **argv, sbuf *out, sbuf *err);

#endif /* PLANC_LINT_H */
