/*
 * xmsg_status.h - the names and numbers of XMSG that ndlibxmsg uses: the STANDARD status
 * values of the XMSG library for PLANC, the message types, the option bits, and the
 * XROUT letter services.
 *
 * Source of every number: the file XMP-B02:DEFS of the COSMOS programmers library
 * ND-10609 (a copy is tests/corpus/include/XMP-B02.DEFS, 7-bit text after taking the
 * top bit off each byte), where each symbol is named in the comment beside it. Only the
 * symbols the chat programs and this library use are here; the rest of the file is
 * the same list.
 *
 * "STANDARD values" are what the PLANC library returns: 0 is OK and errors are
 * POSITIVE numbers from 16896 (XMXKXXX = 41000B). The negative XE... symbols of the raw
 * monitor call are NOT used here: this library is the library, not the monitor call.
 */
#ifndef XMSG_STATUS_H
#define XMSG_STATUS_H

#include <stdint.h>

/* STANDARD status values (XMP-B02:DEFS, "AS STANDARD VALUES"). */
enum xm_status {
    XM_OK = 0,                      /* XMOK: done                                        */
    XM_NOT_TERMINATED = 16896,      /* XMXENTM: not terminated - an empty port, no error */
    XM_NO_PORTS = 16905,            /* XMXENOP: no more ports available                  */
    XM_NO_DEFAULT_MESSAGE = 16907,  /* XMXENDM: no default (current) message             */
    XM_ILLEGAL_FUNCTION = 16914,    /* XMXEILF                                           */
    XM_INVALID_MAGIC = 16915,       /* XMXEIMA: invalid magic number                     */
    XM_ILLEGAL_LENGTH = 16917,      /* XMXEILM: illegal message size                     */
    XM_ILLEGAL_PORT = 16918,        /* XMXEIPN: illegal port number                      */
    XM_ILLEGAL_BUFFER = 16902,      /* XMXEIBP: illegal message buffer address           */
    XM_MESSAGE_SPACE_FULL = 16916,  /* XMXEMFL: message space full                       */
    XM_BAD_TRANSFER_LENGTH = 16926, /* XMXEITL: illegal transfer length for read/write   */
    XM_BAD_DISPLACEMENT = 16927,    /* XMXEIDP: illegal displacement in read/write       */
    XM_NO_PORT_OPEN = 16925,        /* XMXENDP: no port open                             */
    XM_PORT_CLOSED = 16932,         /* XMXEPCL: remote port closed while message queued  */
    XM_NOT_RUNNING = 16933,         /* XMXENRU: XMSG not running                         */
    /* XROUT / service errors, the standard form (XMXRxxx, base 16960) */
    XM_R_UNKNOWN_NAME = 16962,      /* XMXRUNN: unknown name (of server or system)       */
    XM_R_NAME_TAKEN = 16963,        /* XMXRDDF: another port already has this name       */
    XM_R_NO_NAME_SPACE = 16964,     /* XMXRNSP: no space left for names                  */
    XM_R_MISSING_PARAMETER = 16966, /* XMXRMMP: missing mandatory parameter              */
    XM_R_TOO_SHORT = 16968,         /* XMXRMTL: too short message (or message buffer)    */
    XM_R_NO_REMOTE = 16972,         /* XMXRNRO: no access to remote system               */
    XM_R_BUSY = 16990,              /* XMXRBUS: service busy - try later                 */
    XM_R_NOT_SERVICE = 16991        /* XMXRNSE: this is not a service port               */
};

/* Message types a receive gives (XMTNO ... XMTPS). */
enum xm_message_type {
    XM_TYPE_NORMAL = 1,             /* XMTNO                                             */
    XM_TYPE_ROUTED = 2,             /* XMROU: routed, via XROUT                          */
    XM_TYPE_HIGH = 3,               /* XMTHI                                             */
    XM_TYPE_RETURN = 4,             /* XMTRE: returned, abnormal condition               */
    XM_TYPE_KICK = 5,               /* XMKIK                                             */
    XM_TYPE_PSEUDO = 6              /* XMTPS                                             */
};

/* Option bits of the flags word: the NUMBER of the bit, not a mask (XFWTF = 15 means the
 * flag 2**15). */
enum xm_option_bit {
    XM_BIT_WAIT = 15,               /* XFWTF: wait if the operation is not terminated    */
    XM_BIT_WAKE = 14,               /* XFWAK: wake the task on status change             */
    XM_BIT_SECURE = 9               /* XFSEC: secure message, return if not delivered    */
};

/* XROUT services, byte 1 of a letter (XMP-B02:DEFS "XROUT - SERVICE VALUES"). */
enum xrout_service {
    XS_LETTER = 65                  /* XSLET: send a letter                              */
};

/* XROUT error codes, byte 1 of a returned letter (XRSOK ... ). */
enum xrout_error {
    XR_OK = 0,                      /* XRSOK                                             */
    XR_UNKNOWN_NAME = 2,            /* XRUNN                                             */
    XR_BUSY = 30,                   /* XRBUS                                             */
    XR_NO_REMOTE = 12               /* XRNRO                                             */
};

/* The letter parameters (XROUT standard message format, SINTRAN/XMSG/DOC/XMSG-API.md
 * section 4): an integer parameter has a positive number, a string parameter the number
 * negated, both in one byte. */
enum xrout_parameter {
    XRP_PORT_NAME = 1,              /* parameter 1 of XSLET: the port or connection name */
    XRP_SYSTEM_NAME = 2             /* parameter 2 of XSLET: the system name             */
};

enum { XROUT_HEADER_BYTES = 4 };    /* serial, service/status, length (2 bytes)          */

/* The number byte of string parameter `n`: the number negated in eight bits, so parameter 1
 * is 255 and parameter 2 is 254. Measured: the join letter of the chat arrived as
 * "123 65 0 12 | 255 10 'CHAT-LOBBY'" (CHATSV.PLNC 7340). */
#define XRP_STRING_CODE(n) ((uint8_t)(256 - (n)))

#endif
