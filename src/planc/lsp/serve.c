/*
 * serve.c - planc_lsp_serve, the editor mode of the planc program (planc --lsp): the
 * language server on standard input and output.
 *
 * All the work is in server.c (one message in, messages out) and frame.c (cutting the
 * input into messages). This file only joins them to the two streams. Nothing but
 * protocol frames is ever written to standard output.
 *
 * RULE: no printf to standard output anywhere in the server or in what it calls (the
 * linter library, the front end). One stray line there breaks the frame count and the
 * editor loses the connection. Messages for a person go to standard error, or to the
 * editor as window/logMessage (log_error in server.c).
 *
 * NOT VERIFIED (docs/tools/lsp-notes.md section 4): the _WIN32 branch below compiles
 * with MinGW GCC 16.2 (w64devkit, build.bat, 2026-10-15) but has not been run by an
 * editor on Windows. MSVC is not a target.
 */
#include "lsp.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

static int read_stdin(void *user)
{
    int c = getc((FILE *)user);
    return c == EOF ? -1 : c;
}

/* Writes each message as one frame and empties the list. Returns 0 if the output
 * cannot be written any more (the editor has gone). */
static int send_all(lsp_out *out)
{
    size_t i;
    int ok = 1;

    for (i = 0; i < out->n; i++)
    {
        size_t n = strlen(out->v[i]);
        if (fprintf(stdout, "Content-Length: %" PRIu64 "\r\n\r\n", (uint64_t)n) < 0 ||
            fwrite(out->v[i], 1, n, stdout) != n)
        {
            ok = 0;
        }
    }
    if (fflush(stdout) != 0)
    {
        ok = 0;
    }
    lsp_out_free(out);
    return ok;
}

int planc_lsp_serve(void)
{
    lsp_server *server = lsp_server_new();
    lsp_out out;
    int status = 1; /* the input ending without "exit" is not a clean end */

    if (server == NULL)
    {
        fputs("planc --lsp: out of memory\n", stderr);
        return 1;
    }
#ifdef _WIN32
    /* Text mode would turn LF into CR LF on the way out and stop at a Ctrl-Z on the
     * way in; the frames are counted in bytes. */
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    lsp_out_init(&out);
    for (;;)
    {
        char *body = NULL;
        size_t len = 0;
        const char *error = NULL;
        int got = lsp_read_frame(read_stdin, stdin, &body, &len, &error);

        if (got == LSP_FRAME_END)
        {
            break;
        }
        if (got == LSP_FRAME_BAD)
        {
            lsp_bad_frame(server, error, &out);
        }
        else
        {
            lsp_handle(server, body, len, &out);
        }
        free(body);
        if (!send_all(&out))
        {
            break;
        }
        if (lsp_wants_exit(server, &status))
        {
            break;
        }
    }
    lsp_out_free(&out);
    lsp_server_free(server);
    return status;
}
