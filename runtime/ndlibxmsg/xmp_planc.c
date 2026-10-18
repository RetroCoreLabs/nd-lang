/*
 * xmp_planc.c - the XMP routines of the COSMOS programmers library for PLANC, as host C.
 * See xmp_planc.h for the calling convention and for which routines are written.
 *
 * WHAT IS BEHIND EACH ROUTINE
 *   The library is the PLANC form of the XMSG functions (XFOPN, XFGET, XFWRI, ...): the
 *   routine name is XMP + the function (XMPFOPN = XMP + F + OPN). The behaviour comes from
 *   the manual (COSMOS Programmer Guide ND-60.164.3, as read in
 *   NDInsight/Developer/Languages/Application/COSMOS-XMP-LIBRARY.md and
 *   SINTRAN/XMSG/DOC/XMSG-API.md), and where the chat sources recorded what the real
 *   library did ("MEASURED on D100", CHATSV.PLNC and CHAT.PLNC), from that. A rule with
 *   neither is marked NOT MEASURED. The CODE of the real library (XMP-500-B02.NRF) was
 *   NOT disassembled here; only its behaviour as seen by the chat is followed.
 *
 * MESSAGE BUFFERS are kept here, in the program, not in the message system process:
 * XMPFGET makes one, XMPFWRI and XMPFREA move bytes between it and the program's memory,
 * and only a SEND or a ROUTE gives the bytes to the process. What a program can see is the
 * same. What it cannot see is the limited message space of the real kernel (XEMFL).
 *
 * "THE CURRENT MESSAGE" - XMPFWRI, XMPFREA and XMPFSND have no message parameter. They act
 * on the "task current" message: the one XMPFGET made last, or XMPFRCV received last, or
 * XMPSEND named last (CHATSV.PLNC 3745: "XMPFGET reserves a buffer and makes it CURRENT").
 * The PORT current message of the guide is the same one here: there is one program and
 * one current message; NOT MEASURED whether the two differ for a program with several
 * ports (the chat servers comment 3750 worries about it and uses XMPSEND to be safe).
 */
#include "xmp_planc.h"

#include "xmsg_kernel.h"
#include "xmsg_net.h"
#include "xmsg_server.h"
#include "xmsg_status.h"
#include "xmsg_wire.h"

#include "planc_rt.h"
#include "planc_term.h"

#include <stdlib.h>
#include <string.h>

enum
{
    MAX_BUFFERS = 64,
    IDENT_BASE = 0x400, /* a message identifier is a number that is never 0 */
    IDENT_STEP = 0x10,
    DEFAULT_TCP_PORT = XSRV_DEFAULT_TCP_PORT,
    ARG_BASE = 20,            /* B.24B: the first parameter of a routine          */
    STATUS_FORMAT_ERROR = -1, /* the buffer-formatting calls return -1 on an error
                                       (COSMOS-XMP-LIBRARY.md section 6)                */
    SEND_FLAG_MASK = XW_FLAG_WAIT | XW_FLAG_WAKE | XW_FLAG_SECURE
};

typedef struct
{
    int used;
    uint8_t *data;
    uint32_t capacity;  /* the size asked for in XMPFGET, or the length received */
    uint32_t length;    /* bytes in the message                             */
    uint32_t read_disp; /* where XMPFREA with displacement -1 goes on        */
    uint8_t type;       /* enum xm_message_type of a received message, else 0 */
    uint32_t sender;    /* the sender's magic number                        */
    int32_t reason;     /* a returned message: why                          */
} buffer;

static buffer buffers[MAX_BUFFERS];
static int current = -1; /* the task-current message, an index of buffers     */
static xcl *client;
static int client_is_injected;

/* ---- the connection ------------------------------------------------------------------ */

static void drain_bells(void)
{
    if (!client)
    {
        return;
    }
    xcl_drain(client);
    if (xcl_broken(client))
    {
        planc_term_watch(-1, NULL); /* a dead descriptor would end every sleep       */
    }
}

/* The connection to ndxmsgd; made at the first call. NULL when nobody listens: the
 * routine then gives XM_NOT_RUNNING, as XMSG does on a SINTRAN machine where START-XMSG
 * was not given (CHATSV.PLNC 7330). A server that starts later is found by the next call. */
static xcl *connection(void)
{
    if (client && xcl_broken(client) && !client_is_injected)
    {
        xcl_close(client);
        client = NULL;
    }
    if (!client)
    {
        const char *text = getenv("PLANC_XMSG_PORT");
        unsigned long port = text && text[0] ? strtoul(text, NULL, 10) : DEFAULT_TCP_PORT;
        client = xcl_connect((uint16_t)port);
        if (client)
        {
            planc_term_watch(xcl_fd(client), drain_bells);
        }
    }
    return client;
}

void xmp_use_client(xcl *c)
{
    int i;
    for (i = 0; i < MAX_BUFFERS; i++)
    {
        free(buffers[i].data);
        memset(&buffers[i], 0, sizeof buffers[i]);
    }
    current = -1;
    client = c;
    client_is_injected = c != NULL;
}

uint32_t xmp_buffers_in_use(void)
{
    uint32_t n = 0;
    int i;
    for (i = 0; i < MAX_BUFFERS; i++)
    {
        n += buffers[i].used ? 1u : 0u;
    }
    return n;
}

/* ---- the frame ----------------------------------------------------------------------- */

static uint32_t frame_of(uint32_t pb)
{
    return planc_ld4(pb + 8u);
}
static uint32_t arg(uint32_t r, unsigned i)
{
    return planc_ld4(r + ARG_BASE + (4u * i));
}
static void set_arg(uint32_t r, unsigned i, uint32_t v)
{
    planc_st4(r + ARG_BASE + (4u * i), v);
}

/* A library routine ends with the status as its out-value and K clear (ND5 8154). */
static void finish(uint32_t status)
{
    planc_w1 = status;
    planc_k = 0;
}

/* A BYTES parameter starting at word `i`: the address of element 0, the lowest index and
 * the highest (docs/host/design.md; the same three words #MON_P's T routine takes). The
 * bytes are the ones from the lowest to the highest index. */
static void bytes_arg(uint32_t r, unsigned i, uint32_t *at, uint32_t *length)
{
    uint32_t addr0 = arg(r, i);
    uint32_t low = arg(r, i + 1u);
    uint32_t high = arg(r, i + 2u);
    *at = addr0 + low;
    *length = planc_s4(high) >= planc_s4(low) ? high - low + 1u : 0u;
}

/* ---- message buffers ------------------------------------------------------------------ */

static uint32_t ident_of(int slot)
{
    return IDENT_BASE + (IDENT_STEP * (uint32_t)slot);
}

static int slot_of(uint32_t ident)
{
    uint32_t off;
    int slot;
    if (ident < IDENT_BASE)
    {
        return -1;
    }
    off = ident - IDENT_BASE;
    if (off % IDENT_STEP)
    {
        return -1;
    }
    slot = (int)(off / IDENT_STEP);
    return slot < MAX_BUFFERS && buffers[slot].used ? slot : -1;
}

static int new_buffer(uint32_t capacity)
{
    int i;
    for (i = 0; i < MAX_BUFFERS; i++)
    {
        if (!buffers[i].used)
        {
            memset(&buffers[i], 0, sizeof buffers[i]);
            buffers[i].data = (uint8_t *)calloc(capacity ? capacity : 1u, 1);
            if (!buffers[i].data)
            {
                return -1;
            }
            buffers[i].used = 1;
            buffers[i].capacity = capacity;
            return i;
        }
    }
    return -1;
}

static void free_buffer(int slot)
{
    free(buffers[slot].data);
    memset(&buffers[slot], 0, sizeof buffers[slot]);
    if (current == slot)
    {
        current = -1;
    }
}

/* ---- the ports ------------------------------------------------------------------------ */

void planc_p_XMPFOPN(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    uint32_t port = 0;
    uint32_t magic = 0;
    xcl *c = connection();
    int st;
    if (!c)
    {
        finish(XM_NOT_RUNNING);
        return;
    }
    st = xcl_open(c, XW_PORT_PLAIN, NULL, 0, 0, 0, &port, &magic);
    if (st == XM_OK)
    {
        set_arg(r, 1, port);
    }
    finish((uint32_t)st);
}

void planc_p_XMPFCLS(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    xcl *c = connection();
    finish(c ? (uint32_t)xcl_close_port(c, arg(r, 1)) : (uint32_t)XM_NOT_RUNNING);
}

static void open_named(uint32_t pb, int kind)
{
    uint32_t r = frame_of(pb);
    uint32_t at;
    uint32_t length;
    uint32_t port = 0;
    uint32_t magic = 0;
    uint32_t seats = 0;
    uint32_t i;
    unsigned port_at = kind == XW_PORT_CONNECTION ? 6u : 4u;
    char name[XW_NAME_MAX];
    int unique = 0;
    int st;
    xcl *c = connection();
    if (!c)
    {
        finish(XM_NOT_RUNNING);
        return;
    }
    bytes_arg(r, 1, &at, &length);
    if (length > XW_NAME_MAX)
    {
        finish(XM_R_MISSING_PARAMETER);
        return;
    }
    for (i = 0; i < length; i++)
    {
        name[i] = (char)planc_ld1(at + i);
    }
    if (kind == XW_PORT_CONNECTION)
    {
        unique = arg(r, 4) != 0u;
        seats = arg(r, 5);
    }
    st = xcl_open(c, kind, name, length, seats, unique, &port, &magic);
    if (st == XM_OK)
    {
        set_arg(r, port_at, port);
    }
    finish((uint32_t)st);
}

/* XMPOPNM(flags, name, port W): a port with a name. */
void planc_p_XMPOPNM(uint32_t pb)
{
    open_named(pb, XW_PORT_NAMED);
}

/* XMPOPCN(flags, name, unique, maxConnections, port W): a connection port. "XMPOPCN with a
 * seat count" (COSMOS-XMP-LIBRARY.md section 6). */
void planc_p_XMPOPCN(uint32_t pb)
{
    open_named(pb, XW_PORT_CONNECTION);
}

/* XMPINFC(flags, port, extraConn, serial): "increment free connection count - give a seat
 * back". The serial number is not used here. */
void planc_p_XMPINFC(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    xcl *c = connection();
    finish(c ? (uint32_t)xcl_add_seats(c, arg(r, 1), (int32_t)arg(r, 2))
             : (uint32_t)XM_NOT_RUNNING);
}

void planc_p_XMPFP2M(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    uint32_t magic = 0;
    xcl *c = connection();
    int st = c ? xcl_port_to_magic(c, arg(r, 1), &magic) : XM_NOT_RUNNING;
    if (st == XM_OK)
    {
        set_arg(r, 2, magic);
    }
    finish((uint32_t)st);
}

/* XMPFM2P(flags, magic, port W, system W, rtinfo W, extra W): "take a magic number apart
 * into port number and system number" (CHATSV.PLNC 7378). The last two are what XFM2P
 * returns in the X register, an index; NOT MEASURED, 0 here. */
void planc_p_XMPFM2P(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    uint32_t port = 0;
    uint32_t system = 0;
    xcl *c = connection();
    int st = c ? xcl_magic_to_port(c, arg(r, 1), &port, &system) : XM_NOT_RUNNING;
    if (st == XM_OK)
    {
        set_arg(r, 2, port);
        set_arg(r, 3, system);
        set_arg(r, 4, 0u);
        set_arg(r, 5, 0u);
    }
    finish((uint32_t)st);
}

/* ---- the message buffers --------------------------------------------------------------- */

/* XMPFGET(flags, size, ident W): a buffer of `size` bytes, made the current message. */
void planc_p_XMPFGET(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    uint32_t size = arg(r, 1);
    int slot;
    if (planc_s4(size) <= 0 || size > XW_MAX_MESSAGE)
    {
        finish(XM_ILLEGAL_LENGTH); /* XEILM                              */
        return;
    }
    slot = new_buffer(size);
    if (slot < 0)
    {
        finish(XM_MESSAGE_SPACE_FULL); /* XEMFL                              */
        return;
    }
    current = slot;
    set_arg(r, 2, ident_of(slot));
    finish(XM_OK);
}

/* XMPFREL(flags, ident): the buffer is given back. */
void planc_p_XMPFREL(uint32_t pb)
{
    int slot = slot_of(arg(frame_of(pb), 1));
    if (slot < 0)
    {
        finish(XM_ILLEGAL_BUFFER); /* XEIBP                              */
        return;
    }
    free_buffer(slot);
    finish(XM_OK);
}

/* XMPFWRI(flags, msgDisp, userAddress, userDisp, userLength, written W): bytes from the
 * program into the current message. msgDisp -1 appends. An odd displacement is rounded
 * up and the byte skipped is a fill byte (XMSG-API.md section 3, XFWRI: "DISP=-1 =
 * append; odd DISP rounded up (+fill byte)"). `written` is the number of bytes written
 * (XFWRI: "D=written"); the chat uses it as the displacement of the next write. */
void planc_p_XMPFWRI(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    uint32_t disp = arg(r, 1);
    uint32_t user = arg(r, 2) + arg(r, 3);
    uint32_t n = arg(r, 4);
    uint32_t i;
    buffer *m;
    if (current < 0 || !buffers[current].used)
    {
        finish(XM_NO_DEFAULT_MESSAGE); /* XENDM                              */
        return;
    }
    m = &buffers[current];
    if (planc_s4(n) < 0)
    {
        finish(XM_BAD_TRANSFER_LENGTH); /* XEITL                              */
        return;
    }
    if (disp == 0xFFFFFFFFu)
    {
        disp = m->length;
    }
    else if (disp & 1u)
    {
        if (disp < m->capacity)
        {
            m->data[disp] = 0u; /* the fill byte                      */
        }
        disp++;
    }
    if (disp > m->capacity || n > m->capacity - disp)
    {
        finish(XM_ILLEGAL_LENGTH); /* XEILM: not enough space left       */
        return;
    }
    for (i = 0; i < n; i++)
    {
        m->data[disp + i] = (uint8_t)planc_ld1(user + i);
    }
    if (disp + n > m->length)
    {
        m->length = disp + n;
    }
    set_arg(r, 5, n);
    finish(XM_OK);
}

/* XMPFREA(flags, msgDisp, userAddress, userDisp, userLength, read W): bytes from the
 * current message into the program. msgDisp -1 goes on where the last read stopped.
 * A request for more than the message holds gives what there is (NOT MEASURED: the
 * guide's XEITL may be what the real library gives; the chat asks for exactly the
 * length of the message). */
void planc_p_XMPFREA(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    uint32_t disp = arg(r, 1);
    uint32_t user = arg(r, 2) + arg(r, 3);
    uint32_t want = arg(r, 4);
    uint32_t n;
    uint32_t i;
    buffer *m;
    if (current < 0 || !buffers[current].used)
    {
        finish(XM_NO_DEFAULT_MESSAGE);
        return;
    }
    m = &buffers[current];
    if (planc_s4(want) < 0)
    {
        finish(XM_BAD_TRANSFER_LENGTH);
        return;
    }
    if (disp == 0xFFFFFFFFu)
    {
        disp = m->read_disp;
    }
    if (disp > m->length)
    {
        finish(XM_BAD_DISPLACEMENT); /* XEIDP                              */
        return;
    }
    n = m->length - disp < want ? m->length - disp : want;
    for (i = 0; i < n; i++)
    {
        planc_st1(user + i, m->data[disp + i]);
    }
    m->read_disp = disp + n;
    set_arg(r, 5, n);
    finish(XM_OK);
}

/* XMPFMST(flags, ident, type W, remoteMagic W, length W). */
void planc_p_XMPFMST(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    int slot = slot_of(arg(r, 1));
    if (slot < 0)
    {
        finish(XM_ILLEGAL_BUFFER);
        return;
    }
    set_arg(r, 2, buffers[slot].type);
    set_arg(r, 3, buffers[slot].sender);
    set_arg(r, 4, buffers[slot].length);
    finish(XM_OK);
}

/* ---- sending and receiving ------------------------------------------------------------ */

/* XMPFRCV(flags, port, msgType W, remotePort W, ident W, length W). "XMOK is a successful
 * receive" with the message type in msgType, and an empty port is 16896, XMXENTM
 * (CHATSV.PLNC 7140, MEASURED on D100 2026-08-18: "SV: rcv st= 0 t= 2 len= 25"). The
 * remote port is the 16-bit hash of the sender's magic number ("XMPFRCV hands back only a
 * hashed port", CHATSV.PLNC 7364). For a returned message (type 4) the length slot holds
 * the reason, in the standard form ("If msgType is XMTRE, msgLengthOrStat contains the
 * error status", CHATSV.PLNC 7392). */
void planc_p_XMPFRCV(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    uint32_t flags = arg(r, 0) & SEND_FLAG_MASK;
    xcl_message m;
    int st;
    int slot;
    xcl *c = connection();
    if (!c)
    {
        finish(XM_NOT_RUNNING);
        return;
    }
    memset(&m, 0, sizeof m);
    st = xcl_receive(c, arg(r, 1), flags, &m);
    if (st != XM_OK)
    {
        finish((uint32_t)st);
        return;
    }
    slot = new_buffer(m.length);
    if (slot < 0)
    {
        free(m.data);
        finish(XM_MESSAGE_SPACE_FULL);
        return;
    }
    memcpy(buffers[slot].data, m.data, m.length);
    free(m.data);
    buffers[slot].length = m.length;
    buffers[slot].type = m.type;
    buffers[slot].sender = m.sender_magic;
    buffers[slot].reason = m.reason;
    current = slot;
    set_arg(r, 2, m.type);
    set_arg(r, 3, (m.sender_magic >> 16) ^ (m.sender_magic & 0xFFFFu));
    set_arg(r, 4, ident_of(slot));
    set_arg(r, 5, m.type == XM_TYPE_RETURN ? (uint32_t)(XM_NOT_TERMINATED - m.reason) : m.length);
    finish(XM_OK);
}

/* Sends buffer `slot` from `port` to `magic`, and gives the buffer up when it went. */
static void send_buffer(int slot, uint32_t port, uint32_t magic, uint32_t flags)
{
    xcl *c = connection();
    int st;
    if (!c)
    {
        finish(XM_NOT_RUNNING);
        return;
    }
    st = xcl_send(c, port, magic, flags & SEND_FLAG_MASK, buffers[slot].data, buffers[slot].length);
    if (st == XM_OK)
    {
        free_buffer(slot); /* a message that was sent is not ours any more   */
    }
    finish((uint32_t)st);
}

/* XMPSEND(flags, ident, localPort, magic): the message `ident` is made the current one
 * and sent. The chat uses it because XMPFSND takes whatever is current (CHATSV.PLNC
 * 3752). */
void planc_p_XMPSEND(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    int slot = slot_of(arg(r, 1));
    if (slot < 0)
    {
        finish(XM_ILLEGAL_BUFFER);
        return;
    }
    current = slot;
    send_buffer(slot, arg(r, 2), arg(r, 3), arg(r, 0));
}

/* XMPFSND(flags, localPort, magic): the current message is sent. */
void planc_p_XMPFSND(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    if (current < 0 || !buffers[current].used)
    {
        finish(XM_NO_DEFAULT_MESSAGE);
        return;
    }
    send_buffer(current, arg(r, 1), arg(r, 2), arg(r, 0));
}

/* XMPROUT(flags, ident, myPort): the message is a letter for XROUT; it is sent and the
 * name in it is looked up. */
void planc_p_XMPROUT(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    int slot = slot_of(arg(r, 1));
    int st;
    xcl *c;
    if (slot < 0)
    {
        finish(XM_ILLEGAL_BUFFER);
        return;
    }
    c = connection();
    if (!c)
    {
        finish(XM_NOT_RUNNING);
        return;
    }
    st = xcl_route(c, arg(r, 2), arg(r, 0) & SEND_FLAG_MASK, buffers[slot].data,
                   buffers[slot].length);
    if (st == XM_OK)
    {
        free_buffer(slot);
    }
    finish((uint32_t)st);
}

/* ---- the letter ------------------------------------------------------------------------ */

/* Puts one string parameter at `at`: its number negated, its length, its bytes, and a fill
 * byte if the next parameter would start on an odd byte. Returns the new end. */
static uint32_t put_string_parameter(uint8_t *letter, uint32_t at, int number, const uint32_t from,
                                     uint32_t length)
{
    uint32_t i;
    letter[at++] = XRP_STRING_CODE(number);
    letter[at++] = (uint8_t)length;
    for (i = 0; i < length; i++)
    {
        letter[at++] = (uint8_t)planc_ld1(from + i);
    }
    if (at & 1u)
    {
        letter[at++] = 0u;
    }
    return at;
}

/* XMPBLET(headerBuffer, lengthBuffer, offSet RW, serialNumber, systemName, portName):
 * formats the header of an XSLET letter in the program's buffer: serial number, service
 * 65 (XSLET), the length of the parameters, parameter 1 the port name, and parameter 2
 * the system name when there is one; every parameter starts on an even byte. `offSet`
 * gets the length of the header - where the program's own bytes go. The check against the
 * manual's example: serial 123, 's-port' and 'scholar' make offset 22 (XMSG-API.md
 * section 4.2); the chat letter to the name *CHAT with no system name has one parameter of
 * 2 + 5 + 1 fill = 8 bytes, so the header is 12 bytes and offSet is 12 (see the unit test).
 * The value of offSet on the way IN is not used: the chat calls this with whatever the
 * last write left there, and a start at that offset would build every letter after the
 * first in the wrong place (NOT MEASURED against the real library, which reads it as
 * READ WRITE). Errors are -1: the buffer is too short, or a name is too long. */
void planc_p_XMPBLET(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    uint32_t buf;
    uint32_t buf_length;
    uint32_t name;
    uint32_t name_length;
    uint32_t system;
    uint32_t system_length;
    uint32_t room;
    uint32_t at;
    uint32_t params;
    uint8_t letter[(XW_NAME_MAX * 2) + 16];
    bytes_arg(r, 0, &buf, &buf_length);
    room = arg(r, 3);
    bytes_arg(r, 6, &system, &system_length);
    bytes_arg(r, 9, &name, &name_length);
    if (name_length == 0u || name_length > XW_NAME_MAX || system_length > XW_NAME_MAX)
    {
        finish((uint32_t)STATUS_FORMAT_ERROR);
        return;
    }
    at = XROUT_HEADER_BYTES;
    at = put_string_parameter(letter, at, XRP_PORT_NAME, name, name_length);
    if (system_length > 0u)
    {
        at = put_string_parameter(letter, at, XRP_SYSTEM_NAME, system, system_length);
    }
    params = at - XROUT_HEADER_BYTES;
    if (at > room || at > buf_length)
    {
        finish((uint32_t)STATUS_FORMAT_ERROR);
        return;
    }
    letter[0] = (uint8_t)(arg(r, 5) & 0x7Fu); /* "High bit (bit 7) should be 0"     */
    letter[1] = XS_LETTER;
    xw_put16(letter + 2, params);
    {
        uint32_t i;
        for (i = 0; i < at; i++)
        {
            planc_st1(buf + i, letter[i]);
        }
    }
    set_arg(r, 4, at);
    finish(XM_OK);
}
