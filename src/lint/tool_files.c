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

    /* "(user)" in front names a SINTRAN user area. There are no user areas on the
     * host, so it is dropped. */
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
