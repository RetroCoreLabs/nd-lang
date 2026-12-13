/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/*
 * npl_lsp.h - the NPL language server, as a library.
 *
 * The server is a function from one message to zero or more messages: npl_lsp_handle takes the JSON text of one
 * message from the editor and gives back the JSON texts the server sends because of it. The program is `npl --lsp`
 * (src/npl/compiler/main.c calls npl_lsp_serve): it reads frames from standard input and writes frames to standard output. The unit tests
 * (tests/npl/test_lsp.c) call npl_lsp_handle with strings and start no process.
 *
 * NPL is its own language: this server shares nothing with the PLANC server (src/planc/lsp). It uses the same two small
 * language-free libraries, the JSON reader/writer (json.h) and the frame reader (frame.h), and the NPL compiler
 * (src/npl/compiler) for everything it knows about NPL: the diagnostics are exactly the records of the compiler
 * (npl_diag, docs/npl/diagnostics.md), never a second analysis.
 *
 * What is in: initialize / shutdown / exit, textDocument/didOpen, didChange (whole document), didClose, and
 * textDocument/publishDiagnostics from every change. What is not in: hover, go to definition, outline,
 * completion, semantic tokens (the colouring is a TextMate grammar in the extension), incremental changes.
 *
 * LIMIT: a position is sent as a count of bytes in the line, which is the count of UTF-16 units for 7-bit text. NPL
 * source is 7-bit (the compiler clears the parity bit), so this is right for it; a line with other characters
 * would be off.
 */
#ifndef NPL_LSP_H
#define NPL_LSP_H

#include <stddef.h>

typedef struct npl_lsp npl_lsp;

/* The messages the server sends in answer to one message. */
typedef struct
{
    char **v; /* each a JSON text ending with a NUL */
    size_t n;
} npl_lsp_out;

void npl_lsp_out_init(npl_lsp_out *o);
void npl_lsp_out_free(npl_lsp_out *o);

npl_lsp *npl_lsp_new(void); /* NULL: out of memory */
void npl_lsp_free(npl_lsp *s);

/* Handles one message. Whatever the bytes are, this returns: a text that is not JSON or not a JSON-RPC message is
 * answered with a JSON-RPC error and the server goes on. */
void npl_lsp_handle(npl_lsp *s, const char *message, size_t len, npl_lsp_out *out);

/* The answer to a frame that lsp_read_frame (frame.h) could not use. */
void npl_lsp_bad_frame(npl_lsp *s, const char *error, npl_lsp_out *out);

/* 1 once the "exit" notification has come. *status is then the exit status the protocol asks for: 0 if "shutdown"
 * came first, 1 if not. */
int npl_lsp_wants_exit(const npl_lsp *s, int *status);

/* The editor mode of the npl program (npl --lsp): serves standard input and output until "exit" or the end of the
 * input. Returns the exit status the protocol asks for. */
int npl_lsp_serve(void);

#endif /* NPL_LSP_H */
