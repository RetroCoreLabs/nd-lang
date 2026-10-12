/*
 * test_frame.c - cutting the input of the language server into messages (src/lsp/frame.c).
 *
 * The frames below are written by hand from the same memory of the base protocol the
 * reader was written from (docs/tools/lsp-notes.md section 3, the list at the end):
 * these cases show that the reader does what was meant, not that an editor sends
 * frames of this form.
 */
#include "ttest.h"
#include "lsp.h"

#include <stdlib.h>

/* An input held in memory. */
typedef struct {
    const char *text;
    size_t      len, pos;
} memory_input;

static int read_memory(void *user)
{
    memory_input *in = (memory_input *)user;
    if (in->pos >= in->len)
        return -1;
    return (unsigned char)in->text[in->pos++];
}

static void start(memory_input *in, const char *text)
{
    in->text = text;
    in->len  = strlen(text);
    in->pos  = 0;
}

static void reads_frames_one_after_another(void)
{
    memory_input in;
    char        *body = NULL;
    size_t       len = 0;
    const char  *error = NULL;

    start(&in, "Content-Length: 2\r\n\r\n{}"
               "Content-Type: application/vscode-jsonrpc; charset=utf-8\r\n"
               "content-length:5\r\n\r\n[1,2]"
               "Content-Length: 0\r\n\r\n");
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_OK);
    CHECK_INT(len, 2);
    CHECK_STR(body, "{}");
    free(body);
    /* A second header in front, the name in small letters, no blank after the colon. */
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_OK);
    CHECK_STR(body, "[1,2]");
    free(body);
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_OK);
    CHECK_INT(len, 0);
    CHECK_STR(body, "");
    free(body);
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_END);
    CHECK(body == NULL);
}

static void takes_line_feed_alone(void)
{
    memory_input in;
    char        *body = NULL;
    size_t       len = 0;
    const char  *error = NULL;

    start(&in, "Content-Length: 4\n\nnull");
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_OK);
    CHECK_STR(body, "null");
    free(body);
}

static void body_may_hold_any_byte(void)
{
    static const char text[] = "Content-Length: 5\r\n\r\na\0\r\n\377";
    memory_input      in;
    char             *body = NULL;
    size_t            len = 0;
    const char       *error = NULL;

    in.text = text;
    in.len  = sizeof text - 1;
    in.pos  = 0;
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_OK);
    CHECK_INT(len, 5);
    CHECK(body != NULL && memcmp(body, "a\0\r\n\377", 5) == 0);
    free(body);
}

/* A header that cannot be used is reported, and the frame after it is read. */
static void bad_header_then_good_frame(void)
{
    memory_input in;
    char        *body = NULL;
    size_t       len = 0;
    const char  *error = NULL;

    start(&in, "Content-Type: x\r\n\r\n"
               "Content-Length: 2\r\n\r\n{}");
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_BAD);
    CHECK_STR(error, "the header has no Content-Length");
    CHECK(body == NULL);
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_OK);
    CHECK_STR(body, "{}");
    free(body);

    start(&in, "Content-Length: twelve\r\n\r\n"
               "Content-Length: 2\r\n\r\n[]");
    error = NULL;
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_BAD);
    CHECK_STR(error, "Content-Length is not a number");
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_OK);
    CHECK_STR(body, "[]");
    free(body);

    start(&in, "Content-Length: 99999999999999999999999999\r\n\r\n");
    error = NULL;
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_BAD);
    CHECK_STR(error, "Content-Length is not a number");

    start(&in, "no colon here\r\n\r\n");
    error = NULL;
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_BAD);
    CHECK_STR(error, "a header line has no colon");

    start(&in, "Content-Length: -1\r\n\r\n");
    error = NULL;
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_BAD);
}

static void long_header_line_is_refused(void)
{
    enum { LONG = 5000 };
    char        *text = (char *)malloc(LONG + 64);
    memory_input in;
    char        *body = NULL;
    size_t       len = 0;
    const char  *error = NULL;

    CHECK(text != NULL);
    if (text == NULL)
        return;
    memset(text, 'x', LONG);
    strcpy(text + LONG, "\r\n\r\nContent-Length: 1\r\n\r\n7");
    start(&in, text);
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_BAD);
    CHECK_STR(error, "a header line is too long");
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_OK);
    CHECK_STR(body, "7");
    free(body);
    free(text);
}

/* A body that is larger than the server takes is stepped over; a body that says it is
 * larger than the input is the end of the input. Neither waits for ever.
 * 999999999 is above LSP_MAX_BODY (64 MB, lsp.h): that line goes through the "step
 * over" branch and must not ask for a gigabyte of memory first. The case where the
 * whole large body IS there and the frame after it is read is not tested (it would
 * need 64 MB of input). */
static void large_and_short_bodies(void)
{
    memory_input in;
    char        *body = NULL;
    size_t       len = 0;
    const char  *error = NULL;

    start(&in, "Content-Length: 10\r\n\r\n{}");
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_END);
    CHECK(body == NULL);

    start(&in, "Content-Length: 999999999\r\n\r\n{}");
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_END);

    start(&in, "Content-Length: 5");            /* the input ends inside the header */
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_END);

    start(&in, "");
    CHECK_INT(lsp_read_frame(read_memory, &in, &body, &len, &error), LSP_FRAME_END);
}

const ttest_case frame_cases[] = {
    { "frame.reads_frames_one_after_another", reads_frames_one_after_another },
    { "frame.takes_line_feed_alone", takes_line_feed_alone },
    { "frame.body_may_hold_any_byte", body_may_hold_any_byte },
    { "frame.bad_header_then_good_frame", bad_header_then_good_frame },
    { "frame.long_header_line_is_refused", long_header_line_is_refused },
    { "frame.large_and_short_bodies", large_and_short_bodies },
    { NULL, NULL }
};
