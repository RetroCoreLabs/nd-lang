/*
 * xmsg_server.h - the message system process: the kernel (xmsg_kernel.h) behind a
 * loopback socket. The program ndxmsgd is this and a main(); the unit tests run it in
 * their own process and step it by hand.
 *
 * On a SINTRAN machine the same job is done by the XMSG kernel and XROUT, started once
 * with START-XMSG (docs/chat/status.md 5.2). Here ndxmsgd is started once, before the
 * programs that use XMSG; a program that finds nobody listening gets the status "XMSG
 * not running" (XM_NOT_RUNNING), as it does on SINTRAN when XMSG is not started.
 */
#ifndef XMSG_SERVER_H
#define XMSG_SERVER_H

#include <stdint.h>

enum
{
    XSRV_DEFAULT_TCP_PORT = 4750
};

typedef struct xsrv xsrv;

/* Starts listening on the loopback address. `tcp_port` 0 lets the system choose;
 * the port in use is xsrv_tcp_port(). NULL if the port is taken. */
xsrv *xsrv_new(uint32_t system_number, uint16_t tcp_port);
void xsrv_free(xsrv *s);

uint16_t xsrv_tcp_port(const xsrv *s);

/* One round: waits up to `timeout_ms` for a connection or a request, and handles
 * everything that is there. Returns the number of requests handled, or -1 on a fault. */
int xsrv_step(xsrv *s, int timeout_ms);

/* For the log and the tests. */
uint32_t xsrv_connections(const xsrv *s);
struct xmk *xsrv_kernel(xsrv *s);

#endif
