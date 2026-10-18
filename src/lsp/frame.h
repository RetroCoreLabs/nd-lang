/*
 * frame.h - cutting the input of a language server into messages: the base protocol of the
 * Language Server Protocol (Content-Length framing). Nothing here is specific to a language: the
 * PLANC server (lsp.h) and the NPL server (src/npl_lsp) both read their input through it.
 */
#ifndef LSP_FRAME_H
#define LSP_FRAME_H

#include <stddef.h>

/* ---- frames ------------------------------------------------------------------------ */

/* Gives the next byte of the input (0-255), or -1 at its end. */
typedef int (*lsp_read_fn)(void *user);

#define LSP_FRAME_OK  1 /* *body holds a message, to be freed by the caller      */
#define LSP_FRAME_END 0 /* the input ended                                       */
#define LSP_FRAME_BAD                                                                              \
    (-1) /* a header that cannot be used; *error says why. The
                                   input is left just after the header (or after the
                                   body that was thrown away) and reading can go on.    */

/* The longest body that is taken. A longer one is read and thrown away, and answered
 * with a parse error (lsp_bad_frame). 64 MB is a number chosen here so that a wrong
 * Content-Length cannot make the server ask for all the memory there is; it comes
 * from no document and the protocol names no limit that was looked up. Whole-document
 * sync sends the full text on every change, so this is also the largest source the
 * server can hold (the largest corpus source, CHATSV.PLNC, is 363 KB). */
#define LSP_MAX_BODY (64UL * 1024UL * 1024UL)

/**
 * @brief Reads one frame of the base protocol.
 *
 * A frame is header lines ended by CR LF, an empty line, and then as many bytes of body
 * as the Content-Length header said.
 *
 * @param read   gives the next byte of the input
 * @param user   handed to `read`
 * @param body   out: the message when the result is LSP_FRAME_OK (the caller frees it);
 *               NULL otherwise
 * @param len    out: the length of the message in bytes
 * @param error  out: when the result is LSP_FRAME_BAD, a fixed text that says why
 * @return LSP_FRAME_OK, LSP_FRAME_END or LSP_FRAME_BAD.
 */
int lsp_read_frame(lsp_read_fn read, void *user, char **body, size_t *len, const char **error);

#endif /* LSP_FRAME_H */
