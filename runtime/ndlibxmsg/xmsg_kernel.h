/*
 * xmsg_kernel.h - the message system of ONE host: ports, names, seats, magic numbers and
 * the queues of messages. This is the part of XMSG that SINTRAN keeps in the kernel
 * (ports, messages) and in the XROUT program (names, letters, connection seats).
 *
 * It does no input or output and touches no PLANC memory: callers hand it bytes. The
 * server process (xmsg_server.c) puts it behind a socket; the unit tests call it
 * directly.
 *
 * WHAT IS MODELLED, AND WHERE EACH RULE COMES FROM
 *   Every rule has a source in its comment in xmsg_kernel.c: the COSMOS Programmer
 *   Guide (ND-60.164.3) as quoted in the NDInsight repository
 *   (Developer/Languages/Application/COSMOS-XMP-LIBRARY.md, SINTRAN/XMSG/DOC/XMSG-API.md),
 *   or a measurement the chat sources record ("MEASURED on D100 2026-08-18" in
 *   CHATSV.PLNC and CHAT.PLNC), or the run on real SINTRAN in docs/chat/status.md.
 *   What is neither is marked "NOT MEASURED".
 *
 * NOT MODELLED: messages between systems (HDLC links, friend systems, the trunk), the
 * message space limit (XEMFL), privilege, drivers, tracing, and any XROUT service other
 * than the letter (XSLET) and the port calls XMPOPNM, XMPOPCN, XMPINFC, XMPCLNM.
 */
#ifndef XMSG_KERNEL_H
#define XMSG_KERNEL_H

#include "xmsg_status.h"
#include "xmsg_wire.h"

#include <stddef.h>
#include <stdint.h>

enum xmk_limits {
    XMK_MAX_PORTS = 128,
    XMK_FIRST_PORT = 4,             /* ports 1 to 3 are held by the system on the measured
                                       machine: the server printed "port 4 command 5 trunk 6"
                                       as the first three it opened (docs/chat/status.md) */
    XMK_DEFAULT_SYSTEM = 100        /* the machine of the measurements was D100           */
};

/* A magic number is {port, system, random} packed in 32 bits (XMSG-API.md section 5:
 * "32-bit {port + system + random}"). THE LOW WORD IS MEASURED: a port field of the XMSG
 * sub-header on the wire is the low word of the magic number, "(port number shifted left
 * 7) | random", the port number one-based and nine bits wide, the random part seven bits
 * drawn from a generator (RetroIO repository, src/RetroIO.Protocols.Xmsg/src/Xrout,
 * XmsgPortWordAllocator.cs and XmsgRandomGenerator.cs, which read it from SINTRAN's own
 * kernel). THE HIGH WORD is the system number here: NOT MEASURED, the real content of
 * the high word is not known. A program must not look inside; the chat passes magic
 * numbers around and asks XMPFM2P. */
enum xmk_magic_layout {
    XMK_MAGIC_RANDOM_SHIFT = 0,
    XMK_MAGIC_RANDOM_BITS = 7,
    XMK_MAGIC_PORT_SHIFT = 7,
    XMK_MAGIC_PORT_BITS = 9,
    XMK_MAGIC_SYSTEM_SHIFT = 16,
    XMK_MAGIC_SYSTEM_BITS = 16
};

/* The generator of the random part, as the kernel has it: a 16-bit seed, seed * 5429 + 13849,
 * the low seven bits are the draw, a draw of 0 or 127 is not used (XmsgRandomGenerator.cs). */
enum xmk_random {
    XMK_RANDOM_MULTIPLIER = 5429,
    XMK_RANDOM_INCREMENT = 13849,
    XMK_RANDOM_START_SEED = 0x5A5A  /* the kernel takes its first seed from a SINTRAN cell
                                       whose content is not known: any value is as good  */
};

typedef struct xmk xmk;

/* A message in a queue. */
typedef struct xmk_msg {
    struct xmk_msg *next;
    uint8_t type;                   /* enum xm_message_type                              */
    uint32_t sender_magic;
    int32_t reason;                 /* for XM_TYPE_RETURN: why it came back              */
    uint32_t length;
    uint8_t *data;
} xmk_msg;

/* Called when a message has been put into the queue of a port whose owner asked to be
 * woken (XFWAK) or is waiting in a receive; `task` owns the port. */
typedef void (*xmk_arrival)(void *context, uint32_t task, uint32_t port);

xmk *xmk_new(uint32_t system_number, xmk_arrival on_arrival, void *context);
void xmk_free(xmk *k);

uint32_t xmk_system(const xmk *k);

/* A program has gone: its ports are closed and their queues dropped. */
void xmk_task_gone(xmk *k, uint32_t task);

/* XMPFOPN, XMPOPNM, XMPOPCN. `name` is not used for a plain port. A connection port has
 * `seats` free connections. `unique`: a name that is already taken is an error (else the
 * port is opened anyway and the name is shared - NOT MEASURED, taken from the guide's
 * "load-share across identically-named server ports"). */
int xmk_open_port(xmk *k, uint32_t task, int kind, const char *name, size_t name_length,
                  uint32_t seats, int unique, uint32_t *port, uint32_t *magic);

/* XMPFCLS / XMPCLNM: closes the port; its queue is dropped. */
int xmk_close_port(xmk *k, uint32_t task, uint32_t port);

/* XMPINFC: `extra` more free connections for a connection port (negative takes some). */
int xmk_add_seats(xmk *k, uint32_t task, uint32_t port, int32_t extra);

/* XMPFP2M / XMPFM2P. */
int xmk_port_to_magic(const xmk *k, uint32_t port, uint32_t *magic);
int xmk_magic_to_port(const xmk *k, uint32_t magic, uint32_t *port, uint32_t *system);

/* XMPSEND / XMPFSND: `data` goes to the port the magic number names, as type NORMAL,
 * with the sender's magic number. A target that is not there: OK and the message is
 * dropped ("non-secure messages are silently discarded if undeliverable", XMSG-API.md
 * section 5); with `secure` the message comes back to the sender as type RETURN. */
int xmk_send(xmk *k, uint32_t task, uint32_t from_port, uint32_t magic, const uint8_t *data,
             uint32_t length, int secure);

/* XMPROUT: the message is a letter for XROUT (header and parameters, then the sender's
 * own bytes). The port name in parameter 1 is looked up; a connection port takes one
 * of its seats; the WHOLE message, letter header included, goes to the port as type
 * ROUTED with the sender's magic number (CHATSV.PLNC 7340: "123 65 0 12 | 255 10
 * 'CHAT-LOBBY' | ..." arrived whole). A failure comes back to the sender in the same
 * buffer with the service byte replaced by the XROUT error code, as type ROUTED
 * (XMSG-API.md section 4.1). */
int xmk_route(xmk *k, uint32_t task, uint32_t from_port, const uint8_t *data, uint32_t length);

/* XMPFRCV: takes the first message of the port. Returns XM_OK and the message (the caller
 * frees it with xmk_msg_free), or XM_NOT_TERMINATED when the queue is empty. */
int xmk_receive(xmk *k, uint32_t task, uint32_t port, xmk_msg **message);

/* The owner of `port` wants a bell for every message that comes (XFWAK). */
int xmk_set_wake(xmk *k, uint32_t task, uint32_t port, int on);

/* Does the owner of `port` want a bell (xmk_set_wake)? */
int xmk_wake_armed(const xmk *k, uint32_t port);

void xmk_msg_free(xmk_msg *m);

/* Numbers for the tests and the server's log. */
uint32_t xmk_queue_length(const xmk *k, uint32_t port);
uint32_t xmk_seats_free(const xmk *k, uint32_t port);
uint32_t xmk_ports_open(const xmk *k);

#endif
