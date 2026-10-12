/*
 * lsp.h - the PLANC language server, as a library.
 *
 * The server is a function from one message to zero or more messages: lsp_handle takes
 * the JSON text of one message from the editor and gives back the JSON texts the server
 * sends because of it. The program (main.c) is a thin shell around that: it reads
 * frames from standard input and writes frames to standard output. The unit tests call
 * lsp_handle with strings and never start a process.
 *
 * Which parts of the Language Server Protocol are in, the field names used and where
 * they were checked: docs/tools/lsp-notes.md.
 *
 * What a user of this header must know:
 *   - the server analyses with the front end's defaults (target ND-500) and with no
 *     limit on chained ILLEGAL CHARACTER errors, on purpose: an editor shows every
 *     malformed token, the compiler driver gives up after four as the real compiler
 *     does (decided 2026-10-12; src/lint/lint.c, lint_analyse);
 *   - not in: find all references, rename, completion, incremental changes. Why:
 *     the top of server.c.
 */
#ifndef PLANC_LSP_H
#define PLANC_LSP_H

#include <stddef.h>

/* ---- frames ------------------------------------------------------------------------ */

/* Gives the next byte of the input (0-255), or -1 at its end. */
typedef int (*lsp_read_fn)(void *user);

#define LSP_FRAME_OK      1     /* *body holds a message, to be freed by the caller      */
#define LSP_FRAME_END     0     /* the input ended                                       */
#define LSP_FRAME_BAD   (-1)    /* a header that cannot be used; *error says why. The
                                   input is left just after the header (or after the
                                   body that was thrown away) and reading can go on.    */

/* The longest body that is taken. A longer one is read and thrown away, and answered
 * with a parse error (lsp_bad_frame). 64 MB is a number chosen here so that a wrong
 * Content-Length cannot make the server ask for all the memory there is; it comes
 * from no document and the protocol names no limit that was looked up. Whole-document
 * sync sends the full text on every change, so this is also the largest source the
 * server can hold (the largest corpus source, CHATSV.PLNC, is 363 KB). */
#define LSP_MAX_BODY (64UL * 1024UL * 1024UL)

/* Reads one frame of the base protocol: header lines ended by CR LF, an empty line,
 * and then as many bytes of body as the Content-Length header said. */
int lsp_read_frame(lsp_read_fn read, void *user, char **body, size_t *len,
                   const char **error);

/* ---- server ------------------------------------------------------------------------ */

typedef struct lsp_server lsp_server;

/* The messages the server sends in answer to one message. */
typedef struct {
    char **v;       /* each a JSON text ending with a NUL */
    size_t n;
} lsp_out;

void lsp_out_init(lsp_out *o);
void lsp_out_free(lsp_out *o);

lsp_server *lsp_server_new(void);                 /* NULL: out of memory */
void        lsp_server_free(lsp_server *s);

/* Handles one message. Whatever the bytes are, this returns: a text that is not JSON
 * or not a JSON-RPC message is answered with a JSON-RPC error and the server goes on. */
void lsp_handle(lsp_server *s, const char *message, size_t len, lsp_out *out);

/* The answer to a frame that lsp_read_frame could not use. */
void lsp_bad_frame(lsp_server *s, const char *error, lsp_out *out);

/* 1 once the "exit" notification has come. *status is then the exit status the
 * protocol asks for: 0 if "shutdown" came first, 1 if not. */
int lsp_wants_exit(const lsp_server *s, int *status);

#endif /* PLANC_LSP_H */
