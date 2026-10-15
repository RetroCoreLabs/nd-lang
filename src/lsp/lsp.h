/*
 * lsp.h - the PLANC language server, as a library.
 *
 * The server is a function from one message to zero or more messages: lsp_handle takes
 * the JSON text of one message from the editor and gives back the JSON texts the server
 * sends because of it. The program is `planc --lsp` (src/driver/planc.c calls
 * planc_lsp_serve, serve.c): it reads frames from standard input and writes frames to
 * standard output. The unit tests call lsp_handle with strings and never start a process.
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

/* The frame reader (lsp_read_frame, LSP_FRAME_*) is in frame.h; the same one is used by the NPL server. */
#include "frame.h"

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

/* The editor mode of the planc program (planc --lsp, src/driver/planc.c): serves
 * standard input and output until "exit" or the end of the input (serve.c). Returns the
 * exit status the protocol asks for. */
int planc_lsp_serve(void);

#endif /* PLANC_LSP_H */
