/*
 * test_xmsg.c - unit tests of ndlibxmsg: the kernel (ports, names, seats, letters,
 * magic numbers), the server process and the client over a real loopback socket, and the
 * XMP routines of the COSMOS library as a PLANC program calls them.
 *
 * Expected values and where they come from:
 *   - ports start at 4: the chat server printed "port 4 command 5 trunk 6" on SINTRAN
 *     (docs/chat/status.md 5.4);
 *   - the letter "123 65 0 8 | 255 5 '*CHAT' fill": XROUT standard message format, the
 *     chat's own measurement of the join letter "123 65 0 12 | 255 10 'CHAT-LOBBY'"
 *     (CHATSV.PLNC 7340), and the manual's offset 22 for 's-port' and 'scholar'
 *     (XMSG-API.md 4.2);
 *   - status values: XMP-B02:DEFS;
 *   - an empty port gives 16896 and a received message gives 0 with the type in an
 *     out-value (CHATSV.PLNC 7140, measured on D100).
 * The server runs inside the test: the client waits for its reply by calling the
 * server's step function (xcl_set_pump), so nothing here needs a second process.
 */
#include "xmp_planc.h"
#include "xmsg_client.h"
#include "xmsg_kernel.h"
#include "xmsg_server.h"

#include "planc_rt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int checks;

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        checks++;                                                                                  \
        if (!(cond))                                                                               \
        {                                                                                          \
            failures++;                                                                            \
            printf("FAILED line %d: %s\n", __LINE__, #cond);                                       \
        }                                                                                          \
    } while (0)

/* ---- the kernel alone ------------------------------------------------------------------ */

static uint32_t arrivals_task;
static uint32_t arrivals_port;
static uint32_t arrivals;

static void on_arrival(void *context, uint32_t task, uint32_t port)
{
    (void)context;
    arrivals_task = task;
    arrivals_port = port;
    arrivals++;
}

/* Builds the letter the chat sends (header, parameter 1 the name, optionally parameter 2
 * the system name) and the bytes of the program behind it. */
static uint32_t make_letter(uint8_t *out, const char *name, const char *system, const char *tail)
{
    uint32_t at = 4;
    uint32_t i;
    uint32_t nl = (uint32_t)strlen(name);
    out[0] = 123;
    out[1] = XS_LETTER;
    out[at++] = XRP_STRING_CODE(XRP_PORT_NAME);
    out[at++] = (uint8_t)nl;
    for (i = 0; i < nl; i++)
    {
        out[at++] = (uint8_t)name[i];
    }
    if (at & 1u)
    {
        out[at++] = 0;
    }
    if (system && system[0])
    {
        uint32_t sl = (uint32_t)strlen(system);
        out[at++] = XRP_STRING_CODE(XRP_SYSTEM_NAME);
        out[at++] = (uint8_t)sl;
        for (i = 0; i < sl; i++)
        {
            out[at++] = (uint8_t)system[i];
        }
        if (at & 1u)
        {
            out[at++] = 0;
        }
    }
    xw_put16(out + 2, at - 4u);
    for (i = 0; tail && tail[i]; i++)
    {
        out[at++] = (uint8_t)tail[i];
    }
    return at;
}

/* The ports and the magic numbers of one kernel, shared by the parts of test_kernel. */
typedef struct
{
    xmk *k;
    uint32_t p1;
    uint32_t m1;
    uint32_t p2;
    uint32_t m2;
    uint32_t p3;
    uint32_t m3;
} kernel_ports;

/* Opens three ports and checks the layout of their magic numbers and the name rules. */
static void kernel_open_ports(kernel_ports *t)
{
    xmk *k = t->k;
    uint32_t sys;
    uint32_t port;

    /* three ports in a row: 4, 5, 6 */
    CHECK(xmk_open_port(k, 1u, XW_PORT_CONNECTION, "*chat", 5u, 3u, 1, &t->p1, &t->m1) == XM_OK);
    CHECK(xmk_open_port(k, 1u, XW_PORT_NAMED, "CHAT-ADMIN", 10u, 0u, 1, &t->p2, &t->m2) == XM_OK);
    CHECK(xmk_open_port(k, 2u, XW_PORT_PLAIN, NULL, 0u, 0u, 0, &t->p3, &t->m3) == XM_OK);
    CHECK(t->p1 == 4u && t->p2 == 5u && t->p3 == 6u);
    CHECK(t->m1 != t->m2 && t->m2 != t->m3);
    CHECK(xmk_ports_open(k) == 3u);
    /* the layout of a magic number: the low word is (port << 7) | random with a random part
     * of 1 to 126 (what the wire port field of the real kernel is, XmsgPortWordAllocator.cs),
     * the high word is the system number (this library's own choice) */
    CHECK(((t->m1 >> 7) & 0x1FFu) == t->p1 && ((t->m2 >> 7) & 0x1FFu) == t->p2);
    CHECK((t->m1 & 0x7Fu) >= 1u && (t->m1 & 0x7Fu) <= 126u);
    CHECK((t->m2 & 0x7Fu) >= 1u && (t->m2 & 0x7Fu) <= 126u &&
          (t->m1 & 0x7Fu) != (t->m2 & 0x7Fu));
    CHECK((t->m1 >> 16) == 100u && (t->m3 >> 16) == 100u);

    /* a unique name that is taken, a name that is missing */
    CHECK(xmk_open_port(k, 3u, XW_PORT_NAMED, "*CHAT", 5u, 0u, 1, &port, &sys) == XM_R_NAME_TAKEN);
    CHECK(xmk_open_port(k, 3u, XW_PORT_NAMED, "", 0u, 0u, 1, &port, &sys) ==
          XM_R_MISSING_PARAMETER);

    /* a magic number taken apart */
    CHECK(xmk_magic_to_port(k, t->m1, &port, &sys) == XM_OK);
    CHECK(port == t->p1 && sys == 100u);
    CHECK(xmk_magic_to_port(k, t->m1 ^ 1u, &port, &sys) == XM_INVALID_MAGIC);
}

/* Routes letters and sends by magic number; ends with a task that goes. */
static void kernel_route_and_send(kernel_ports *t)
{
    xmk *k = t->k;
    uint32_t p1 = t->p1;
    uint32_t m1 = t->m1;
    uint32_t p2 = t->p2;
    uint32_t m2 = t->m2;
    uint32_t p3 = t->p3;
    uint32_t m3 = t->m3;
    uint32_t sys;
    uint32_t port;
    uint32_t n;
    xmk_msg *m = NULL;
    uint8_t letter[128];
    uint8_t data[4] = {1, 2, 3, 4};

    /* a letter to the connection port: the whole message arrives as type ROUTED with the
     * sender's magic number, and a seat is spent */
    n = make_letter(letter, "*chat", NULL, "hello");
    CHECK(n == 4u + 8u + 5u);
    CHECK(letter[2] == 0u && letter[3] == 8u);
    CHECK(letter[4] == 255u && letter[5] == 5u);
    arrivals = 0;
    CHECK(xmk_route(k, 2u, p3, letter, n) == XM_OK);
    CHECK(arrivals == 1u && arrivals_task == 1u && arrivals_port == p1);
    CHECK(xmk_seats_free(k, p1) == 2u);
    CHECK(xmk_receive(k, 1u, p1, &m) == XM_OK);
    CHECK(m->type == XM_TYPE_ROUTED && m->length == n && m->sender_magic == m3);
    CHECK(memcmp(m->data, letter, n) == 0);
    xmk_msg_free(m);
    CHECK(xmk_receive(k, 1u, p1, &m) == XM_NOT_TERMINATED);

    /* the seats run out: the letter comes back to the sender with the error in byte 1 */
    CHECK(xmk_route(k, 2u, p3, letter, n) == XM_OK);
    CHECK(xmk_route(k, 2u, p3, letter, n) == XM_OK);
    CHECK(xmk_seats_free(k, p1) == 0u);
    CHECK(xmk_route(k, 2u, p3, letter, n) == XM_OK);
    CHECK(xmk_queue_length(k, p3) == 1u);
    CHECK(xmk_receive(k, 2u, p3, &m) == XM_OK);
    CHECK(m->type == XM_TYPE_ROUTED && m->data[1] == XR_BUSY && m->length == n);
    xmk_msg_free(m);
    /* a seat given back (XMPINFC) lets the next one in */
    CHECK(xmk_add_seats(k, 1u, p1, 1) == XM_OK);
    CHECK(xmk_seats_free(k, p1) == 1u);
    CHECK(xmk_add_seats(k, 2u, p1, 1) == XM_ILLEGAL_PORT); /* not the owner        */

    /* an unknown name: the letter comes back with XRUNN, the call itself is OK (the real
     * client printed no error without a server) */
    n = make_letter(letter, "NOSUCH", NULL, NULL);
    CHECK(xmk_route(k, 2u, p3, letter, n) == XM_OK);
    CHECK(xmk_receive(k, 2u, p3, &m) == XM_OK);
    CHECK(m->data[1] == XR_UNKNOWN_NAME);
    xmk_msg_free(m);

    /* a system name: D100 is this system, D7 is not reachable */
    n = make_letter(letter, "CHAT-ADMIN", "D100", "x");
    CHECK(xmk_route(k, 2u, p3, letter, n) == XM_OK);
    CHECK(xmk_queue_length(k, p2) == 1u);
    n = make_letter(letter, "CHAT-ADMIN", "D7", "x");
    CHECK(xmk_route(k, 2u, p3, letter, n) == XM_OK);
    CHECK(xmk_queue_length(k, p2) == 1u);
    CHECK(xmk_receive(k, 2u, p3, &m) == XM_OK);
    CHECK(m->data[1] == XR_NO_REMOTE);
    xmk_msg_free(m);

    /* a send by magic number: type NORMAL, the sender's magic number */
    CHECK(xmk_send(k, 2u, p3, m2, data, 4u, 0) == XM_OK);
    CHECK(xmk_queue_length(k, p2) == 2u);
    /* a send to a port that is not there is OK and gone; secure: it comes back */
    CHECK(xmk_send(k, 2u, p3, m2 ^ 1u, data, 4u, 0) == XM_OK);
    CHECK(xmk_queue_length(k, p3) == 0u);
    CHECK(xmk_send(k, 2u, p3, m2 ^ 1u, data, 4u, 1) == XM_OK);
    CHECK(xmk_receive(k, 2u, p3, &m) == XM_OK);
    CHECK(m->type == XM_TYPE_RETURN && m->reason == -36 && m->length == 4u);
    xmk_msg_free(m);

    /* a task that goes: its ports are closed; the random part keeps an old magic number dead
     * when the number is used again */
    xmk_task_gone(k, 1u);
    CHECK(xmk_ports_open(k) == 1u);
    CHECK(xmk_magic_to_port(k, m1, &port, &sys) == XM_INVALID_MAGIC);
    CHECK(xmk_open_port(k, 3u, XW_PORT_PLAIN, NULL, 0u, 0u, 0, &port, &sys) == XM_OK);
    CHECK(port == 4u);
    CHECK(xmk_magic_to_port(k, m1, &port, &sys) == XM_INVALID_MAGIC);
}

static void test_kernel(void)
{
    kernel_ports t;
    memset(&t, 0, sizeof t);
    t.k = xmk_new(100u, on_arrival, NULL);

    CHECK(t.k != NULL);
    kernel_open_ports(&t);
    kernel_route_and_send(&t);
    xmk_free(t.k);
}

/* ---- the server and the client over a socket --------------------------------------------- */

static xsrv *server;

static void pump(void *context)
{
    (void)context;
    xsrv_step(server, 20);
}

static void test_wire(void)
{
    xcl *a;
    xcl *b;
    uint32_t pa;
    uint32_t ma;
    uint32_t pb;
    uint32_t mb;
    uint32_t p;
    uint32_t s;
    xcl_message msg;
    uint8_t letter[128];
    uint8_t hello[3] = {'h', 'e', 'y'};
    uint32_t n;

    server = xsrv_new(100u, 0u);
    CHECK(server != NULL);
    a = xcl_connect(xsrv_tcp_port(server));
    b = xcl_connect(xsrv_tcp_port(server));
    CHECK(a && b);
    xcl_set_pump(a, pump, NULL);
    xcl_set_pump(b, pump, NULL);

    CHECK(xcl_open(a, XW_PORT_CONNECTION, "*CHAT", 5u, 2u, 1, &pa, &ma) == XM_OK);
    CHECK(pa == 4u);
    CHECK(xcl_open(b, XW_PORT_PLAIN, NULL, 0u, 0u, 0, &pb, &mb) == XM_OK);
    CHECK(pb == 5u);
    CHECK(xsrv_connections(server) == 2u);

    /* an empty port: not terminated; a message that comes after: found at once */
    memset(&msg, 0, sizeof msg);
    CHECK(xcl_receive(a, pa, 0u, &msg) == XM_NOT_TERMINATED);
    n = make_letter(letter, "*CHAT", NULL, "join");
    CHECK(xcl_route(b, pb, 0u, letter, n) == XM_OK);
    CHECK(xcl_receive(a, pa, 0u, &msg) == XM_OK);
    CHECK(msg.type == XM_TYPE_ROUTED && msg.length == n && msg.sender_magic == mb);
    free(msg.data);

    /* the reply, by magic number: a plain message */
    CHECK(xcl_send(a, pa, mb, 0u, hello, 3u) == XM_OK);
    CHECK(xcl_receive(b, pb, 0u, &msg) == XM_OK);
    CHECK(msg.type == XM_TYPE_NORMAL && msg.length == 3u && memcmp(msg.data, "hey", 3) == 0);
    CHECK(msg.sender_magic == ma);
    free(msg.data);

    /* the magic number taken apart over the wire */
    CHECK(xcl_magic_to_port(b, ma, &p, &s) == XM_OK);
    CHECK(p == pa && s == 100u);
    CHECK(xcl_port_to_magic(b, pb, &s) == XM_OK && s == mb);

    /* XFWAK: a bell for each message that comes, once the port has asked for it. The
     * receive that asks finds the port empty. */
    CHECK(xcl_receive(a, pa, XW_FLAG_WAKE, &msg) == XM_NOT_TERMINATED);
    xcl_take_bells(a);
    CHECK(xcl_send(b, pb, ma, 0u, hello, 3u) == XM_OK);
    xcl_set_pump(a, pump, NULL);
    CHECK(xcl_receive(a, pa, 0u, &msg) == XM_OK); /* its reply carries the bell too  */
    free(msg.data);
    CHECK(xcl_take_bells(a) >= 1u);

    /* a receive that waits (XFWTF): the reply comes when a message does. The sender is the
     * other client; the pump runs the server, and the sender is called from inside it. */
    {
        /* a waits on pa with nothing in it; b sends first, then a's receive is asked: the
         * wait part is covered by the test of the XMP routines; here the message is there */
        CHECK(xcl_send(b, pb, ma, 0u, hello, 3u) == XM_OK);
        CHECK(xcl_receive(a, pa, XW_FLAG_WAIT, &msg) == XM_OK);
        free(msg.data);
    }

    /* a client that goes: its port is closed */
    xcl_close(b);
    xsrv_step(server, 50);
    xsrv_step(server, 50);
    CHECK(xsrv_connections(server) == 1u);
    CHECK(xcl_magic_to_port(a, mb, &p, &s) == XM_INVALID_MAGIC);

    xcl_close(a);
    xsrv_free(server);
    server = NULL;
}

/* A receive that waits: the request is sent, nothing is there, and the message that comes
 * LATER ends the wait. The pump of the waiting client sends it from a third client. */
static xcl *late_sender;
static uint32_t late_port;
static uint32_t late_magic;
static int late_sent;

static void late_pump(void *context)
{
    (void)context;
    if (!late_sent)
    {
        static const uint8_t bytes[2] = {'o', 'k'};
        xsrv_step(server, 20);
        late_sent = 1;
        /* the third client's call runs the server by its own pump, so the message arrives
         * while the first client's receive is waiting */
        xcl_send(late_sender, late_port, late_magic, 0u, bytes, 2u);
        return;
    }
    xsrv_step(server, 20);
}

static void test_wait(void)
{
    xcl *w;
    uint32_t pw;
    uint32_t mw;
    uint32_t ps;
    uint32_t ms;
    xcl_message msg;
    server = xsrv_new(100u, 0u);
    w = xcl_connect(xsrv_tcp_port(server));
    late_sender = xcl_connect(xsrv_tcp_port(server));
    xcl_set_pump(w, late_pump, NULL);
    xcl_set_pump(late_sender, pump, NULL);
    CHECK(xcl_open(w, XW_PORT_PLAIN, NULL, 0u, 0u, 0, &pw, &mw) == XM_OK);
    CHECK(xcl_open(late_sender, XW_PORT_PLAIN, NULL, 0u, 0u, 0, &ps, &ms) == XM_OK);
    late_port = ps;
    late_magic = mw;
    late_sent = 0;
    memset(&msg, 0, sizeof msg);
    /* the first pump call of the wait lets the server see the request and sends the
     * message; the reply follows from the arrival */
    CHECK(xcl_receive(w, pw, XW_FLAG_WAIT, &msg) == XM_OK);
    CHECK(late_sent == 1);
    CHECK(msg.length == 2u && msg.data && memcmp(msg.data, "ok", 2) == 0);
    free(msg.data);
    xcl_close(late_sender);
    xcl_close(w);
    xsrv_free(server);
    server = NULL;
}

/* ---- the XMP routines, as compiled PLANC code calls them ------------------------------ */

static uint32_t area;
#define CALLER   (area)
#define FRAME    (area + 256u)
#define DATA     (area + 2048u) /* the program's own bytes                    */
#define PARAM(i) (FRAME + 20u + (4u * (uint32_t)(i)))

static uint32_t call(void (*routine)(uint32_t))
{
    planc_st4(CALLER + 8u, FRAME);
    planc_k = 1;
    routine(CALLER);
    CHECK(planc_k == 0);
    return planc_w1;
}

static void put_bytes(uint32_t at, const char *s)
{
    uint32_t i;
    for (i = 0; s[i]; i++)
    {
        planc_st1(at + i, (uint8_t)s[i]);
    }
}

/* A BYTES parameter: address of element 0, lowest, highest. */
static void bytes_param(unsigned i, uint32_t at, uint32_t low, uint32_t high)
{
    planc_st4(PARAM(i), at);
    planc_st4(PARAM(i + 1), low);
    planc_st4(PARAM(i + 2), high);
}

/* The join letter that XMPBLET must build for the name *CHAT. */
static const uint8_t xmp_join[] = {123, 65, 0, 8, 255, 5, '*', 'C', 'H', 'A', 'T', 0};

/* The ports of the XMP test: the server's connection port and the test's own plain port. */
typedef struct
{
    uint32_t port_chat;
    uint32_t port_me;
    uint32_t magic_me;
} xmp_ports;

/* Opens the connection port *CHAT (2 seats) and the own plain port; a second open of the
 * same name is refused. */
static void xmp_open_ports(xmp_ports *t)
{
    /* the server's ports: a connection port with 2 seats, then my own plain port */
    put_bytes(DATA, "*CHAT");
    planc_st4(PARAM(0), 0u);
    bytes_param(1, DATA, 0u, 4u);
    planc_st4(PARAM(4), 1u); /* unique name                              */
    planc_st4(PARAM(5), 2u); /* seats                                    */
    CHECK(call(planc_p_XMPOPCN) == XM_OK);
    t->port_chat = planc_ld4(PARAM(6));
    CHECK(t->port_chat == 4u);
    planc_st4(PARAM(0), 0u);
    CHECK(call(planc_p_XMPFOPN) == XM_OK);
    t->port_me = planc_ld4(PARAM(1));
    CHECK(t->port_me == 5u);
    /* the same name again: refused */
    planc_st4(PARAM(0), 0u);
    bytes_param(1, DATA, 0u, 4u);
    planc_st4(PARAM(4), 1u);
    planc_st4(PARAM(5), 2u);
    CHECK(call(planc_p_XMPOPCN) == XM_R_NAME_TAKEN);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), t->port_me);
    CHECK(call(planc_p_XMPFP2M) == XM_OK);
    t->magic_me = planc_ld4(PARAM(2));
    CHECK(t->magic_me != 0u);
}

/* XMPBLET: the letter header with and without a system name, and a buffer that is too short. */
static void xmp_build_letter(void)
{
    uint32_t i;

    /* the letter: XMPBLET(buffer, 64, offSet, 123, system '', name '*CHAT') */
    bytes_param(0, DATA + 100u, 0u, 63u);
    planc_st4(PARAM(3), 64u);
    planc_st4(PARAM(4), 999u); /* an old offSet: not used                  */
    planc_st4(PARAM(5), 123u);
    bytes_param(6, DATA + 300u, 0u, 0xFFFFFFFFu); /* no system name: highest < lowest    */
    bytes_param(9, DATA, 0u, 4u);
    CHECK(call(planc_p_XMPBLET) == XM_OK);
    CHECK(planc_ld4(PARAM(4)) == 12u);
    for (i = 0; i < 12u; i++)
    {
        CHECK(planc_ld1(DATA + 100u + i) == xmp_join[i]);
    }
    /* with a system name the manual's example gives 22: 's-port' and 'scholar' */
    put_bytes(DATA + 400u, "s-port");
    put_bytes(DATA + 420u, "scholar");
    bytes_param(0, DATA + 100u, 0u, 63u);
    planc_st4(PARAM(3), 64u);
    planc_st4(PARAM(5), 123u);
    bytes_param(6, DATA + 420u, 0u, 6u);
    bytes_param(9, DATA + 400u, 0u, 5u);
    CHECK(call(planc_p_XMPBLET) == XM_OK);
    CHECK(planc_ld4(PARAM(4)) == 22u);
    /* the buffer is too short: -1 */
    planc_st4(PARAM(3), 20u);
    CHECK(call(planc_p_XMPBLET) == 0xFFFFFFFFu);
}

/* The join, as CHAT.PLNC sendJoin does it: letter, buffer, two writes, route. */
static void xmp_send_join(const xmp_ports *t)
{
    uint32_t ident;
    uint32_t written;

    /* the join, as CHAT.PLNC sendJoin does it: letter, buffer, two writes, route */
    bytes_param(0, DATA + 100u, 0u, 63u);
    planc_st4(PARAM(3), 64u);
    planc_st4(PARAM(5), 123u);
    bytes_param(6, DATA + 300u, 0u, 0xFFFFFFFFu);
    bytes_param(9, DATA, 0u, 4u);
    CHECK(call(planc_p_XMPBLET) == XM_OK);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 200u);
    CHECK(call(planc_p_XMPFGET) == XM_OK);
    ident = planc_ld4(PARAM(2));
    CHECK(ident != 0u);
    CHECK(xmp_buffers_in_use() == 1u);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 0u);          /* message displacement                     */
    planc_st4(PARAM(2), DATA + 100u); /* the letter header                        */
    planc_st4(PARAM(3), 0u);
    planc_st4(PARAM(4), 12u);
    CHECK(call(planc_p_XMPFWRI) == XM_OK);
    written = planc_ld4(PARAM(5));
    CHECK(written == 12u);
    put_bytes(DATA + 500u, "NICK");
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), written); /* where the first write ended              */
    planc_st4(PARAM(2), DATA + 500u);
    planc_st4(PARAM(3), 0u);
    planc_st4(PARAM(4), 4u);
    CHECK(call(planc_p_XMPFWRI) == XM_OK);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), ident);
    planc_st4(PARAM(2), t->port_me);
    CHECK(call(planc_p_XMPROUT) == XM_OK);
    CHECK(xmp_buffers_in_use() == 0u); /* a message that was sent is not ours      */
}

/* The server side: receive the join on the connection port, read it, release the buffer. */
static void xmp_receive_join(const xmp_ports *t)
{
    uint32_t ty;
    uint32_t hash;
    uint32_t ident;
    uint32_t len;
    uint32_t i;

    /* the server side: receive on the connection port; status 0, type ROUTED, 16 bytes */
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), t->port_chat);
    CHECK(call(planc_p_XMPFRCV) == XM_OK);
    ty = planc_ld4(PARAM(2));
    hash = planc_ld4(PARAM(3));
    ident = planc_ld4(PARAM(4));
    len = planc_ld4(PARAM(5));
    CHECK(ty == XM_TYPE_ROUTED && len == 16u && hash != 0u);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), ident);
    CHECK(call(planc_p_XMPFMST) == XM_OK);
    CHECK(planc_ld4(PARAM(2)) == XM_TYPE_ROUTED);
    CHECK(planc_ld4(PARAM(3)) == t->magic_me); /* the sender's FULL magic number       */
    CHECK(planc_ld4(PARAM(4)) == 16u);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 0u);
    planc_st4(PARAM(2), DATA + 600u);
    planc_st4(PARAM(3), 0u);
    planc_st4(PARAM(4), 16u);
    CHECK(call(planc_p_XMPFREA) == XM_OK);
    CHECK(planc_ld4(PARAM(5)) == 16u);
    for (i = 0; i < 12u; i++)
    {
        CHECK(planc_ld1(DATA + 600u + i) == xmp_join[i]);
    }
    CHECK(planc_ld1(DATA + 612u) == 'N' && planc_ld1(DATA + 615u) == 'K');
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), ident);
    CHECK(call(planc_p_XMPFREL) == XM_OK);
    CHECK(xmp_buffers_in_use() == 0u);
}

/* The reply by magic number, a seat given back, and the errors of a bad buffer. */
static void xmp_reply_and_errors(const xmp_ports *t)
{
    uint32_t ident;
    uint32_t got;

    /* the port is empty now: 16896, XMXENTM, and not an error of the call */
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), t->port_chat);
    CHECK(call(planc_p_XMPFRCV) == XM_NOT_TERMINATED);

    /* the reply by magic number: get, write, XMPSEND; then the receive on my own port */
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 8u);
    CHECK(call(planc_p_XMPFGET) == XM_OK);
    ident = planc_ld4(PARAM(2));
    put_bytes(DATA + 700u, "WELCOME!");
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 0u);
    planc_st4(PARAM(2), DATA + 700u);
    planc_st4(PARAM(3), 0u);
    planc_st4(PARAM(4), 8u);
    CHECK(call(planc_p_XMPFWRI) == XM_OK);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), ident);
    planc_st4(PARAM(2), t->port_chat);
    planc_st4(PARAM(3), t->magic_me);
    CHECK(call(planc_p_XMPSEND) == XM_OK);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), t->port_me);
    CHECK(call(planc_p_XMPFRCV) == XM_OK);
    CHECK(planc_ld4(PARAM(2)) == XM_TYPE_NORMAL);
    CHECK(planc_ld4(PARAM(5)) == 8u);
    got = planc_ld4(PARAM(4));
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 0u);
    planc_st4(PARAM(2), DATA + 800u);
    planc_st4(PARAM(3), 0u);
    planc_st4(PARAM(4), 8u);
    CHECK(call(planc_p_XMPFREA) == XM_OK);
    CHECK(memcmp(planc_mem + DATA + 800u, "WELCOME!", 8) == 0);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), got);
    CHECK(call(planc_p_XMPFREL) == XM_OK);

    /* a seat given back with XMPINFC, and the errors of a bad buffer */
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), t->port_chat);
    planc_st4(PARAM(2), 1u);
    planc_st4(PARAM(3), 0u);
    CHECK(call(planc_p_XMPINFC) == XM_OK);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 0x77u);
    CHECK(call(planc_p_XMPFREL) == XM_ILLEGAL_BUFFER);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 0u);
    planc_st4(PARAM(2), DATA);
    planc_st4(PARAM(3), 0u);
    planc_st4(PARAM(4), 1u);
    CHECK(call(planc_p_XMPFWRI) == XM_NO_DEFAULT_MESSAGE);
}

/* A write past the end of the buffer, an odd displacement rounded up, a read that goes on
 * where the last one stopped. */
static void xmp_write_and_read_limits(void)
{
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 10u);
    CHECK(call(planc_p_XMPFGET) == XM_OK);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 0u);
    planc_st4(PARAM(2), DATA + 700u);
    planc_st4(PARAM(3), 0u);
    planc_st4(PARAM(4), 11u);
    CHECK(call(planc_p_XMPFWRI) == XM_ILLEGAL_LENGTH);
    planc_st4(PARAM(1), 3u); /* odd: rounded up to 4                     */
    planc_st4(PARAM(4), 4u);
    CHECK(call(planc_p_XMPFWRI) == XM_OK);
    planc_st4(PARAM(0), 0u);
    planc_st4(PARAM(1), 0u);
    planc_st4(PARAM(2), DATA + 900u);
    planc_st4(PARAM(3), 0u);
    planc_st4(PARAM(4), 4u);
    CHECK(call(planc_p_XMPFREA) == XM_OK); /* bytes 0..3: the fill byte at 3 is 0      */
    CHECK(planc_ld1(DATA + 903u) == 0u);
    planc_st4(PARAM(1), 0xFFFFFFFFu); /* go on                                    */
    planc_st4(PARAM(4), 100u);
    CHECK(call(planc_p_XMPFREA) == XM_OK);
    CHECK(planc_ld4(PARAM(5)) == 4u); /* what is left of the 8 bytes              */
}

static void test_xmp(void)
{
    xcl *c;
    xmp_ports t;

    server = xsrv_new(100u, 0u);
    c = xcl_connect(xsrv_tcp_port(server));
    xcl_set_pump(c, pump, NULL);
    xmp_use_client(c);
    area = planc_place(8192u);

    xmp_open_ports(&t);
    xmp_build_letter();
    xmp_send_join(&t);
    xmp_receive_join(&t);
    xmp_reply_and_errors(&t);
    xmp_write_and_read_limits();

    /* nobody listens any more: XMSG is not running */
    xmp_use_client(NULL);
    xcl_close(c);
    xsrv_free(server);
    server = NULL;
}

/* ---- an empty poll after a request (BUGS.md H20) ---------------------------------------- */

/* The kernel keeps who is owed what: a message to a named port is a request, one to a plain
 * port is a delivery. */
static void test_owed(void)
{
    xmk *k = xmk_new(100u, NULL, NULL);
    uint32_t ps;
    uint32_t ms;
    uint32_t pc;
    uint32_t mc;
    uint32_t to[4];
    xmk_msg *m = NULL;
    uint8_t data[2] = {1, 2};

    CHECK(xmk_open_port(k, 1u, XW_PORT_NAMED, "SERVICE", 7u, 0u, 1, &ps, &ms) == XM_OK);
    CHECK(xmk_open_port(k, 2u, XW_PORT_PLAIN, NULL, 0u, 0u, 0, &pc, &mc) == XM_OK);
    CHECK(xmk_owed_by(k, 2u, to, 4u) == 0u);

    /* a request: owed while queued, while taken, and until the service receives again */
    CHECK(xmk_send(k, 2u, pc, ms, data, 2u, 0) == XM_OK);
    CHECK(xmk_owed_by(k, 2u, to, 4u) == 1u && to[0] == 1u);
    CHECK(xmk_receive(k, 1u, ps, &m) == XM_OK);
    xmk_msg_free(m);
    CHECK(xmk_owed_by(k, 2u, to, 4u) == 1u);
    CHECK(xmk_send(k, 1u, ps, mc, data, 2u, 0) == XM_OK); /* the answer          */
    CHECK(xmk_owed_by(k, 1u, to, 4u) == 0u);              /* a delivery, not owed */
    CHECK(xmk_receive(k, 1u, ps, &m) == XM_NOT_TERMINATED);
    CHECK(xmk_owed_by(k, 2u, to, 4u) == 0u);

    /* a request the service never takes: a service that waits is done with it */
    CHECK(xmk_send(k, 2u, pc, ms, data, 2u, 0) == XM_OK);
    CHECK(xmk_owed_by(k, 2u, to, 4u) == 1u);
    xmk_task_waits(k, 1u);
    CHECK(xmk_owed_by(k, 2u, to, 4u) == 0u);

    /* a service that goes */
    CHECK(xmk_send(k, 2u, pc, ms, data, 2u, 0) == XM_OK);
    CHECK(xmk_owed_by(k, 2u, to, 4u) == 1u);
    xmk_task_gone(k, 1u);
    CHECK(xmk_owed_by(k, 2u, to, 4u) == 0u);
    xmk_free(k);
}

static xcl *hold_service;
static uint32_t hold_service_port;
static uint32_t hold_client_magic;
static int hold_stage;
static int hold_answers;

/* The client's poll is held; each pass the service does one more step: take the request,
 * then answer it (or only come back to a receive). */
static void hold_pump(void *context)
{
    xcl_message msg;
    static const uint8_t bytes[2] = {'o', 'k'};
    (void)context;
    xsrv_step(server, 20);
    memset(&msg, 0, sizeof msg);
    if (hold_stage == 0)
    {
        hold_stage = 1;
        if (xcl_receive(hold_service, hold_service_port, 0u, &msg) == XM_OK)
        {
            free(msg.data);
        }
    }
    else if (hold_stage == 1)
    {
        hold_stage = 2;
        if (hold_answers)
        {
            xcl_send(hold_service, hold_service_port, hold_client_magic, 0u, bytes, 2u);
        }
        else
        {
            xcl_receive(hold_service, hold_service_port, 0u, &msg); /* empty: back at a receive */
        }
    }
}

static void test_hold_one(int answers)
{
    xcl *c;
    uint32_t pc;
    uint32_t mc;
    uint32_t pv;
    uint32_t mv;
    xcl_message msg;
    uint8_t letter[128];
    uint32_t n;
    int st;

    server = xsrv_new(100u, 0u);
    c = xcl_connect(xsrv_tcp_port(server));
    hold_service = xcl_connect(xsrv_tcp_port(server));
    xcl_set_pump(c, pump, NULL);
    xcl_set_pump(hold_service, pump, NULL);
    CHECK(xcl_open(hold_service, XW_PORT_NAMED, "*CHAT", 5u, 0u, 1, &pv, &mv) == XM_OK);
    CHECK(xcl_open(c, XW_PORT_PLAIN, NULL, 0u, 0u, 0, &pc, &mc) == XM_OK);
    hold_service_port = pv;
    hold_client_magic = mc;
    hold_stage = 0;
    hold_answers = answers;
    n = make_letter(letter, "*CHAT", NULL, "ask");
    CHECK(xcl_route(c, pc, 0u, letter, n) == XM_OK);

    /* the poll comes before the service has run: it is not answered "empty" */
    xcl_set_pump(c, hold_pump, NULL);
    memset(&msg, 0, sizeof msg);
    st = xcl_receive(c, pc, 0u, &msg);
    if (answers)
    {
        CHECK(st == XM_OK && msg.length == 2u);
        free(msg.data);
    }
    else
    {
        CHECK(st == XM_NOT_TERMINATED);
    }
    CHECK(hold_stage == 2); /* the service got to run first */

    /* the service is back at a receive: nothing is owed, an empty poll is answered at once */
    hold_stage = 99;
    xcl_set_pump(c, pump, NULL);
    xcl_receive(hold_service, hold_service_port, 0u, &msg);
    CHECK(xcl_receive(c, pc, 0u, &msg) == XM_NOT_TERMINATED);

    xcl_close(hold_service);
    xcl_close(c);
    xsrv_free(server);
    server = NULL;
}

static void test_hold(void)
{
    test_hold_one(1);
    test_hold_one(0);
}

int main(void)
{
    planc_start();
    test_kernel();
    test_owed();
    test_wire();
    test_wait();
    test_hold();
    test_xmp();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
