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
typedef struct {
    char  *name;     /* the name the front end was given for it */
    char  *text;
    size_t len;
} tool_file;

/* The texts read for one analysis, and the directories $INCLUDE files are looked for in. */
typedef struct {
    tool_file *files;
    size_t     count;
    char     **dirs;     /* searched in this order */
    size_t     ndirs;
    int        failed;   /* 1: the memory ran out somewhere */
} tool_files;

void tool_files_init(tool_files *tf);
void tool_files_free(tool_files *tf);
/* Forgets the texts but keeps the directories. */
void tool_files_clear_texts(tool_files *tf);
/* Forgets the directories but keeps the texts. */
void tool_files_clear_dirs(tool_files *tf);
int  tool_files_add_dir(tool_files *tf, const char *dir);                 /* 0: no memory */
int  tool_files_add_text(tool_files *tf, const char *name, const char *text, size_t len);
const tool_file *tool_files_find(const tool_files *tf, const char *name);

/* Reads a whole file. Returns the bytes (to be freed, with a NUL after them) and sets
 * *len, or NULL if the file cannot be read. */
char *tool_read_file(const char *path, size_t *len);

/* The directory part of a path ("." if there is none). Both / and \ end a directory. */
void tool_dir_of(const char *path, char *out, size_t cap);

/* Turns a SINTRAN file name as written after $INCLUDE into a host file name:
 *     (TCP-IP)SLIB:IMPT   ->  SLIB.IMPT      the "(user)" part is dropped
 *     XMP-B02:DEFS        ->  XMP-B02.DEFS   ":" becomes "."
 *     screen              ->  SCREEN.SYMB    the default type is SYMB (RM 10695)
 * Letters are made upper case, as SINTRAN does. This is the same rule the unit tests of
 * the front end use (tests/unit/test_files.c). Returns 0 if the name does not fit.
 * The compiler driver has a third copy (find_include in src/driver/planc.c); the
 * three must give the same name. What this mapping does NOT do that SINTRAN does
 * (the user's directory, then SYSTEM) is said at the function in tool_files.c. */
int tool_include_file_name(const char *written, char *out, size_t cap);

/* The planc_options.include function. `user` is a tool_files: the file is looked for in
 * each of its directories in turn, and the text that is found is kept in the list under
 * its host path, which is also the name the front end gets for it. */
planc_source *tool_include(void *user, const char *name);

/* ---- findings ---------------------------------------------------------------------- */

/* One line of output: a diagnostic of the front end or the result of a lint rule.
 * Lines and columns are 1-based and count bytes; the end is the position just after
 * the last character. (Bytes, not characters of some wider coding: PLANC source is
 * 7-bit with an optional parity bit, so a byte is a character. The language server
 * relies on that for its positions - the note POSITIONS at the top of
 * src/lsp/server.c.) */
typedef struct {
    planc_severity severity;
    char           id[12];         /* see docs/tools/lint-rules.md: C..., F... or L...  */
    int            from_compiler;  /* 1: the text is the real compiler's own            */
    char          *file;           /* the name of the text the position is in           */
    uint32_t       line, column, end_line, end_column;
    uint32_t       global_line;    /* the line number the real compiler prints          */
    char          *text;
    /* Where to show the finding in the source that was analysed. For a finding in the
     * source itself (in_source = 1) this is the position above once more. For a finding
     * in an included file it is the $INCLUDE command of the source through which the
     * file came in. An editor shows one file at a time, and this is the place in it. */
    int            in_source;
    uint32_t       src_line, src_column, src_end_line, src_end_column;
} lint_finding;

typedef struct {
    lint_finding *v;
    size_t        n, cap;
    int           failed;          /* 1: the memory ran out; the list is not complete   */
} lint_findings;

void lint_findings_init(lint_findings *f);
void lint_findings_free(lint_findings *f);

/* Runs the front end on one source and then the lint rules on its tokens. The findings
 * are added to `out` in the order of the lines as the compiler reads them (through the
 * included files). `files` gives the include directories; the texts that are read are
 * added to it, the source itself under `name`. `target` is 100, 500 or 0 for the
 * default. Returns 0 only when the memory ran out.
 *
 * RULE: every malformed token is reported. The front end is run with no limit on
 * chained ILLEGAL CHARACTER errors (planc_options.max_chained_illegal_characters = 0);
 * only the compiler driver gives up after four as the real compiler does (decided
 * 2026-10-12, docs/measurements/lexer-2026-10-11.md). The language server calls this
 * function for its diagnostics, so there is one place to keep that true.
 * LIMIT: the lint rules see tokens only. What a name is bound to, its type and where
 * it is used are not asked for (docs/tools/needed-from-front-end.md). */
int lint_analyse(const char *name, const char *text, size_t len, tool_files *files,
                 int target, lint_findings *out);

/* Where a stretch of text ends. It starts at byte `offset` of `text`, which is line
 * `line`, column `column` (both 1-based), and is `length` bytes long. A line ends with
 * CR LF, LF or CR, as the front end reads them. */
void tool_end_position(const char *text, size_t len, uint32_t offset, uint32_t length,
                       uint32_t line, uint32_t column, uint32_t *end_line,
                       uint32_t *end_column);

/* ---- the command ------------------------------------------------------------------- */

/* The whole of planc --lint except printing: reads the arguments (argv[0] is skipped),
 * does the work, puts what belongs on standard output into `out` and what belongs on
 * standard error into `err`, and returns the exit status:
 *     0  no errors (there may be warnings)
 *     1  at least one error
 *     2  a file could not be read, or the arguments were wrong */
int planc_lint_run(int argc, char **argv, sbuf *out, sbuf *err);

#endif /* PLANC_LINT_H */
