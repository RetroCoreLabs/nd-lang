/*
 * xmp_planc.h - the XMSG routines of the COSMOS programmers library for PLANC (XMPxxxx,
 * product ND-10609), as native C routines of the host runtime. Compiled PLANC code
 * declares them with XMP-B02:IMPT and calls them; this header is for the tests.
 *
 * The signatures are those of XMP-B02:IMPT (a copy: tests/corpus/include/XMP-B02.IMPT).
 * A routine is `void planc_p_NAME(uint32_t pb)`; `pb` is the frame of the caller, the
 * parameters are in the frame the caller prepared (R + 20 on, R = B.10B of its frame;
 * four bytes for a value, twelve for BYTES: address, lowest index, highest index; a WRITE
 * parameter is read back from its place after the call), the status is the out-value
 * (planc_w1, planc_k clear).
 *
 * ONLY THESE ARE WRITTEN: the routines the chat client and server use, and a few that
 * are as small. Another routine of the 54 of XMP-B02:IMPT is left undefined on purpose,
 * so that a program that calls one fails at LINK time, loudly, and not at run time with
 * a made-up status.
 */
#ifndef XMP_PLANC_H
#define XMP_PLANC_H

#include "xmsg_client.h"

#include <stdint.h>

/** @brief XMPFOPN: open a port. @param pb the frame of the caller. */
void planc_p_XMPFOPN(uint32_t pb);
/** @brief XMPFCLS: close a port. @param pb the frame of the caller. */
void planc_p_XMPFCLS(uint32_t pb);
/** @brief XMPOPNM: open a port with a name. @param pb the frame of the caller. */
void planc_p_XMPOPNM(uint32_t pb);
/** @brief XMPOPCN: open a connection port, a name and a number of seats. @param pb the
 * frame of the caller. */
void planc_p_XMPOPCN(uint32_t pb);
/** @brief XMPINFC: give a seat back. @param pb the frame of the caller. */
void planc_p_XMPINFC(uint32_t pb);
/** @brief XMPFGET: get a message buffer. @param pb the frame of the caller. */
void planc_p_XMPFGET(uint32_t pb);
/** @brief XMPFREL: release a message buffer. @param pb the frame of the caller. */
void planc_p_XMPFREL(uint32_t pb);
/** @brief XMPFWRI: write into the current message. @param pb the frame of the caller. */
void planc_p_XMPFWRI(uint32_t pb);
/** @brief XMPFREA: read from the current message. @param pb the frame of the caller. */
void planc_p_XMPFREA(uint32_t pb);
/** @brief XMPFRCV: receive a message. @param pb the frame of the caller. */
void planc_p_XMPFRCV(uint32_t pb);
/** @brief XMPFMST: status of a message. @param pb the frame of the caller. */
void planc_p_XMPFMST(uint32_t pb);
/** @brief XMPFSND: send the current message. @param pb the frame of the caller. */
void planc_p_XMPFSND(uint32_t pb);
/** @brief XMPSEND: send a named message. @param pb the frame of the caller. */
void planc_p_XMPSEND(uint32_t pb);
/** @brief XMPROUT: send a message to XROUT. @param pb the frame of the caller. */
void planc_p_XMPROUT(uint32_t pb);
/** @brief XMPFP2M: port number to magic number. @param pb the frame of the caller. */
void planc_p_XMPFP2M(uint32_t pb);
/** @brief XMPFM2P: magic number to port number and system. @param pb the frame of the
 * caller. */
void planc_p_XMPFM2P(uint32_t pb);
/** @brief XMPBLET: format a letter header for XROUT. @param pb the frame of the caller. */
void planc_p_XMPBLET(uint32_t pb);

/**
 * @brief For the tests: use this connection in place of the one made from the
 * environment (PLANC_XMSG_PORT). The message buffers are cleared either way.
 * @param client the connection; NULL forgets it.
 */
void xmp_use_client(xcl *client);

/**
 * @brief How many message buffers a program holds now.
 * @return the number of buffers in use.
 */
uint32_t xmp_buffers_in_use(void);

#endif
