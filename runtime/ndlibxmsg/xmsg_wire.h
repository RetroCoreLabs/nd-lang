/*
 * xmsg_wire.h - the protocol between a program that uses XMSG (ndlibxmsg's client) and
 * the message system process (ndxmsgd), over a TCP connection on the local host.
 *
 * THIS IS NOT THE REAL XMSG WIRE FORMAT. The real one is HDLC frames between two ND
 * machines (SINTRAN/XMSG/DOC/XMSG-PROTOCOL.md in the NDInsight repository). Here the
 * "machine" is one host, and the programs on it talk to one message system process
 * through a plain request/reply protocol of this library's own. Nothing outside this
 * library reads it.
 *
 * FRAME
 *      u32   length of what follows (big endian), at most XW_MAX_FRAME
 *      u8    operation (enum xw_op)
 *      ...   the operation's fields, all numbers big endian
 * Every request gets exactly ONE reply, XW_REPLY. The server may also send XW_BELL at any
 * time between replies; the client reads it and goes on waiting for its reply.
 */
#ifndef XMSG_WIRE_H
#define XMSG_WIRE_H

#include <stddef.h>
#include <stdint.h>

enum xw_limits {
    XW_MAX_FRAME = 65536,           /* the biggest frame; a message is at most 32 KB    */
    XW_MAX_MESSAGE = 32768,         /* bytes of one message                             */
    XW_NAME_MAX = 32                /* XMMAXNameLength of XMP-B02:DEFS                  */
};

/* Operations. Requests first, then what the server sends. */
enum xw_op {
    XW_HELLO = 1,       /* u32 pid                                    -> REPLY(status)       */
    XW_OPEN = 2,        /* u8 kind, u32 seats, u8 unique, u8 namelen, name
                           -> REPLY(status, u32 port, u32 magic)                              */
    XW_CLOSE = 3,       /* u32 port                                   -> REPLY(status)       */
    XW_ADD_SEATS = 4,   /* u32 port, i32 extra                        -> REPLY(status)       */
    XW_SEND = 5,        /* u32 from port, u32 magic, u16 flags, bytes -> REPLY(status)       */
    XW_ROUTE = 6,       /* u32 from port, u16 flags, bytes            -> REPLY(status)       */
    XW_RECEIVE = 7,     /* u32 port, u16 flags
                           -> REPLY(status, u8 type, u32 magic, i32 reason, bytes)            */
    XW_PORT_TO_MAGIC = 8,   /* u32 port                               -> REPLY(status, u32 magic) */
    XW_MAGIC_TO_PORT = 9,   /* u32 magic        -> REPLY(status, u32 port, u32 system)       */
    XW_REPLY = 100,     /* i32 status, then the fields above                                 */
    XW_BELL = 101       /* u32 port: a message came to a port the task asked to be woken for */
};

/* What kind of port XW_OPEN makes. */
enum xw_port_kind {
    XW_PORT_PLAIN = 0,      /* XMPFOPN: no name                                              */
    XW_PORT_NAMED = 1,      /* XMPOPNM: a name; letters to the name go to this port          */
    XW_PORT_CONNECTION = 2  /* XMPOPCN: a name and a number of seats                         */
};

/* The flags of XW_SEND, XW_ROUTE and XW_RECEIVE: the bit positions of XMP-B02:DEFS as
 * masks. */
enum xw_flag {
    XW_FLAG_WAIT = 1 << 15,     /* XFWTF */
    XW_FLAG_WAKE = 1 << 14,     /* XFWAK */
    XW_FLAG_SECURE = 1 << 9     /* XFSEC */
};

/* ---- big endian fields ------------------------------------------------------------- */

static inline void xw_put16(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)((v >> 8) & 0xFFu);
    p[1] = (uint8_t)(v & 0xFFu);
}

static inline void xw_put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)((v >> 24) & 0xFFu);
    p[1] = (uint8_t)((v >> 16) & 0xFFu);
    p[2] = (uint8_t)((v >> 8) & 0xFFu);
    p[3] = (uint8_t)(v & 0xFFu);
}

static inline uint32_t xw_get16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | p[1]; }

static inline uint32_t xw_get32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

#endif
