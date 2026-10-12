/*
 * tool_files.c - reading files and finding $INCLUDE files on the host. See lint.h.
 */
#include "lint.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A copy of `len` bytes with a NUL after them, or NULL. */
static char *copy_bytes(const char *text, size_t len)
{
    char *c = (char *)malloc(len + 1);
    if (c != NULL) {
        if (len != 0)
            memcpy(c, text, len);
        c[len] = 0;
    }
    return c;
}

void tool_files_init(tool_files *tf)
{
    memset(tf, 0, sizeof *tf);
}

void tool_files_clear_texts(tool_files *tf)
{
    size_t i;

    for (i = 0; i < tf->count; i++) {
        free(tf->files[i].name);
        free(tf->files[i].text);
    }
    free(tf->files);
    tf->files = NULL;
    tf->count = 0;
}

void tool_files_clear_dirs(tool_files *tf)
{
    size_t i;

    for (i = 0; i < tf->ndirs; i++)
        free(tf->dirs[i]);
    free(tf->dirs);
    tf->dirs  = NULL;
    tf->ndirs = 0;
}

void tool_files_free(tool_files *tf)
{
    tool_files_clear_texts(tf);
    tool_files_clear_dirs(tf);
    tf->failed = 0;
}

int tool_files_add_dir(tool_files *tf, const char *dir)
{
    char **nd = (char **)realloc(tf->dirs, (tf->ndirs + 1) * sizeof *nd);
    char  *c;

    if (nd == NULL) {
        tf->failed = 1;
        return 0;
    }
    tf->dirs = nd;
    c = copy_bytes(dir, strlen(dir));
    if (c == NULL) {
        tf->failed = 1;
        return 0;
    }
    tf->dirs[tf->ndirs++] = c;
    return 1;
}

int tool_files_add_text(tool_files *tf, const char *name, const char *text, size_t len)
{
    tool_file *nf = (tool_file *)realloc(tf->files, (tf->count + 1) * sizeof *nf);
    char      *n, *t;

    if (nf == NULL) {
        tf->failed = 1;
        return 0;
    }
    tf->files = nf;
    n = copy_bytes(name, strlen(name));
    t = copy_bytes(text, len);
    if (n == NULL || t == NULL) {
        free(n);
        free(t);
        tf->failed = 1;
        return 0;
    }
    tf->files[tf->count].name = n;
    tf->files[tf->count].text = t;
    tf->files[tf->count].len  = len;
    tf->count++;
    return 1;
}

const tool_file *tool_files_find(const tool_files *tf, const char *name)
{
    size_t i;

    for (i = 0; i < tf->count; i++)
        if (strcmp(tf->files[i].name, name) == 0)
            return &tf->files[i];
    return NULL;
}

/* The bytes are handed on exactly as they are in the file ("rb"): parity bits, CR LF
 * and all. Nothing is converted here; the front end is the one place that knows what
 * a SINTRAN text file is. There is no limit on the size but the memory. */
char *tool_read_file(const char *path, size_t *len)
{
    FILE  *f = fopen(path, "rb");
    char  *buf = NULL;
    size_t cap = 0, n = 0;

    if (f == NULL)
        return NULL;
    for (;;) {
        size_t got;
        /* Always one byte of room left over, for the NUL at the end. */
        if (n + 1 >= cap) {
            size_t want = cap ? cap * 2 : 16384;
            char  *nb   = (char *)realloc(buf, want);
            if (nb == NULL) {
                free(buf);
                fclose(f);
                return NULL;
            }
            buf = nb;
            cap = want;
        }
        got = fread(buf + n, 1, cap - n - 1, f);
        n += got;
        if (got == 0)
            break;
    }
    if (ferror(f)) {
        /* Also the way a directory fails: it opens, and the first read is an error. */
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    buf[n] = 0;
    *len = n;
    return buf;
}

void tool_dir_of(const char *path, char *out, size_t cap)
{
    const char *end = NULL, *p;
    size_t      n;

    if (cap == 0)
        return;
    for (p = path; *p; p++)
        if (*p == '/' || *p == '\\')
            end = p;
    if (end == NULL) {
        snprintf(out, cap, ".");
        return;
    }
    n = (size_t)(end - path);
    if (n == 0)
        n = 1;                      /* "/file": the directory is "/" itself */
    if (n >= cap)
        n = cap - 1;
    memcpy(out, path, n);
    out[n] = 0;
}

int tool_include_file_name(const char *written, char *out, size_t cap)
{
    size_t n = 0;
    int    has_type = 0;

    /* MUST STAY IN STEP WITH two other copies of this mapping - test_include in
     * tests/unit/test_files.c and find_include in src/driver/plancc.c - and with what
     * docs/tools/lint-rules.md says at the top. The mapping is not in the front end:
     * planc.h hands the written name to whoever gave the include function. So a
     * change of the rule in one copy makes the linter, the compiler and the tests
     * read different files for one source.
     * Two differences that are there today: the other two copies CUT a name that is
     * too long (this one refuses it), and they give the front end the bare file name
     * (SLIB.IMPT) as the name of the source, where tool_include gives the whole host
     * path - so the file name in a message about an included file is not the same
     * text from planc-lint as from plancc.
     *
     * "(user)" in front names a SINTRAN user area. There are no user areas on the
     * host, so it is dropped.
     * LIMIT: that is NOT what SINTRAN does. There the file is looked for in the
     * named user's directory, and a name without "(user)" in the own directory and
     * then on SYSTEM. Here "(A)X" and "(B)X" are one file, the first X:SYMB found in
     * the directory list. A project with two include files of one name under two
     * users gets the wrong one, with no message.
     * A "(" that is never closed is kept as part of the name ("(UNCLOSED.SYMB").
     * A version number after the type (";1") and a name cut short, both of which
     * SINTRAN takes, are not handled: the name is used as written. */
    if (written[0] == '(') {
        const char *close = strchr(written, ')');
        if (close != NULL)
            written = close + 1;
    }
    for (; *written; written++) {
        if (n + 6 >= cap)           /* room for ".SYMB" and the NUL */
            return 0;
        if (*written == ':') {
            out[n++] = '.';
            has_type = 1;
        } else {
            out[n++] = (char)toupper((unsigned char)*written);
        }
    }
    out[n] = 0;
    if (!has_type)
        strcpy(out + n, ".SYMB");   /* the default file type, RM 10695 */
    return 1;
}

/* The order of the directories is the caller's: planc-lint puts the directory of the
 * source first and then each -I in the order given (planc_lint_run), the language
 * server the directory of the open file and then includePaths (publish_diagnostics
 * and analyse_document in src/lsp/server.c). The first file found wins.
 *
 * LIMITS:
 *   - the file is always read from DISK. The language server does not look among its
 *     open documents, so an included file that is open in the editor with changes
 *     that are not saved is analysed as it was saved (docs/tools/lsp-notes.md);
 *   - the host name is in capitals (tool_include_file_name). On a file system that
 *     tells capitals from small letters a file kept as "slib.impt" is not found;
 *   - NULL makes the front end report PLANC_D_INCLUDE_NOT_FOUND (F1003) and go on.
 *     The real compiler stops the whole compile there with [SINTRAN ERROR 56B] and
 *     no summary line (probe PRE05, docs/measurements/
 *     preprocessor-keywords-2026-10-11.md); a tool goes on so that the rest of the
 *     file is still checked. rule_output_width in lint.c keeps quiet after it;
 *   - a written name of 294 characters or more does not fit `file` and is "not
 *     found". */
planc_source *tool_include(void *user, const char *name)
{
    tool_files *tf = (tool_files *)user;
    char        file[300];
    size_t      d;

    if (!tool_include_file_name(name, file, sizeof file))
        return NULL;
    for (d = 0; d < tf->ndirs; d++) {
        sbuf          path;
        char         *text;
        size_t        len = 0;
        planc_source *src;

        sbuf_init(&path);
        sbuf_adds(&path, tf->dirs[d]);
        sbuf_addc(&path, '/');
        sbuf_adds(&path, file);
        if (path.failed) {
            sbuf_free(&path);
            tf->failed = 1;
            return NULL;
        }
        text = tool_read_file(path.data, &len);
        if (text == NULL) {
            sbuf_free(&path);
            continue;               /* not in this directory: try the next */
        }
        /* Kept under its path, so that the end of a diagnostic in this file can be
         * worked out from the text later. The same file included twice is kept once. */
        if (tool_files_find(tf, path.data) == NULL)
            tool_files_add_text(tf, path.data, text, len);
        src = planc_source_from_buffer(path.data, text, len);
        free(text);
        sbuf_free(&path);
        return src;
    }
    return NULL;
}

/* MUST STAY IN STEP WITH the reader of the front end (take_eol and raw_at in
 * src/fe/lexer.c): a line ends
 * with CR LF, LF or CR alone, bit 7 of every byte is a parity bit and is dropped, and
 * a column is one byte. If the front end ever counts lines another way, the end
 * positions of every finding go wrong here and nowhere else. The language server has
 * the same walk three more times (semantic_tokens, position_offset and
 * write_offset_position in src/lsp/server.c).
 * LIMIT: because a lone CR and a mix of CR LF and LF are simply line ends here and in
 * the front end, the old linter's rules 50 and 52 (a stray carriage return, mixed line
 * ends) have no place to be reported from: docs/tools/lint-rules.md section 2. A file
 * whose lines end CR CR LF once made every "&" continuation an error
 * (tests/corpus/README.md); nothing here warns about such a file. */
void tool_end_position(const char *text, size_t len, uint32_t offset, uint32_t length,
                       uint32_t line, uint32_t column, uint32_t *end_line,
                       uint32_t *end_column)
{
    size_t   pos = offset;
    uint32_t left = length;

    while (left > 0 && pos < len) {
        /* Bit 7 is the parity bit of a SINTRAN text file; the front end ignores it. */
        char c = (char)(text[pos] & 0x7F);
        pos++;
        left--;
        if (c == '\r') {
            /* CR LF is one line end. */
            if (pos < len && (text[pos] & 0x7F) == '\n' && left > 0) {
                pos++;
                left--;
            }
            line++;
            column = 1;
        } else if (c == '\n') {
            line++;
            column = 1;
        } else {
            column++;
        }
    }
    *end_line   = line;
    *end_column = column;
}
