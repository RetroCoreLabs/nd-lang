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

/**
 * @brief Starts the socket library (Winsock needs it; POSIX does nothing).
 * @return 0 on success.
 */
int xn_startup(void);

/**
 * @brief Makes a socket that listens on 127.0.0.1.
 * @param port the port; 0 lets the system choose.
 * @param bound_port receives the port in use.
 * @return the socket, or XN_INVALID.
 */
xn_sock xn_listen_local(uint16_t port, uint16_t *bound_port);

/**
 * @brief Takes the next connection.
 * @param listener the listening socket.
 * @param wait 0: do not wait for one.
 * @return the connection, or XN_INVALID if there is none.
 */
xn_sock xn_accept(xn_sock listener, int wait);

/**
 * @brief Connects to 127.0.0.1.
 * @param port the port.
 * @return the socket, or XN_INVALID if nothing listens there.
 */
xn_sock xn_connect_local(uint16_t port);

/**
 * @brief Closes a socket.
 * @param s the socket.
 */
void xn_close(xn_sock s);

/**
 * @brief Sends all `n` bytes (waits).
 * @param s the socket.
 * @param data the bytes.
 * @param n how many.
 * @return 0 on success, -1 when the other end is gone.
 */
int xn_send_all(xn_sock s, const void *data, size_t n);

/**
 * @brief Reads all `n` bytes (waits).
 * @param s the socket.
 * @param data receives the bytes.
 * @param n how many.
 * @return 0 on success, -1 on end or error.
 */
int xn_recv_all(xn_sock s, void *data, size_t n);

/**
 * @brief Reads what is there, at most `n`, without waiting.
 * @param s the socket.
 * @param data receives the bytes.
 * @param n the room in `data`.
 * @return the number of bytes, 0 when there is nothing, -1 when the other end is gone.
 */
ptrdiff_t xn_recv_some(xn_sock s, void *data, size_t n);

/**
 * @brief Waits until one of the sockets is readable (a listener counts when a
 * connection is waiting).
 * @param socks the sockets.
 * @param count how many sockets.
 * @param ready set to 1 for each socket that is readable, one entry per socket.
 * @param ms the longest time to wait, in milliseconds.
 * @return how many are readable, or -1 on error.
 */
int xn_wait_readable(const xn_sock *socks, int count, int *ready, int ms);

#endif
