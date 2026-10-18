/*
 * xmsg_net.c - loopback TCP for ndlibxmsg. See xmsg_net.h.
 */
#include "xmsg_net.h"

#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int xn_len;
#define XN_ERRNO_WOULD_BLOCK (WSAGetLastError() == WSAEWOULDBLOCK)
#else
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
typedef socklen_t xn_len;
#define XN_ERRNO_WOULD_BLOCK (errno == EAGAIN || errno == EWOULDBLOCK)
#endif

int xn_startup(void)
{
#ifdef _WIN32
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0 ? 0 : -1;
#else
    /* a write to a closed socket must come back as an error, not kill the program */
    signal(SIGPIPE, SIG_IGN);
    return 0;
#endif
}

static void set_nonblocking(xn_sock s, int on)
{
#ifdef _WIN32
    u_long mode = on ? 1u : 0u;
    ioctlsocket((SOCKET)s, FIONBIO, &mode);
#else
    int flags = fcntl((int)s, F_GETFL, 0);
    if (flags >= 0)
    {
        fcntl((int)s, F_SETFL, on ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK));
    }
#endif
}

xn_sock xn_listen_local(uint16_t port, uint16_t *bound_port)
{
    struct sockaddr_in a;
    xn_len len = sizeof a;
    int yes = 1;
    xn_sock s = (xn_sock)socket(AF_INET, SOCK_STREAM, 0);
    if (s == XN_INVALID)
    {
        return XN_INVALID;
    }
#ifndef _WIN32
    /* a restarted daemon may bind at once; on Windows the same option would let a
     * second program take the port, so it is not set there */
    setsockopt((int)s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof yes);
#endif
    (void)yes;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons(port);
    if (bind((int)s, (struct sockaddr *)&a, sizeof a) != 0 || listen((int)s, 16) != 0)
    {
        xn_close(s);
        return XN_INVALID;
    }
    if (bound_port)
    {
        getsockname((int)s, (struct sockaddr *)&a, &len);
        *bound_port = ntohs(a.sin_port);
    }
    return s;
}

xn_sock xn_accept(xn_sock listener, int wait)
{
    xn_sock c;
    int one = 1;
    if (!wait)
    {
        int ready;
        if (xn_wait_readable(&listener, 1, &ready, 0) <= 0)
        {
            return XN_INVALID;
        }
    }
    c = (xn_sock)accept((int)listener, NULL, NULL);
    if (c != XN_INVALID)
    {
        setsockopt((int)c, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);
    }
    return c;
}

xn_sock xn_connect_local(uint16_t port)
{
    struct sockaddr_in a;
    int one = 1;
    xn_sock s = (xn_sock)socket(AF_INET, SOCK_STREAM, 0);
    if (s == XN_INVALID)
    {
        return XN_INVALID;
    }
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons(port);
    if (connect((int)s, (struct sockaddr *)&a, sizeof a) != 0)
    {
        xn_close(s);
        return XN_INVALID;
    }
    setsockopt((int)s, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);
    return s;
}

void xn_close(xn_sock s)
{
    if (s == XN_INVALID)
    {
        return;
    }
#ifdef _WIN32
    closesocket((SOCKET)s);
#else
    close((int)s);
#endif
}

int xn_send_all(xn_sock s, const void *data, size_t n)
{
    const char *p = (const char *)data;
    while (n > 0)
    {
        int sent = (int)send((int)s, p, (int)n, 0);
        if (sent <= 0)
        {
            return -1;
        }
        p += sent;
        n -= (size_t)sent;
    }
    return 0;
}

int xn_recv_all(xn_sock s, void *data, size_t n)
{
    char *p = (char *)data;
    while (n > 0)
    {
        int got = (int)recv((int)s, p, (int)n, 0);
        if (got <= 0)
        {
            return -1;
        }
        p += got;
        n -= (size_t)got;
    }
    return 0;
}

ptrdiff_t xn_recv_some(xn_sock s, void *data, size_t n)
{
    int got;
    int would_block;
    set_nonblocking(s, 1);
    got = (int)recv((int)s, (char *)data, (int)n, 0);
    /* the error is asked for BEFORE the mode is set back: on Windows the next call changes
     * what WSAGetLastError gives (found by running the unit tests with MinGW) */
    would_block = got < 0 && XN_ERRNO_WOULD_BLOCK;
    set_nonblocking(s, 0);
    if (got > 0)
    {
        return got;
    }
    if (got == 0)
    {
        return -1; /* the other end closed                        */
    }
    return would_block ? 0 : -1;
}

int xn_wait_readable(const xn_sock *socks, int count, int *ready, int ms)
{
    fd_set set;
    struct timeval tv;
    int i;
    int n;
    int top = 0;
    FD_ZERO(&set);
    for (i = 0; i < count; i++)
    {
        FD_SET((int)socks[i], &set);
        if ((int)socks[i] > top)
        {
            top = (int)socks[i];
        }
    }
    tv.tv_sec = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    n = select(top + 1, &set, NULL, NULL, ms < 0 ? NULL : &tv);
    if (n < 0)
    {
        return -1;
    }
    for (i = 0; i < count; i++)
    {
        ready[i] = FD_ISSET((int)socks[i], &set) ? 1 : 0;
    }
    return n;
}
