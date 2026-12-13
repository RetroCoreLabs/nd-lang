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
    if (c != NULL)
    {
        if (len != 0)
        {
            memcpy(c, text, len);
        }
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

    for (i = 0; i < tf->count; i++)
    {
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
    {
        free(tf->dirs[i]);
    }
    free(tf->dirs);
    tf->dirs = NULL;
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
    char *c;

    if (nd == NULL)
    {
        tf->failed = 1;
        return 0;
    }
    tf->dirs = nd;
    c = copy_bytes(dir, strlen(dir));
    if (c == NULL)
    {
        tf->failed = 1;
        return 0;
    }
    tf->dirs[tf->ndirs++] = c;
    return 1;
}

int tool_files_add_text(tool_files *tf, const char *name, const char *text, size_t len)
{
    tool_file *nf = (tool_file *)realloc(tf->files, (tf->count + 1) * sizeof *nf);
    char *n;
    char *t;

    if (nf == NULL)
    {
        tf->failed = 1;
        return 0;
    }
    tf->files = nf;
    n = copy_bytes(name, strlen(name));
    t = copy_bytes(text, len);
    if (n == NULL || t == NULL)
    {
        free(n);
        free(t);
        tf->failed = 1;
        return 0;
    }
    tf->files[tf->count].name = n;
    tf->files[tf->count].text = t;
    tf->files[tf->count].len = len;
    tf->count++;
    return 1;
}

const tool_file *tool_files_find(const tool_files *tf, const char *name)
{
    size_t i;

    for (i = 0; i < tf->count; i++)
    {
        if (strcmp(tf->files[i].name, name) == 0)
        {
            return &tf->files[i];
        }
    }
    return NULL;
}

/* The bytes are handed on exactly as they are in the file ("rb"): parity bits, CR LF
 * and all. Nothing is converted here; the front end is the one place that knows what
 * a SINTRAN text file is. There is no limit on the size but the memory. */
char *tool_read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *buf = NULL;
    size_t cap = 0;
    size_t n = 0;

    if (f == NULL)
    {
        return NULL;
    }
    for (;;)
    {
        size_t got;
        /* Always one byte of room left over, for the NUL at the end. */
        if (n + 1 >= cap)
        {
            size_t want = cap ? cap * 2 : 16384;
            char *nb = (char *)realloc(buf, want);
            if (nb == NULL)
            {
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
        {
            break;
        }
    }
    if (ferror(f))
    {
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
    const char *end = NULL;
    const char *p;
    size_t n;

    if (cap == 0)
    {
        return;
    }
    for (p = path; *p; p++)
    {
        if (*p == '/' || *p == '\\')
        {
            end = p;
        }
    }
    if (end == NULL)
    {
        snprintf(out, cap, ".");
        return;
    }
    n = (size_t)(end - path);
    if (n == 0)
    {
        n = 1; /* "/file": the directory is "/" itself */
    }
    if (n >= cap)
    {
        n = cap - 1;
    }
    memcpy(out, path, n);
    out[n] = 0;
}

int tool_include_file_name(const char *written, char *out, size_t cap)
{
    /* The file part of the name only ("(TCP-IP)SLIB:IMPT" -> "SLIB.IMPT"), by the one
     * mapping of the front-end library, planc_include_split (src/planc/fe/planc.h). The user
     * part is NOT thrown away by the look-up: tool_include below tries DIR/USER/FILE
     * before DIR/FILE (planc_include_find). BUGS.md A12, closed 2026-10-12: this
     * function used to be one of three copies of the mapping, and the three differed. */
    char user[64];
    return planc_include_split(written, user, sizeof user, out, cap);
}

/* Reads one candidate file for planc_include_find and keeps its text under its path, so
 * that the end of a diagnostic in this file can be worked out from the text later. The
 * same file included twice is kept once. */
static char *read_and_keep(void *ctx, const char *path, size_t *len)
{
    tool_files *tf = (tool_files *)ctx;
    char *text = tool_read_file(path, len);
    if (text != NULL && tool_files_find(tf, path) == NULL)
    {
        /* a failure sets tf->failed; the text is still handed to the front end */
        (void)tool_files_add_text(tf, path, text, *len);
    }
    return text;
}

/* The order of the directories is the caller's: planc --lint puts the directory of the
 * source first and then each -I in the order given (planc_lint_run), the language
 * server the directory of the open file and then includePaths (publish_diagnostics
 * and analyse_document in src/planc/lsp/server.c). Inside each directory the places are
 * those of planc_include_find: with "(USER)" the file DIR/USER/FILE in every directory
 * before DIR/FILE in any; without it DIR/FILE, then DIR/SYSTEM/FILE. The source is named
 * by the host path it was found under.
 *
 * LIMITS:
 *   - the file is always read from DISK. The language server does not look among its
 *     open documents, so an included file that is open in the editor with changes
 *     that are not saved is analysed as it was saved (docs/tools/lsp-notes.md);
 *   - the host name is in capitals. On a file system that tells capitals from small
 *     letters a file kept as "slib.impt" is not found;
 *   - NULL makes the front end report PLANC_D_INCLUDE_NOT_FOUND (F1003) and go on.
 *     The real compiler stops the whole compile there with [SINTRAN ERROR 56B] and
 *     no summary line (probe PRE05, docs/measurements/
 *     preprocessor-keywords-2026-10-11.md); a tool goes on so that the rest of the
 *     file is still checked. rule_output_width in lint.c keeps quiet after it;
 *   - a written name that does not fit (a file part of 294 characters or more, a user
 *     of 63 or more) is "not found": a name is never cut short. */
planc_source *tool_include(void *user, const char *name)
{
    tool_files *tf = (tool_files *)user;
    return planc_include_find(name, (const char *const *)tf->dirs, tf->ndirs, read_and_keep, tf,
                              NULL, 0);
}

/* MUST STAY IN STEP WITH the reader of the front end (take_eol and raw_at in
 * src/planc/fe/lexer.c): a line ends
 * with CR LF, LF or CR alone, bit 7 of every byte is a parity bit and is dropped, and
 * a column is one byte. If the front end ever counts lines another way, the end
 * positions of every finding go wrong here and nowhere else. The language server has
 * the same walk three more times (semantic_tokens, position_offset and
 * write_offset_position in src/planc/lsp/server.c).
 * LIMIT: because a lone CR and a mix of CR LF and LF are simply line ends here and in
 * the front end, the old linter's rules 50 and 52 (a stray carriage return, mixed line
 * ends) have no place to be reported from: docs/tools/lint-rules.md section 2. A file
 * whose lines end CR CR LF once made every "&" continuation an error
 * (tests/corpus/README.md); nothing here warns about such a file. */
void tool_end_position(const char *text, size_t len, uint32_t offset, uint32_t length,
                       uint32_t line, uint32_t column, uint32_t *end_line, uint32_t *end_column)
{
    size_t pos = offset;
    uint32_t left = length;

    while (left > 0 && pos < len)
    {
        /* Bit 7 is the parity bit of a SINTRAN text file; the front end ignores it. */
        char c = (char)(text[pos] & 0x7F);
        pos++;
        left--;
        if (c == '\r')
        {
            /* CR LF is one line end. */
            if (pos < len && (text[pos] & 0x7F) == '\n' && left > 0)
            {
                pos++;
                left--;
            }
            line++;
            column = 1;
        }
        else if (c == '\n')
        {
            line++;
            column = 1;
        }
        else
        {
            column++;
        }
    }
    *end_line = line;
    *end_column = column;
}
