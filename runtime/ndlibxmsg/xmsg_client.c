/*
 * xmsg_client.c - a program's connection to ndxmsgd. See xmsg_client.h.
 */
#include "xmsg_client.h"

#include "xmsg_net.h"

#include <stdlib.h>
#include <string.h>

enum
{
    FRAME_HEADER = 4
};

struct xcl
{
    xn_sock sock;
    uint8_t *in; /* bytes read and not yet made into frames           */
    size_t in_length;
    size_t in_room;
    uint32_t bells; /* bells read and not yet counted                    */
    int broken;     /* the server went away                              */
    void (*pump)(void *);
    void *pump_context;
};

xcl *xcl_connect(uint16_t tcp_port)
{
    xcl *c;
    xn_sock s;
    if (xn_startup() != 0)
    {
        return NULL;
    }
    s = xn_connect_local(tcp_port);
    if (s == XN_INVALID)
    {
        return NULL;
    }
    c = (xcl *)calloc(1, sizeof *c);
    if (!c)
    {
        xn_close(s);
        return NULL;
    }
    c->sock = s;
    return c;
}

void xcl_close(xcl *c)
{
    if (!c)
    {
        return;
    }
    xn_close(c->sock);
    free(c->in);
    free(c);
}

void xcl_set_pump(xcl *c, void (*pump)(void *context), void *context)
{
    c->pump = pump;
    c->pump_context = context;
}

int xcl_fd(const xcl *c)
{
    return (int)c->sock;
}
int xcl_broken(const xcl *c)
{
    return c->broken;
}

/* Reads what the server has sent, waiting when `block` is set. Returns 1 when bytes were
 * added, 0 when none, -1 when the server is gone. */
static int pull(xcl *c, int block)
{
    uint8_t chunk[4096];
    ptrdiff_t got;
    if (block && c->pump)
    {
        c->pump(c->pump_context);
    }
    else if (block)
    {
        int ready;
        if (xn_wait_readable(&c->sock, 1, &ready, -1) < 0)
        {
            return -1;
        }
    }
    got = xn_recv_some(c->sock, chunk, sizeof chunk);
    if (got < 0)
    {
        return -1;
    }
    if (got == 0)
    {
        return 0;
    }
    if (c->in_length + (size_t)got > c->in_room)
    {
        size_t room = c->in_room ? c->in_room : 4096u;
        uint8_t *bigger;
        while (room < c->in_length + (size_t)got)
        {
            room *= 2u;
        }
        bigger = (uint8_t *)realloc(c->in, room);
        if (!bigger)
        {
            return -1;
        }
        c->in = bigger;
        c->in_room = room;
    }
    memcpy(c->in + c->in_length, chunk, (size_t)got);
    c->in_length += (size_t)got;
    return 1;
}

/* The first whole frame in the buffer: its operation, a pointer to its fields and their
 * number; `*used` is how many bytes it takes. Returns 1, or 0 when it is not all there,
 * or -1 when the stream is broken. */
static int peek_frame(const xcl *c, int *op, const uint8_t **fields, size_t *n, size_t *used)
{
    uint32_t length;
    if (c->in_length < FRAME_HEADER)
    {
        return 0;
    }
    length = xw_get32(c->in);
    if (length < 1u || length > XW_MAX_FRAME)
    {
        return -1;
    }
    if (c->in_length < FRAME_HEADER + (size_t)length)
    {
        return 0;
    }
    *op = c->in[FRAME_HEADER];
    *fields = c->in + FRAME_HEADER + 1;
    *n = length - 1u;
    *used = FRAME_HEADER + (size_t)length;
    return 1;
}

static void forget(xcl *c, size_t used)
{
    memmove(c->in, c->in + used, c->in_length - used);
    c->in_length -= used;
}

/* Takes the bells that are already in the buffer or can be read without waiting. */
void xcl_drain(xcl *c)
{
    int op;
    int r;
    const uint8_t *f;
    size_t n;
    size_t used;
    while (pull(c, 0) > 0)
        ;
    while ((r = peek_frame(c, &op, &f, &n, &used)) == 1 && op == XW_BELL)
    {
        c->bells++;
        forget(c, used);
    }
    if (r < 0)
    {
        c->broken = 1;
    }
}

uint32_t xcl_take_bells(xcl *c)
{
    uint32_t n = c->bells;
    c->bells = 0;
    return n;
}

/* Sends a request and waits for its reply. The reply's fields (after the status) are
 * copied to `*fields` (malloc'ed, `*n` bytes) when the caller wants them. Returns the
 * status. */
static int transact(xcl *c, int op, const uint8_t *request, size_t length, uint8_t **fields,
                    size_t *n)
{
    uint8_t *frame;
    int r;
    if (fields)
    {
        *fields = NULL;
    }
    if (n)
    {
        *n = 0;
    }
    if (c->broken)
    {
        return XM_NOT_RUNNING;
    }
    frame = (uint8_t *)malloc(FRAME_HEADER + 1 + length);
    if (!frame)
    {
        return XM_MESSAGE_SPACE_FULL;
    }
    xw_put32(frame, (uint32_t)(1 + length));
    frame[FRAME_HEADER] = (uint8_t)op;
    if (length)
    {
        memcpy(frame + FRAME_HEADER + 1, request, length);
    }
    r = xn_send_all(c->sock, frame, FRAME_HEADER + 1 + length);
    free(frame);
    if (r != 0)
    {
        c->broken = 1;
        return XM_NOT_RUNNING;
    }
    for (;;)
    {
        int got_op;
        const uint8_t *f;
        size_t fn;
        size_t used;
        r = peek_frame(c, &got_op, &f, &fn, &used);
        if (r < 0)
        {
            c->broken = 1;
            return XM_NOT_RUNNING;
        }
        if (r == 0)
        {
            if (pull(c, 1) < 0)
            {
                c->broken = 1;
                return XM_NOT_RUNNING;
            }
            continue;
        }
        if (got_op == XW_BELL)
        {
            c->bells++;
            forget(c, used);
            continue;
        }
        if (got_op == XW_REPLY && fn >= 4u)
        {
            int status = (int32_t)xw_get32(f);
            if (fields && fn > 4u)
            {
                *fields = (uint8_t *)malloc(fn - 4u);
                if (*fields)
                {
                    memcpy(*fields, f + 4, fn - 4u);
                    *n = fn - 4u;
                }
            }
            forget(c, used);
            return status;
        }
        forget(c, used); /* something that is not a reply: dropped        */
    }
}

int xcl_open(xcl *c, int kind, const char *name, size_t name_length, uint32_t seats, int unique,
             uint32_t *port, uint32_t *magic)
{
    uint8_t req[7 + XW_NAME_MAX];
    uint8_t *f = NULL;
    size_t n = 0;
    int st;
    if (name_length > XW_NAME_MAX)
    {
        return XM_R_MISSING_PARAMETER;
    }
    req[0] = (uint8_t)kind;
    xw_put32(req + 1, seats);
    req[5] = (uint8_t)(unique != 0);
    req[6] = (uint8_t)name_length;
    if (name_length)
    {
        memcpy(req + 7, name, name_length);
    }
    st = transact(c, XW_OPEN, req, 7 + name_length, &f, &n);
    if (st == XM_OK && n >= 8u)
    {
        *port = xw_get32(f);
        *magic = xw_get32(f + 4);
    }
    free(f);
    return st;
}

int xcl_close_port(xcl *c, uint32_t port)
{
    uint8_t req[4];
    xw_put32(req, port);
    return transact(c, XW_CLOSE, req, sizeof req, NULL, NULL);
}

int xcl_add_seats(xcl *c, uint32_t port, int32_t extra)
{
    uint8_t req[8];
    xw_put32(req, port);
    xw_put32(req + 4, (uint32_t)extra);
    return transact(c, XW_ADD_SEATS, req, sizeof req, NULL, NULL);
}

int xcl_send(xcl *c, uint32_t from_port, uint32_t magic, uint32_t flags, const uint8_t *data,
             uint32_t length)
{
    uint8_t *req = (uint8_t *)malloc(10u + length);
    int st;
    if (!req)
    {
        return XM_MESSAGE_SPACE_FULL;
    }
    xw_put32(req, from_port);
    xw_put32(req + 4, magic);
    xw_put16(req + 8, flags);
    if (length)
    {
        memcpy(req + 10, data, length);
    }
    st = transact(c, XW_SEND, req, 10u + length, NULL, NULL);
    free(req);
    return st;
}

int xcl_route(xcl *c, uint32_t from_port, uint32_t flags, const uint8_t *data, uint32_t length)
{
    uint8_t *req = (uint8_t *)malloc(6u + length);
    int st;
    if (!req)
    {
        return XM_MESSAGE_SPACE_FULL;
    }
    xw_put32(req, from_port);
    xw_put16(req + 4, flags);
    if (length)
    {
        memcpy(req + 6, data, length);
    }
    st = transact(c, XW_ROUTE, req, 6u + length, NULL, NULL);
    free(req);
    return st;
}

int xcl_port_to_magic(xcl *c, uint32_t port, uint32_t *magic)
{
    uint8_t req[4];
    uint8_t *f = NULL;
    size_t n = 0;
    int st;
    xw_put32(req, port);
    st = transact(c, XW_PORT_TO_MAGIC, req, sizeof req, &f, &n);
    if (st == XM_OK && n >= 4u)
    {
        *magic = xw_get32(f);
    }
    free(f);
    return st;
}

int xcl_magic_to_port(xcl *c, uint32_t magic, uint32_t *port, uint32_t *system)
{
    uint8_t req[4];
    uint8_t *f = NULL;
    size_t n = 0;
    int st;
    xw_put32(req, magic);
    st = transact(c, XW_MAGIC_TO_PORT, req, sizeof req, &f, &n);
    if (st == XM_OK && n >= 8u)
    {
        *port = xw_get32(f);
        *system = xw_get32(f + 4);
    }
    free(f);
    return st;
}

int xcl_receive(xcl *c, uint32_t port, uint32_t flags, xcl_message *message)
{
    uint8_t req[6];
    uint8_t *f = NULL;
    size_t n = 0;
    int st;
    xw_put32(req, port);
    xw_put16(req + 4, flags);
    st = transact(c, XW_RECEIVE, req, sizeof req, &f, &n);
    if (st == XM_OK && n >= 9u)
    {
        message->type = f[0];
        message->sender_magic = xw_get32(f + 1);
        message->reason = (int32_t)xw_get32(f + 5);
        message->length = (uint32_t)(n - 9u);
        message->data = (uint8_t *)malloc(message->length ? message->length : 1u);
        if (!message->data)
        {
            free(f);
            return XM_MESSAGE_SPACE_FULL;
        }
        memcpy(message->data, f + 9, message->length);
    }
    free(f);
    return st;
}
