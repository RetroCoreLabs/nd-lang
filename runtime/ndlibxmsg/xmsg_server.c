/*
 * xmsg_server.c - the message system process. See xmsg_server.h.
 */
#include "xmsg_server.h"

#include "xmsg_kernel.h"
#include "xmsg_net.h"
#include "xmsg_wire.h"

#include <stdlib.h>
#include <string.h>

enum
{
    MAX_CONNECTIONS = 32,
    FRAME_HEADER = 4
};

typedef struct
{
    xn_sock sock;  /* XN_INVALID: the slot is free                      */
    uint32_t task; /* the task number the kernel knows it by            */
    uint8_t *in;   /* the bytes read and not yet made into frames       */
    size_t in_length;
    size_t in_room;
    int waiting; /* a receive with XFWTF waits for a message          */
    uint32_t waiting_port;
    int polling; /* a no-wait receive is held: see hold_poll          */
    uint32_t polling_port;
} connection;

struct xsrv
{
    xn_sock listener;
    uint16_t tcp_port;
    xmk *kernel;
    connection conn[MAX_CONNECTIONS];
    uint32_t next_task;
};

/* ---- replies ------------------------------------------------------------------------ */

/* Sends one frame: op, then the fields. */
static int send_frame(connection *c, int op, const uint8_t *fields, size_t n)
{
    uint8_t *buf = (uint8_t *)malloc(FRAME_HEADER + 1 + n);
    int r;
    if (!buf)
    {
        return -1;
    }
    xw_put32(buf, (uint32_t)(1 + n));
    buf[FRAME_HEADER] = (uint8_t)op;
    if (n)
    {
        memcpy(buf + FRAME_HEADER + 1, fields, n);
    }
    r = xn_send_all(c->sock, buf, FRAME_HEADER + 1 + n);
    free(buf);
    return r;
}

/* A reply: the status, then `n` more bytes. */
static int reply(connection *c, int32_t status, const uint8_t *more, size_t n)
{
    uint8_t *f = (uint8_t *)malloc(4 + n);
    int r;
    if (!f)
    {
        return -1;
    }
    xw_put32(f, (uint32_t)status);
    if (n)
    {
        memcpy(f + 4, more, n);
    }
    r = send_frame(c, XW_REPLY, f, 4 + n);
    free(f);
    return r;
}

/* The reply of a receive: status OK, the type, the sender's magic number, the reason,
 * and the bytes. */
static int reply_message(connection *c, xmk_msg *m)
{
    uint8_t *f = (uint8_t *)malloc(9 + m->length);
    int r;
    if (!f)
    {
        return -1;
    }
    f[0] = m->type;
    xw_put32(f + 1, m->sender_magic);
    xw_put32(f + 5, (uint32_t)m->reason);
    memcpy(f + 9, m->data, m->length);
    r = reply(c, XM_OK, f, 9 + m->length);
    free(f);
    return r;
}

static connection *connection_of(xsrv *s, uint32_t task)
{
    int i;
    for (i = 0; i < MAX_CONNECTIONS; i++)
    {
        if (s->conn[i].sock != XN_INVALID && s->conn[i].task == task)
        {
            return &s->conn[i];
        }
    }
    return NULL;
}

/* ---- held polls --------------------------------------------------------------------- */

/* Is `c` owed an answer by a program that can still give one? Its messages to a program
 * that is itself holding a poll are not counted: two programs that each hold a poll
 * for the other would wait for ever. */
static int owed_by_live_program(xsrv *s, const connection *c)
{
    uint32_t to[XMK_MAX_FLOWS];
    uint32_t n = xmk_owed_by(s->kernel, c->task, to, XMK_MAX_FLOWS);
    uint32_t i;
    for (i = 0; i < n; i++)
    {
        const connection *peer = connection_of(s, to[i]);
        if (peer && !peer->polling)
        {
            return 1;
        }
    }
    return 0;
}

/* A receive without XFWTF on an empty port, from a program that has sent a message which
 * the receiving program has not finished with, is held instead of answered: the answer
 * to that message is on its way, and an answer "empty" now only says the receiving
 * program has not run yet. The poll is answered when a message comes to the port, or
 * when every program it waits for has come back to a receive (release_polls). This
 * is the order the messages have on a machine where the receiving program runs at once;
 * it is not a delay: nothing in it measures time. */
static void hold_poll(connection *c, uint32_t port)
{
    c->polling = 1;
    c->polling_port = port;
}

/* Answers the held polls that can be answered. A reply can settle messages and so free
 * another poll, so it goes round until nothing changes. */
static void release_polls(xsrv *s)
{
    int changed;
    do
    {
        int i;
        changed = 0;
        for (i = 0; i < MAX_CONNECTIONS; i++)
        {
            connection *c = &s->conn[i];
            if (c->sock == XN_INVALID || !c->polling)
            {
                continue;
            }
            if (xmk_queue_length(s->kernel, c->polling_port) > 0u)
            {
                xmk_msg *m = NULL;
                c->polling = 0;
                if (xmk_receive(s->kernel, c->task, c->polling_port, &m) == XM_OK)
                {
                    reply_message(c, m);
                    xmk_msg_free(m);
                }
                else
                {
                    reply(c, XM_NOT_TERMINATED, NULL, 0);
                }
                changed = 1;
            }
            else if (!owed_by_live_program(s, c))
            {
                c->polling = 0;
                reply(c, XM_NOT_TERMINATED, NULL, 0);
                changed = 1;
            }
        }
    } while (changed);
}

/* The kernel says a message came to `port`. A program that waits in a receive on that
 * port gets it now; otherwise a program that asked to be woken gets a bell. */
static void on_arrival(void *context, uint32_t task, uint32_t port)
{
    xsrv *s = (xsrv *)context;
    connection *c = connection_of(s, task);
    if (!c)
    {
        return;
    }
    if (c->waiting && c->waiting_port == port)
    {
        xmk_msg *m = NULL;
        if (xmk_receive(s->kernel, task, port, &m) == XM_OK)
        {
            c->waiting = 0;
            reply_message(c, m);
            xmk_msg_free(m);
        }
    }
    else if (xmk_wake_armed(s->kernel, port))
    {
        uint8_t f[4];
        xw_put32(f, port);
        send_frame(c, XW_BELL, f, sizeof f);
    }
}

/* ---- requests ----------------------------------------------------------------------- */

/* One frame from `c`. `p` points after the operation byte; `n` is the bytes there are. A
 * request that is too short gets XM_ILLEGAL_FUNCTION. */
static void handle(xsrv *s, connection *c, int op, const uint8_t *p, size_t n)
{
    uint8_t out[16];
    uint32_t port = 0;
    uint32_t magic = 0;
    uint32_t system = 0;
    int st;

    switch (op)
    {
    case XW_HELLO:
        reply(c, XM_OK, NULL, 0);
        break;
    case XW_OPEN:
    {
        /* u8 kind, u32 seats, u8 unique, u8 namelen, name */
        uint32_t seats;
        size_t name_length;
        if (n < 7u)
        {
            reply(c, XM_ILLEGAL_FUNCTION, NULL, 0);
            break;
        }
        seats = xw_get32(p + 1);
        name_length = p[6];
        if (n < 7u + name_length)
        {
            reply(c, XM_ILLEGAL_FUNCTION, NULL, 0);
            break;
        }
        st = xmk_open_port(s->kernel, c->task, p[0], (const char *)p + 7, name_length, seats,
                           p[5] != 0, &port, &magic);
        xw_put32(out, port);
        xw_put32(out + 4, magic);
        reply(c, st, out, st == XM_OK ? 8u : 0u);
        break;
    }
    case XW_CLOSE:
        if (n < 4u)
        {
            reply(c, XM_ILLEGAL_FUNCTION, NULL, 0);
            break;
        }
        if (c->waiting && c->waiting_port == xw_get32(p))
        {
            c->waiting = 0;
        }
        reply(c, xmk_close_port(s->kernel, c->task, xw_get32(p)), NULL, 0);
        break;
    case XW_ADD_SEATS:
        if (n < 8u)
        {
            reply(c, XM_ILLEGAL_FUNCTION, NULL, 0);
            break;
        }
        reply(c, xmk_add_seats(s->kernel, c->task, xw_get32(p), (int32_t)xw_get32(p + 4)), NULL, 0);
        break;
    case XW_SEND:
        /* u32 from port, u32 magic, u16 flags, bytes */
        if (n < 10u)
        {
            reply(c, XM_ILLEGAL_FUNCTION, NULL, 0);
            break;
        }
        reply(c,
              xmk_send(s->kernel, c->task, xw_get32(p), xw_get32(p + 4), p + 10,
                       (uint32_t)(n - 10u), (xw_get16(p + 8) & XW_FLAG_SECURE) != 0),
              NULL, 0);
        break;
    case XW_ROUTE:
        /* u32 from port, u16 flags, bytes */
        if (n < 6u)
        {
            reply(c, XM_ILLEGAL_FUNCTION, NULL, 0);
            break;
        }
        reply(c, xmk_route(s->kernel, c->task, xw_get32(p), p + 6, (uint32_t)(n - 6u)), NULL, 0);
        break;
    case XW_RECEIVE:
    {
        xmk_msg *m = NULL;
        uint32_t flags;
        if (n < 6u)
        {
            reply(c, XM_ILLEGAL_FUNCTION, NULL, 0);
            break;
        }
        port = xw_get32(p);
        flags = xw_get16(p + 4);
        /* XFWAK: from now on a bell for every message that comes to this port */
        xmk_set_wake(s->kernel, c->task, port, (flags & XW_FLAG_WAKE) != 0);
        st = xmk_receive(s->kernel, c->task, port, &m);
        if (st == XM_OK)
        {
            reply_message(c, m);
            xmk_msg_free(m);
        }
        else if (st == XM_NOT_TERMINATED && (flags & XW_FLAG_WAIT))
        {
            c->waiting = 1; /* the reply comes when a message does       */
            c->waiting_port = port;
            xmk_task_waits(s->kernel, c->task);
        }
        else if (st == XM_NOT_TERMINATED && owed_by_live_program(s, c))
        {
            hold_poll(c, port);
        }
        else
        {
            reply(c, st, NULL, 0);
        }
        break;
    }
    case XW_PORT_TO_MAGIC:
        if (n < 4u)
        {
            reply(c, XM_ILLEGAL_FUNCTION, NULL, 0);
            break;
        }
        st = xmk_port_to_magic(s->kernel, xw_get32(p), &magic);
        xw_put32(out, magic);
        reply(c, st, out, st == XM_OK ? 4u : 0u);
        break;
    case XW_MAGIC_TO_PORT:
        if (n < 4u)
        {
            reply(c, XM_ILLEGAL_FUNCTION, NULL, 0);
            break;
        }
        st = xmk_magic_to_port(s->kernel, xw_get32(p), &port, &system);
        xw_put32(out, port);
        xw_put32(out + 4, system);
        reply(c, st, out, st == XM_OK ? 8u : 0u);
        break;
    default:
        reply(c, XM_ILLEGAL_FUNCTION, NULL, 0);
        break;
    }
}

static void drop(xsrv *s, connection *c)
{
    xmk_task_gone(s->kernel, c->task);
    xn_close(c->sock);
    c->sock = XN_INVALID;
    free(c->in);
    c->in = NULL;
    c->in_length = c->in_room = 0;
    c->waiting = 0;
    c->polling = 0;
}

/* Takes every whole frame out of the bytes read so far. Returns 0, or -1 when the
 * stream is broken (a frame longer than the limit). */
static int process_input(xsrv *s, connection *c)
{
    size_t at = 0;
    int handled = 0;
    while (c->sock != XN_INVALID && c->in_length - at >= FRAME_HEADER)
    {
        uint32_t length = xw_get32(c->in + at);
        if (length < 1u || length > XW_MAX_FRAME)
        {
            return -1;
        }
        if (c->in_length - at < FRAME_HEADER + length)
        {
            break;
        }
        handle(s, c, c->in[at + FRAME_HEADER], c->in + at + FRAME_HEADER + 1, length - 1u);
        at += FRAME_HEADER + length;
        handled++;
        release_polls(s);
    }
    if (c->in)
    {
        memmove(c->in, c->in + at, c->in_length - at);
        c->in_length -= at;
    }
    return handled;
}

/* ---- the server --------------------------------------------------------------------- */

xsrv *xsrv_new(uint32_t system_number, uint16_t tcp_port)
{
    xsrv *s;
    int i;
    if (xn_startup() != 0)
    {
        return NULL;
    }
    s = (xsrv *)calloc(1, sizeof *s);
    if (!s)
    {
        return NULL;
    }
    for (i = 0; i < MAX_CONNECTIONS; i++)
    {
        s->conn[i].sock = XN_INVALID;
    }
    s->listener = xn_listen_local(tcp_port, &s->tcp_port);
    s->kernel = xmk_new(system_number, on_arrival, s);
    if (s->listener == XN_INVALID || !s->kernel)
    {
        xsrv_free(s);
        return NULL;
    }
    s->next_task = 1;
    return s;
}

void xsrv_free(xsrv *s)
{
    int i;
    if (!s)
    {
        return;
    }
    for (i = 0; i < MAX_CONNECTIONS; i++)
    {
        if (s->conn[i].sock != XN_INVALID)
        {
            drop(s, &s->conn[i]);
        }
    }
    xn_close(s->listener);
    xmk_free(s->kernel);
    free(s);
}

uint16_t xsrv_tcp_port(const xsrv *s)
{
    return s->tcp_port;
}
struct xmk *xsrv_kernel(xsrv *s)
{
    return s->kernel;
}

uint32_t xsrv_connections(const xsrv *s)
{
    uint32_t n = 0;
    int i;
    for (i = 0; i < MAX_CONNECTIONS; i++)
    {
        n += s->conn[i].sock != XN_INVALID;
    }
    return n;
}

int xsrv_step(xsrv *s, int timeout_ms)
{
    xn_sock socks[MAX_CONNECTIONS + 1];
    int ready[MAX_CONNECTIONS + 1];
    int slot[MAX_CONNECTIONS + 1];
    int count = 0;
    int i;
    int handled = 0;
    int r;

    socks[count] = s->listener;
    slot[count++] = -1;
    for (i = 0; i < MAX_CONNECTIONS; i++)
    {
        if (s->conn[i].sock != XN_INVALID)
        {
            socks[count] = s->conn[i].sock;
            slot[count++] = i;
        }
    }
    if (xn_wait_readable(socks, count, ready, timeout_ms) < 0)
    {
        return -1;
    }
    for (i = 0; i < count; i++)
    {
        connection *c;
        uint8_t chunk[4096];
        ptrdiff_t got;
        if (!ready[i])
        {
            continue;
        }
        if (slot[i] < 0)
        {
            xn_sock fresh = xn_accept(s->listener, 0);
            int k;
            if (fresh == XN_INVALID)
            {
                continue;
            }
            for (k = 0; k < MAX_CONNECTIONS; k++)
            {
                if (s->conn[k].sock == XN_INVALID)
                {
                    break;
                }
            }
            if (k == MAX_CONNECTIONS)
            {
                xn_close(fresh); /* full: the client sees the end at once      */
                continue;
            }
            memset(&s->conn[k], 0, sizeof s->conn[k]);
            s->conn[k].sock = fresh;
            s->conn[k].task = s->next_task++;
            continue;
        }
        c = &s->conn[slot[i]];
        got = xn_recv_some(c->sock, chunk, sizeof chunk);
        if (got < 0)
        {
            drop(s, c);
            continue;
        }
        if (got == 0)
        {
            continue;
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
                drop(s, c);
                continue;
            }
            c->in = bigger;
            c->in_room = room;
        }
        memcpy(c->in + c->in_length, chunk, (size_t)got);
        c->in_length += (size_t)got;
        r = process_input(s, c);
        if (r < 0)
        {
            drop(s, c);
        }
        else
        {
            handled += r;
        }
    }
    release_polls(s);
    return handled;
}
