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

/**
 * @brief Connects to the message system process.
 * @param tcp_port the loopback TCP port it listens on.
 * @return the connection, or NULL when nobody listens: the caller gives its program the
 *         status XM_NOT_RUNNING.
 */
xcl *xcl_connect(uint16_t tcp_port);

/**
 * @brief Closes the connection and frees it.
 * @param c the connection.
 */
void xcl_close(xcl *c);

/**
 * @brief Test only: while a request waits for its reply, `pump` is called (instead of
 * waiting in the operating system), so that a test can run the server in the same
 * process.
 * @param c the connection.
 * @param pump the function to call.
 * @param context handed to `pump`.
 */
void xcl_set_pump(xcl *c, void (*pump)(void *context), void *context);

/**
 * @brief The descriptor to watch for a bell.
 * @param c the connection.
 * @return the descriptor.
 */
int xcl_fd(const xcl *c);

/**
 * @brief Tells whether the server went away.
 * @param c the connection.
 * @return not 0 when the connection is broken.
 */
int xcl_broken(const xcl *c);

/**
 * @brief Reads what the server has sent without a request (bells).
 * @param c the connection.
 */
void xcl_drain(xcl *c);

/**
 * @brief How many bells came and were not yet counted.
 * @param c the connection.
 * @return the number of bells; the count starts again from 0.
 */
uint32_t xcl_take_bells(xcl *c);

/* Every call below returns an enum xm_status (XM_OK, ...). A broken connection is
 * XM_NOT_RUNNING. */

/**
 * @brief Opens a port.
 * @param c the connection.
 * @param kind the kind of port (XW_PORT_PLAIN, ... of xmsg_wire.h).
 * @param name the name of a named port.
 * @param name_length the length of the name, at most XW_NAME_MAX.
 * @param seats the number of seats of a connection port.
 * @param unique not 0: the name must not be in use.
 * @param port receives the port number.
 * @param magic receives the magic number of the port.
 * @return an enum xm_status.
 */
int xcl_open(xcl *c, int kind, const char *name, size_t name_length, uint32_t seats, int unique,
             uint32_t *port, uint32_t *magic);

/**
 * @brief Closes a port.
 * @param c the connection.
 * @param port the port number.
 * @return an enum xm_status.
 */
int xcl_close_port(xcl *c, uint32_t port);

/**
 * @brief Changes the number of seats of a connection port.
 * @param c the connection.
 * @param port the port number.
 * @param extra the seats to add (a negative number takes seats away).
 * @return an enum xm_status.
 */
int xcl_add_seats(xcl *c, uint32_t port, int32_t extra);

/**
 * @brief Sends a message to the port that has a magic number.
 * @param c the connection.
 * @param from_port the sending port.
 * @param magic the magic number of the receiving port.
 * @param flags the flags of the send.
 * @param data the bytes of the message.
 * @param length the number of bytes.
 * @return an enum xm_status.
 */
int xcl_send(xcl *c, uint32_t from_port, uint32_t magic, uint32_t flags, const uint8_t *data,
             uint32_t length);

/**
 * @brief Sends a message to XROUT.
 * @param c the connection.
 * @param from_port the sending port.
 * @param flags the flags of the send.
 * @param data the bytes of the message.
 * @param length the number of bytes.
 * @return an enum xm_status.
 */
int xcl_route(xcl *c, uint32_t from_port, uint32_t flags, const uint8_t *data, uint32_t length);

/**
 * @brief Gives the magic number of a port.
 * @param c the connection.
 * @param port the port number.
 * @param magic receives the magic number.
 * @return an enum xm_status.
 */
int xcl_port_to_magic(xcl *c, uint32_t port, uint32_t *magic);

/**
 * @brief Gives the port number and the system of a magic number.
 * @param c the connection.
 * @param magic the magic number.
 * @param port receives the port number.
 * @param system receives the system number.
 * @return an enum xm_status.
 */
int xcl_magic_to_port(xcl *c, uint32_t magic, uint32_t *port, uint32_t *system);

/* A received message; `data` is malloc'ed, the caller frees it. */
typedef struct
{
    uint8_t type;
    uint32_t sender_magic;
    int32_t reason;
    uint32_t length;
    uint8_t *data;
} xcl_message;

/**
 * @brief Receives a message.
 * @param c the connection.
 * @param port the port number.
 * @param flags the flags of the receive.
 * @param message receives the message when the status is XM_OK.
 * @return an enum xm_status.
 */
int xcl_receive(xcl *c, uint32_t port, uint32_t flags, xcl_message *message);

#endif
