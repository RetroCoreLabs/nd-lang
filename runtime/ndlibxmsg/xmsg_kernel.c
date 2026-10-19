/*
 * xmsg_kernel.c - the message system of one host. See xmsg_kernel.h for what is and is
 * not modelled. Every rule carries its source; "NOT MEASURED" says there is none.
 */
#include "xmsg_kernel.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    int used;
    uint32_t task;              /* the owner                                         */
    int kind;                   /* enum xw_port_kind                                 */
    char name[XW_NAME_MAX + 1]; /* upper case; empty for a plain port                */
    uint32_t seats_free;        /* connection ports: free connections                */
    uint32_t magic;
    int wake;      /* a bell for every message that comes               */
    xmk_msg *head; /* the queue                                         */
    xmk_msg *tail;
    uint32_t queued;
} xmk_port;

/* A message one program sent to another that the receiver has not finished with: see
 * xmk_owed_by. `msg` only identifies the message until it is taken; it is never read. */
typedef struct
{
    uint32_t from;
    uint32_t to;
    const xmk_msg *msg;
    int taken; /* the receiver has the message and may still answer */
} xmk_flow;

struct xmk
{
    uint32_t system;
    xmk_port ports[XMK_MAX_PORTS];
    xmk_flow flows[XMK_MAX_FLOWS];
    uint32_t flow_count;
    uint16_t seed; /* the generator of the random part of a magic number */
    xmk_arrival on_arrival;
    void *context;
};

enum
{
    PORT_MASK = (1 << XMK_MAGIC_PORT_BITS) - 1,
    SYSTEM_MASK = (1 << XMK_MAGIC_SYSTEM_BITS) - 1,
    RANDOM_MASK = (1 << XMK_MAGIC_RANDOM_BITS) - 1,
    RANDOM_NEVER_LOW = 0,           /* a draw of 0 is not used                           */
    RANDOM_NEVER_HIGH = RANDOM_MASK /* nor one with every bit set (127)                  */
};

xmk *xmk_new(uint32_t system_number, xmk_arrival on_arrival, void *context)
{
    xmk *k = (xmk *)calloc(1, sizeof *k);
    if (!k)
    {
        return NULL;
    }
    k->system = system_number & SYSTEM_MASK;
    k->seed = XMK_RANDOM_START_SEED;
    k->on_arrival = on_arrival;
    k->context = context;
    return k;
}

static void flow_remove(xmk *k, uint32_t at)
{
    k->flows[at] = k->flows[--k->flow_count];
}

enum flow_who
{
    FLOW_SENDER,
    FLOW_RECEIVER,
    FLOW_EITHER
};

/* Removes the flows in which `task` is the sender, the receiver or either; `taken_only`
 * limits it to flows whose message the receiver has taken. */
static void flows_clear(xmk *k, uint32_t task, enum flow_who who, int taken_only)
{
    uint32_t i = 0;
    while (i < k->flow_count)
    {
        const xmk_flow *f = &k->flows[i];
        int hit = (who != FLOW_RECEIVER && f->from == task) ||
                  (who != FLOW_SENDER && f->to == task);
        if (hit && (!taken_only || f->taken))
        {
            flow_remove(k, i);
        }
        else
        {
            i++;
        }
    }
}

static void drop_queue(xmk *k, xmk_port *p)
{
    xmk_msg *m = p->head;
    while (m)
    {
        xmk_msg *next = m->next;
        uint32_t i;
        for (i = 0; i < k->flow_count; i++)
        {
            if (k->flows[i].msg == m)
            {
                flow_remove(k, i);
                break;
            }
        }
        xmk_msg_free(m);
        m = next;
    }
    p->head = p->tail = NULL;
    p->queued = 0;
}

void xmk_free(xmk *k)
{
    int i;
    if (!k)
    {
        return;
    }
    for (i = 0; i < XMK_MAX_PORTS; i++)
    {
        drop_queue(k, &k->ports[i]);
    }
    free(k);
}

uint32_t xmk_system(const xmk *k)
{
    return k->system;
}

void xmk_msg_free(xmk_msg *m)
{
    if (!m)
    {
        return;
    }
    free(m->data);
    free(m);
}

static uint32_t make_magic(xmk *k, uint32_t port)
{
    uint32_t draw;
    /* the draw of the kernel's own generator (XmsgRandomGenerator.Next): step the 16-bit seed,
     * take the low seven bits, and step again while the draw is 0 or 127 */
    do
    {
        k->seed = (uint16_t)((k->seed * XMK_RANDOM_MULTIPLIER) + XMK_RANDOM_INCREMENT);
        draw = (uint32_t)k->seed & RANDOM_MASK;
    } while (draw == RANDOM_NEVER_LOW || draw == RANDOM_NEVER_HIGH);
    return (k->system << XMK_MAGIC_SYSTEM_SHIFT) | (port << XMK_MAGIC_PORT_SHIFT) |
           (draw << XMK_MAGIC_RANDOM_SHIFT);
}

static xmk_port *port_of(xmk *k, uint32_t number)
{
    if (number < XMK_FIRST_PORT || number >= XMK_MAX_PORTS || !k->ports[number].used)
    {
        return NULL;
    }
    return &k->ports[number];
}

/* The port a magic number names, or NULL: the port, the system and the random part must all
 * be those of a port that is open. A stale magic number (the port was closed and the
 * number given to another) names nothing - the random part is what makes it so
 * (XMSG-API.md section 5: "the random part stops stale references from being reused"). */
static xmk_port *port_of_magic(xmk *k, uint32_t magic)
{
    uint32_t number = (magic >> XMK_MAGIC_PORT_SHIFT) & PORT_MASK;
    uint32_t system = (magic >> XMK_MAGIC_SYSTEM_SHIFT) & SYSTEM_MASK;
    xmk_port *p;
    if (system != k->system)
    {
        return NULL;
    }
    p = port_of(k, number);
    return p && p->magic == magic ? p : NULL;
}

static void upcase(char *to, const char *from, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++)
    {
        to[i] = (char)toupper((unsigned char)from[i]);
    }
    to[n] = 0;
}

/* The port that has `name` (already upper case), or NULL. The first one found; a name
 * that two ports share (XMPOPNM without a unique name) is NOT MEASURED. */
static xmk_port *port_named(xmk *k, const char *name)
{
    int i;
    for (i = XMK_FIRST_PORT; i < XMK_MAX_PORTS; i++)
    {
        if (k->ports[i].used && k->ports[i].kind != XW_PORT_PLAIN &&
            strcmp(k->ports[i].name, name) == 0)
        {
            return &k->ports[i];
        }
    }
    return NULL;
}

int xmk_open_port(xmk *k, uint32_t task, int kind, const char *name, size_t name_length,
                  uint32_t seats, int unique, uint32_t *port, uint32_t *magic)
{
    int i;
    char upper[XW_NAME_MAX + 1];
    xmk_port *p;

    if (kind != XW_PORT_PLAIN)
    {
        if (name_length == 0 || name_length > XW_NAME_MAX)
        {
            return XM_R_MISSING_PARAMETER; /* XRMMP: a name is mandatory   */
        }
        upcase(upper, name, name_length);
        if (unique && port_named(k, upper))
        {
            return XM_R_NAME_TAKEN; /* XRDDF                        */
        }
    }
    else
    {
        upper[0] = 0;
    }
    for (i = XMK_FIRST_PORT; i < XMK_MAX_PORTS; i++)
    {
        if (!k->ports[i].used)
        {
            break;
        }
    }
    if (i == XMK_MAX_PORTS)
    {
        return XM_NO_PORTS; /* XENOP                        */
    }
    p = &k->ports[i];
    memset(p, 0, sizeof *p);
    p->used = 1;
    p->task = task;
    p->kind = kind;
    snprintf(p->name, sizeof p->name, "%s", upper);
    p->seats_free = kind == XW_PORT_CONNECTION ? seats : 0u;
    p->magic = make_magic(k, (uint32_t)i);
    *port = (uint32_t)i;
    *magic = p->magic;
    return XM_OK;
}

int xmk_close_port(xmk *k, uint32_t task, uint32_t port)
{
    xmk_port *p = port_of(k, port);
    if (!p || p->task != task)
    {
        return XM_ILLEGAL_PORT;
    }
    drop_queue(k, p);
    memset(p, 0, sizeof *p);
    return XM_OK;
}

void xmk_task_gone(xmk *k, uint32_t task)
{
    int i;
    flows_clear(k, task, FLOW_EITHER, 0);
    /* "SINTRAN CLOSES A TASK'S PORTS WHEN THE TASK TERMINATES" (CHATSV.PLNC 7222,
     * MEASURED on D100 2026-08-20) */
    for (i = XMK_FIRST_PORT; i < XMK_MAX_PORTS; i++)
    {
        if (k->ports[i].used && k->ports[i].task == task)
        {
            xmk_close_port(k, task, (uint32_t)i);
        }
    }
}

int xmk_add_seats(xmk *k, uint32_t task, uint32_t port, int32_t extra)
{
    xmk_port *p = port_of(k, port);
    int64_t seats;
    if (!p || p->task != task || p->kind != XW_PORT_CONNECTION)
    {
        return XM_ILLEGAL_PORT;
    }
    seats = (int64_t)p->seats_free + extra;
    p->seats_free = seats < 0 ? 0u : (uint32_t)seats;
    return XM_OK;
}

int xmk_port_to_magic(const xmk *k, uint32_t port, uint32_t *magic)
{
    xmk_port *p = port_of((xmk *)k, port);
    if (!p)
    {
        return XM_ILLEGAL_PORT;
    }
    *magic = p->magic;
    return XM_OK;
}

int xmk_magic_to_port(const xmk *k, uint32_t magic, uint32_t *port, uint32_t *system)
{
    xmk_port *p = port_of_magic((xmk *)k, magic);
    if (!p)
    {
        return XM_INVALID_MAGIC;
    }
    *port = (magic >> XMK_MAGIC_PORT_SHIFT) & PORT_MASK;
    *system = (magic >> XMK_MAGIC_SYSTEM_SHIFT) & SYSTEM_MASK;
    return XM_OK;
}

/* Puts a copy of the bytes at the end of a port's queue and tells the owner. */
static int enqueue(xmk *k, uint32_t from_task, xmk_port *to, int type, uint32_t sender,
                   int32_t reason, const uint8_t *data, uint32_t length)
{
    xmk_msg *m = (xmk_msg *)calloc(1, sizeof *m);
    if (!m)
    {
        return XM_MESSAGE_SPACE_FULL;
    }
    m->data = (uint8_t *)malloc(length ? length : 1u);
    if (!m->data)
    {
        free(m);
        return XM_MESSAGE_SPACE_FULL;
    }
    memcpy(m->data, data, length);
    m->length = length;
    m->type = (uint8_t)type;
    m->sender_magic = sender;
    m->reason = reason;
    if (to->tail)
    {
        to->tail->next = m;
    }
    else
    {
        to->head = m;
    }
    to->tail = m;
    to->queued++;
    /* A message to a named port of another program is a request to a service: the sender
     * is owed what that program does with it. A message to a plain port is a delivery (an
     * answer, a broadcast); the program that gets it is not held to anything, because it
     * may wait on something else (its keyboard) before it receives again. When the
     * table is full the message is not tracked (a poll of the sender may then come
     * early). */
    if (from_task != to->task && to->name[0] && k->flow_count < XMK_MAX_FLOWS)
    {
        xmk_flow *f = &k->flows[k->flow_count++];
        f->from = from_task;
        f->to = to->task;
        f->msg = m;
        f->taken = 0;
    }
    if (k->on_arrival)
    {
        k->on_arrival(k->context, to->task, (uint32_t)(to - k->ports));
    }
    return XM_OK;
}

int xmk_send(xmk *k, uint32_t task, uint32_t from_port, uint32_t magic, const uint8_t *data,
             uint32_t length, int secure)
{
    xmk_port *from = port_of(k, from_port);
    xmk_port *to;
    if (!from || from->task != task)
    {
        return XM_ILLEGAL_PORT;
    }
    if (length > XW_MAX_MESSAGE)
    {
        return XM_ILLEGAL_LENGTH;
    }
    to = port_of_magic(k, magic);
    if (!to)
    {
        /* "Non-secure messages are silently discarded if undeliverable"; a secure one
         * comes back as type RETURN with the reason (XMSG-API.md section 5). The chat
         * server notes (CHATSV.PLNC 3790) that a send to a client that was killed gave
         * NEITHER of the errors it expected: OK, the message gone. The reason number of
         * the return is the raw XEPCL, -36 (XMP-B02:DEFS). */
        enum
        {
            RAW_PORT_CLOSED = -36
        };
        if (secure)
        {
            return enqueue(k, task, from, XM_TYPE_RETURN, magic, RAW_PORT_CLOSED, data, length);
        }
        return XM_OK;
    }
    return enqueue(k, task, to, XM_TYPE_NORMAL, from->magic, 0, data, length);
}

/* ---- XROUT: the letter --------------------------------------------------------------- */

/* The string parameter `number` of a letter (the number byte is the number with
 * XRP_STRING_CODE; the length byte follows, then the bytes; every parameter starts on
 * an even byte, XMSG-API.md section 4.2). Returns 1 and the bytes, or 0 when the letter
 * has no such parameter. */
static int letter_string(const uint8_t *data, uint32_t length, int number, const uint8_t **bytes,
                         uint32_t *n)
{
    uint32_t at = XROUT_HEADER_BYTES;
    uint32_t end;
    if (length < XROUT_HEADER_BYTES)
    {
        return 0;
    }
    end = XROUT_HEADER_BYTES + xw_get16(data + 2);
    if (end > length)
    {
        end = length;
    }
    while (at + 2u <= end)
    {
        uint32_t code = data[at];
        uint32_t size = data[at + 1];
        if (code == 0u)
        { /* a fill byte                                  */
            at++;
            continue;
        }
        if (at + 2u + size > end)
        {
            return 0;
        }
        if (code == XRP_STRING_CODE(number))
        {
            *bytes = data + at + 2;
            *n = size;
            return 1;
        }
        at += 2u + size;
        at += at & 1u; /* the next parameter starts on an even byte    */
    }
    return 0;
}

/* The letter goes back to its sender with the error code in byte 1, as type ROUTED
 * (XMSG-API.md section 4.1: "On reply, XROUT overwrites [the service number] with the
 * return status"; "Reply messages come back with message type XMROU"). The XMPROUT call
 * itself is OK: with no server running the real client printed no error, only "no room
 * yet" (docs/chat/status.md 5.3; the console stream of that run). */
static int return_letter(xmk *k, xmk_port *from, const uint8_t *data, uint32_t length, int error)
{
    uint8_t *copy = (uint8_t *)malloc(length ? length : 1u);
    int st;
    if (!copy)
    {
        return XM_MESSAGE_SPACE_FULL;
    }
    memcpy(copy, data, length);
    if (length > 1u)
    {
        copy[1] = (uint8_t)error;
    }
    st = enqueue(k, from->task, from, XM_TYPE_ROUTED, 0u, 0, copy, length);
    free(copy);
    return st;
}

int xmk_route(xmk *k, uint32_t task, uint32_t from_port, const uint8_t *data, uint32_t length)
{
    xmk_port *from = port_of(k, from_port);
    xmk_port *to;
    const uint8_t *name;
    const uint8_t *system;
    uint32_t name_length;
    uint32_t system_length;
    char upper[XW_NAME_MAX + 1];

    if (!from || from->task != task)
    {
        return XM_ILLEGAL_PORT;
    }
    if (length > XW_MAX_MESSAGE)
    {
        return XM_ILLEGAL_LENGTH;
    }
    if (length < XROUT_HEADER_BYTES || data[1] != XS_LETTER)
    {
        return return_letter(k, from, data, length, XR_UNKNOWN_NAME);
    }
    if (!letter_string(data, length, XRP_PORT_NAME, &name, &name_length) || name_length == 0u ||
        name_length > XW_NAME_MAX)
    {
        return return_letter(k, from, data, length, XR_UNKNOWN_NAME);
    }

    /* Parameter 2, the system name: empty or missing means the local system (CHAT.PLNC
     * 722 "length 0 means the LOCAL system"). A name is the local system when it is "D"
     * and its number, the form the chat builds (CHATSV.PLNC 4186, putPeerDigits). Any
     * other system is not reachable: there are no links here (XRNRO). */
    if (letter_string(data, length, XRP_SYSTEM_NAME, &system, &system_length) && system_length > 0u)
    {
        char want[XW_NAME_MAX + 2];
        uint32_t digits = k->system;
        uint32_t n = 0;
        uint32_t i;
        char rev[12];
        do
        {
            rev[n++] = (char)('0' + (digits % 10u));
            digits /= 10u;
        } while (digits);
        want[0] = 'D';
        for (i = 0; i < n; i++)
        {
            want[1u + i] = rev[n - 1u - i];
        }
        want[1u + n] = 0;
        if (system_length != 1u + n || strncmp((const char *)system, want, system_length) != 0)
        {
            return return_letter(k, from, data, length, XR_NO_REMOTE);
        }
    }

    upcase(upper, (const char *)name, name_length);
    to = port_named(k, upper);
    if (!to)
    {
        return return_letter(k, from, data, length, XR_UNKNOWN_NAME);
    }
    if (to->kind == XW_PORT_CONNECTION)
    {
        /* "XROUT will decrement the counter and forward the whole message to portName"
         * (CHATSV.PLNC 7330, MEASURED 2026-08-18: CHAT-LOBBY went from 8 free seats to 6
         * across two joins). Past the last seat the joiner is "turned away" (CHATSV.PLNC
         * 7066); HOW is NOT MEASURED - the reply is XRBUS "service busy", a guess. */
        if (to->seats_free == 0u)
        {
            return return_letter(k, from, data, length, XR_BUSY);
        }
        to->seats_free--;
    }
    return enqueue(k, task, to, XM_TYPE_ROUTED, from->magic, 0, data, length);
}

int xmk_receive(xmk *k, uint32_t task, uint32_t port, xmk_msg **message)
{
    xmk_port *p = port_of(k, port);
    xmk_msg *m;
    uint32_t i;
    if (!p || p->task != task)
    {
        return XM_ILLEGAL_PORT;
    }
    /* The program is back at a receive: it has finished with every message it took
     * before, answered or not. */
    flows_clear(k, task, FLOW_RECEIVER, 1);
    m = p->head;
    if (!m)
    {
        return XM_NOT_TERMINATED;
    }
    for (i = 0; i < k->flow_count; i++)
    {
        if (k->flows[i].msg == m)
        {
            k->flows[i].taken = 1;
            break;
        }
    }
    p->head = m->next;
    if (!p->head)
    {
        p->tail = NULL;
    }
    p->queued--;
    m->next = NULL;
    *message = m;
    return XM_OK;
}

int xmk_set_wake(xmk *k, uint32_t task, uint32_t port, int on)
{
    xmk_port *p = port_of(k, port);
    if (!p || p->task != task)
    {
        return XM_ILLEGAL_PORT;
    }
    p->wake = on != 0;
    return XM_OK;
}

int xmk_wake_armed(const xmk *k, uint32_t port)
{
    xmk_port *p = port_of((xmk *)k, port);
    return p ? p->wake : 0;
}

uint32_t xmk_queue_length(const xmk *k, uint32_t port)
{
    xmk_port *p = port_of((xmk *)k, port);
    return p ? p->queued : 0u;
}

uint32_t xmk_seats_free(const xmk *k, uint32_t port)
{
    xmk_port *p = port_of((xmk *)k, port);
    return p ? p->seats_free : 0u;
}

uint32_t xmk_ports_open(const xmk *k)
{
    uint32_t n = 0;
    int i;
    for (i = XMK_FIRST_PORT; i < XMK_MAX_PORTS; i++)
    {
        n += k->ports[i].used ? 1u : 0u;
    }
    return n;
}

/* ---- what a program is still owed ------------------------------------------------------ */

void xmk_task_waits(xmk *k, uint32_t task)
{
    flows_clear(k, task, FLOW_RECEIVER, 0);
}

uint32_t xmk_owed_by(const xmk *k, uint32_t task, uint32_t *to, uint32_t max)
{
    uint32_t n = 0;
    uint32_t i;
    for (i = 0; i < k->flow_count && n < max; i++)
    {
        if (k->flows[i].from == task)
        {
            to[n++] = k->flows[i].to;
        }
    }
    return n;
}
