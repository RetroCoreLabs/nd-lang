/*
 * frame.c - reading one frame of the Language Server Protocol's base protocol.
 *
 * A frame is (LSP 3.17, "Base Protocol"):
 *
 *     Content-Length: 123\r\n
 *     Content-Type: application/vscode-jsonrpc; charset=utf-8\r\n      (may be left out)
 *     \r\n
 *     <123 bytes of JSON>
 *
 * Header names are compared without case. A header line may end with LF alone; that is
 * not in the protocol but costs nothing to take. Content-Type is read and ignored: the
 * only character set the protocol has is UTF-8.
 *
 * NOT VERIFIED: the header form above is not in the machine-readable specification
 * the names in server.c were checked against. It was written from memory of the
 * specification's text and is on the owner's list to check (docs/tools/lsp-notes.md
 * section 3, the list at the end). It worked once against a Node script
 * (section 4 there); no editor has been tried.
 *
 * Content-Length counts BYTES of the body, not characters. main.c therefore puts the
 * two streams into binary mode on Windows; a text-mode stream would change the count.
 *
 * What a bad frame costs: when the header is bad the length of the body is not known,
 * so the body is read as header lines until an empty line comes, and each such try is
 * answered with one parse error (lsp_bad_frame). One broken message can so give more
 * than one error answer before reading is back in step.
 */
#include "frame.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* The longest header line that is looked at. A longer one is read to its end and the
 * frame is refused. 512 is a number chosen here; the two headers the protocol has are
 * far shorter. It comes from no document. */
#define MAX_HEADER_LINE 512

/* 1 if the line starts with `name` (letters compared without case) and a colon. */
static int header_is(const char *line, const char *name)
{
    size_t i;

    for (i = 0; name[i]; i++)
    {
        char a = line[i];
        char b = name[i];
        if (a >= 'A' && a <= 'Z')
        {
            a = (char)(a - 'A' + 'a');
        }
        if (b >= 'A' && b <= 'Z')
        {
            b = (char)(b - 'A' + 'a');
        }
        if (a != b)
        {
            return 0;
        }
    }
    return line[i] == ':';
}

/* Read one header line (up to LF) into `line`, which holds MAX_HEADER_LINE bytes. *n is the
 * length without the CR; *too_long is set if the line did not fit. Returns 1 at the end of
 * the input, else 0. */
static int read_header_line(lsp_read_fn read, void *user, char *line, size_t *n, int *too_long)
{
    int c;

    *n = 0;
    *too_long = 0;
    for (;;)
    {
        c = read(user);
        if (c < 0)
        {
            /* The end of the input. Between two frames that is the normal end;
             * inside a header there is nobody left to tell, so it is the end too.
             * main.c then leaves with status 1 unless "exit" came before: an
             * editor that just closes the pipe did not end the server cleanly. */
            return 1;
        }
        if (c == '\n')
        {
            break;
        }
        if (*n + 1 < MAX_HEADER_LINE)
        {
            line[(*n)++] = (char)c;
        }
        else
        {
            *too_long = 1;
        }
    }
    if (*n > 0 && line[*n - 1] == '\r')
    {
        (*n)--;
    }
    line[*n] = 0;
    return 0;
}

/* Read the number of a "Content-Length:" line. Returns 1 and sets *length if it is one. */
static int parse_content_length(const char *line, uint64_t *length)
{
    const char *p = line + strlen("Content-Length:");
    uint64_t v = 0;
    int digits = 0;

    while (*p == ' ' || *p == '\t')
    {
        p++;
    }
    for (; *p >= '0' && *p <= '9'; p++)
    {
        if (v > ((UINT64_MAX / 10) - 1))
        {
            digits = 0; /* too large to hold: not a usable number */
            break;
        }
        v = (v * 10) + (uint64_t)(*p - '0');
        digits++;
    }
    while (*p == ' ' || *p == '\t')
    {
        p++;
    }
    if (digits == 0 || *p != 0)
    {
        return 0;
    }
    *length = v;
    return 1;
}

/* Read and drop `length` bytes. Returns 1 if the input ends first, else 0. */
static int skip_bytes(lsp_read_fn read, void *user, uint64_t length)
{
    uint64_t k;
    for (k = 0; k < length; k++)
    {
        if (read(user) < 0)
        {
            return 1;
        }
    }
    return 0;
}

/* What the header lines of one frame said. */
typedef struct
{
    uint64_t length;
    int have_length;
    int bad;
    const char *why; /* the first reason `bad` was set, last one wins as before */
} frame_header;

/* The header lines, up to the empty one. Returns 1 if the input ends first, else 0. */
static int read_header(lsp_read_fn read, void *user, frame_header *h)
{
    char line[MAX_HEADER_LINE];

    for (;;)
    {
        size_t n = 0;
        int too_long = 0;

        if (read_header_line(read, user, line, &n, &too_long))
        {
            return 1;
        }
        if (too_long)
        {
            h->bad = 1;
            h->why = "a header line is too long";
            continue;
        }
        if (n == 0)
        {
            break; /* the empty line: the header is over */
        }
        if (header_is(line, "Content-Length"))
        {
            if (!parse_content_length(line, &h->length))
            {
                h->bad = 1;
                h->why = "Content-Length is not a number";
            }
            else
            {
                h->have_length = 1;
            }
        }
        else if (strchr(line, ':') == NULL)
        {
            h->bad = 1;
            h->why = "a header line has no colon";
        }
        /* Any other header (Content-Type) is ignored. */
    }
    return 0;
}

int lsp_read_frame(lsp_read_fn read, void *user, char **body, size_t *len, const char **error)
{
    frame_header h = {0, 0, 0, NULL};
    uint64_t length;
    int have_length;
    int bad;
    const char *why;
    char *buf;
    size_t i;

    *body = NULL;
    *len = 0;

    if (read_header(read, user, &h))
    {
        return LSP_FRAME_END;
    }
    length = h.length;
    have_length = h.have_length;
    bad = h.bad;
    why = h.why;

    if (bad)
    {
        /* The length of the body is not known, so the body cannot be stepped over.
         * Whatever follows is read as the next header and refused in its turn until
         * a real header comes. */
        *error = why;
        return LSP_FRAME_BAD;
    }
    if (!have_length)
    {
        *error = "the header has no Content-Length";
        return LSP_FRAME_BAD;
    }
    if (length > LSP_MAX_BODY)
    {
        /* Too large to keep, but the length is known: step over the body so that the
         * next frame is read from the right place. */
        if (skip_bytes(read, user, length))
        {
            return LSP_FRAME_END;
        }
        *error = "the message is larger than this server takes";
        return LSP_FRAME_BAD;
    }

    buf = (char *)malloc((size_t)length + 1);
    if (buf == NULL)
    {
        if (skip_bytes(read, user, length))
        {
            return LSP_FRAME_END;
        }
        *error = "out of memory";
        return LSP_FRAME_BAD;
    }
    for (i = 0; i < (size_t)length; i++)
    {
        int c = read(user);
        if (c < 0)
        {
            free(buf); /* the input ended inside the body */
            return LSP_FRAME_END;
        }
        buf[i] = (char)c;
    }
    buf[i] = 0;
    *body = buf;
    *len = (size_t)length;
    return LSP_FRAME_OK;
}
