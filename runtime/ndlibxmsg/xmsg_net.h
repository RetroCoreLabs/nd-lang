/*
 * xmsg_net.h - the few socket calls ndlibxmsg needs, the same on POSIX (Linux, macOS) and
 * on Windows (MinGW, Winsock). Only TCP on the loopback address: the "machine" is one
 * host, and nothing here is ever reachable from another one.
 *
 * The Windows branch has been COMPILED with w64devkit's GCC and NOT RUN
 * (docs/host/windows-macos.md).
 */
#ifndef XMSG_NET_H
#define XMSG_NET_H

#include <stddef.h>
#include <stdint.h>

typedef intptr_t xn_sock;
#define XN_INVALID ((xn_sock) - 1)

/* Starts the socket library (Winsock needs it; POSIX does nothing). 0 on success. */
int xn_startup(void);

/* A socket that listens on 127.0.0.1:port (port 0: the system chooses). `bound_port`
 * receives the port in use. */
xn_sock xn_listen_local(uint16_t port, uint16_t *bound_port);

/* The next connection, without waiting when `wait` is 0 (XN_INVALID if there is none). */
xn_sock xn_accept(xn_sock listener, int wait);

/* Connects to 127.0.0.1:port; XN_INVALID if nothing listens there. */
xn_sock xn_connect_local(uint16_t port);

void xn_close(xn_sock s);

/* Sends all `n` bytes (waits). 0 on success, -1 when the other end is gone. */
int xn_send_all(xn_sock s, const void *data, size_t n);

/* Reads all `n` bytes (waits). 0 on success, -1 on end or error. */
int xn_recv_all(xn_sock s, void *data, size_t n);

/* Reads what is there, at most `n`, without waiting: the number of bytes, 0 when there is
 * nothing, -1 when the other end is gone. */
long xn_recv_some(xn_sock s, void *data, size_t n);

/* Waits up to `ms` milliseconds until one of the `count` sockets is readable (a listener
 * counts when a connection is waiting). `ready[i]` is set to 1 for each that is.
 * Returns how many are readable, or -1 on error. */
int xn_wait_readable(const xn_sock *socks, int count, int *ready, int ms);

#endif
