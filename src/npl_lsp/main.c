/*
 * main.c - the npl-lsp program: the NPL language server on standard input and output.
 *
 * All the work is in npl_lsp.c (one message in, messages out) and the frame reader (frame.h: cutting the input into
 * messages). This file only joins them to the two streams. It takes no arguments. Nothing but protocol frames is ever
 * written to standard output.
 *
 * RULE: no printf to standard output anywhere in the server or in what it calls (the compiler library included). One
 * stray line there breaks the frame count and the editor loses the connection. Messages for a person go to standard
 * error, or to the editor as window/logMessage (log_error in npl_lsp.c).
 */
#include "frame.h"
#include "npl_lsp.h"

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

/* Writes each message as one frame and empties the list. Returns 0 if the output cannot be written any more (the editor has
 * gone). */
static int send_all(npl_lsp_out *out)
{
    int ok = 1;
    for (size_t i = 0; i < out->n; i++) {
        size_t n = strlen(out->v[i]);
        if (fprintf(stdout, "Content-Length: %lu\r\n\r\n", (unsigned long)n) < 0 || fwrite(out->v[i], 1, n, stdout) != n) ok = 0;
    }
    if (fflush(stdout) != 0) ok = 0;
    npl_lsp_out_free(out);
    return ok;
}

int main(void)
{
    npl_lsp *server = npl_lsp_new();
    npl_lsp_out out;
    int status = 1;     /* the input ending without "exit" is not a clean end */

    if (server == NULL) {
        fputs("npl-lsp: out of memory\n", stderr);
        return 1;
    }
#ifdef _WIN32
    /* Text mode would turn LF into CR LF on the way out and stop at a Ctrl-Z on the way in; the frames are counted in
     * bytes. */
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    npl_lsp_out_init(&out);
    for (;;) {
        char *body = NULL;
        size_t len = 0;
        const char *error = NULL;
        int got = lsp_read_frame(read_stdin, stdin, &body, &len, &error);

        if (got == LSP_FRAME_END) break;
        if (got == LSP_FRAME_BAD) npl_lsp_bad_frame(server, error, &out);
        else npl_lsp_handle(server, body, len, &out);
        free(body);
        if (!send_all(&out)) break;
        if (npl_lsp_wants_exit(server, &status)) break;
    }
    npl_lsp_out_free(&out);
    npl_lsp_free(server);
    return status;
}
