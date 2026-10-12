/*
 * xmsg_client.h - a program's connection to the message system process (ndxmsgd). One
 * request, one reply (xmsg_wire.h). No PLANC types here: the XMP routines of xmp_planc.c
 * turn PLANC memory into the bytes this takes.
 */
#ifndef XMSG_CLIENT_H
#define XMSG_CLIENT_H

#include "xmsg_status.h"
#include "xmsg_wire.h"

#include <stddef.h>
#include <stdint.h>

typedef struct xcl xcl;

/* Connects to the message system process on `tcp_port`. NULL when nobody listens: the
 * caller gives its program the status XM_NOT_RUNNING. */
xcl *xcl_connect(uint16_t tcp_port);
void xcl_close(xcl *c);

/* Test only: while a request waits for its reply, `pump` is called (instead of waiting
 * in the operating system), so that a test can run the server in the same process. */
void xcl_set_pump(xcl *c, void (*pump)(void *context), void *context);

/* The descriptor to watch for a bell, and the function that reads what the server has
 * sent without a request (bells). */
int xcl_fd(const xcl *c);
int xcl_broken(const xcl *c);          /* the server went away                              */
void xcl_drain(xcl *c);

/* How many bells came and were not yet counted by xcl_take_bells. */
uint32_t xcl_take_bells(xcl *c);

/* Every call returns an enum xm_status (XM_OK, ...). A broken connection is
 * XM_NOT_RUNNING. */
int xcl_open(xcl *c, int kind, const char *name, size_t name_length, uint32_t seats, int unique,
             uint32_t *port, uint32_t *magic);
int xcl_close_port(xcl *c, uint32_t port);
int xcl_add_seats(xcl *c, uint32_t port, int32_t extra);
int xcl_send(xcl *c, uint32_t from_port, uint32_t magic, uint32_t flags, const uint8_t *data,
             uint32_t length);
int xcl_route(xcl *c, uint32_t from_port, uint32_t flags, const uint8_t *data, uint32_t length);
int xcl_port_to_magic(xcl *c, uint32_t port, uint32_t *magic);
int xcl_magic_to_port(xcl *c, uint32_t magic, uint32_t *port, uint32_t *system);

/* A received message; `data` is malloc'ed, the caller frees it. */
typedef struct {
    uint8_t type;
    uint32_t sender_magic;
    int32_t reason;
    uint32_t length;
    uint8_t *data;
} xcl_message;

int xcl_receive(xcl *c, uint32_t port, uint32_t flags, xcl_message *message);

#endif
