/*
 * xmp_snx.c - the XMP routines of the COSMOS programmers library for a .snx program: each one
 * makes the same monitor calls, with the same operands in the same order, as the real ND-500
 * library XMP-500-B02, read from its code (ndchat src/docs/XMP-ROUTINE-CALLS.md, disassembled
 * from a domain linked with the real XMP-500-B02:NRF, 2026-12-05). The calls go through the
 * .snx door (planc_mon_snx.c) to sintranx, which carries them out with ndmonlib.
 *
 * In a .snx build this file takes the place of ndlibxmsg/xmp_planc.c; it holds no message
 * system of its own.
 *
 * THE FRAME: a routine is `void planc_p_NAME(uint32_t pb)`, pb the caller's frame; R =
 * the word at pb + 8; parameter i is the 4-byte cell at R + 14H + 4i (every XMP parameter is
 * 4 bytes: INTEGER, INTEGER4, XMMSGIDENTIFIER, XMUSERADDRESS). The real ND-500 routines find
 * their parameters at the same offsets from their B register (B+14H on), so a CALL block
 * operand "b.0x18" of the real code is the cell of parameter 1 here. A WRITE parameter is
 * written by the monitor call straight into its cell.
 *
 * THE PATTERN (the real code, e.g. XMPFOPN at 12E3H): W1 := function OR the caller's flags
 * (parameter 0), kept in a cell of the routine's own; CALLG 513B with that cell first and the
 * caller's cells after it; W1 (the raw status) through XMPXETS gives the result. XMPFWRI uses
 * 512B. The function numbers are DECIMAL as in XMSG-PL-VALUES-L:INCL.
 *
 * NOT WRITTEN, on purpose left undefined so that a program that calls one fails at LINK
 * time: XMPOPNM and XMPBLET (they use letter-building routines XMPBINI, XMPBAST, XMPBLENGTH and
 * one more that are not read yet), and every routine not in ndchat's table.
 */
#include "planc_mon_bind.h"
#include "planc_rt.h"

#include <stdint.h>

enum
{
    MON_XMSG = 0513, /* 513B: the ND-500 XMSG call, function in the first operand  */
    MON_XMSG_W = 0512, /* 512B: the one XMPFWRI uses (F800014AH)                   */
    ARG_BASE = 0x14,   /* B+14H: the first parameter, as in the real ND-500 code    */
    XF_DIRECT = 63,    /* a message number of 63 makes XMPROUT/XMPSEND skip XFSCM   */
    XMX_BASE = 041000, /* XMPXETS: 4200H - raw                                      */
    BIT_KEEP = 1u << 7,  /* XMPROUT/XMPSEND: only bit 7 of the flags goes to XFSCM   */
    BIT_XFROU = 1u << 10 /* XFROU=10: the message goes to XROUT                       */
};

/* Function numbers, decimal, XMSG-PL-VALUES-L:INCL lines 14-26. */
enum
{
    XFGET = 2,
    XFREL = 3,
    XFREA = 6,
    XFWRI = 7,
    XFSCM = 8,
    XFMST = 9,
    XFOPN = 10,
    XFCLS = 11,
    XFSND = 12,
    XFRCV = 13
};

/* ---- the frame and the routine's own cells -------------------------------------------- */

static uint32_t cell(uint32_t pb, unsigned i)
{
    return planc_ld4(pb + 8u) + ARG_BASE + (4u * i);
}

/* Cells of the routines' own in PLANC memory (the real routines keep them in their stack
 * frame): [0] the function word, [1..3] the parameters of an inner call (XMPROUT and XMPSEND
 * call XMPFSCM and XMPFSND with values of their own). Placed on the first use. */
static uint32_t own(unsigned i)
{
    static uint32_t base;
    if (!base)
    {
        base = planc_place(16u);
    }
    return base + (4u * i);
}

/* XMPXETS (1612H): raw 1 -> 0 (XMOK), any other raw r -> 41000B - r. */
static uint32_t xets(uint32_t raw)
{
    return raw == 1u ? 0u : (uint32_t)XMX_BASE - raw;
}

static void finish(uint32_t status)
{
    planc_w1 = status;
    planc_k = 0;
}

/* The function word into own(0), then the call with own(0) and `n` more operand addresses;
 * returns W1, the raw status. */
static uint32_t xcall(uint32_t mon, uint32_t function, uint32_t flags_at, unsigned n,
                      const uint32_t *ops)
{
    uint32_t addr[8];
    unsigned i;
    planc_st4(own(0), function | planc_ld4(flags_at));
    addr[0] = own(0);
    for (i = 0; i < n; i++)
    {
        addr[1u + i] = ops[i];
    }
    planc_mon_bind_call(mon, 1u + n, addr);
    return planc_w1;
}

/* ---- the one-to-one routines ------------------------------------------------------------ */

/* XMPFOPN(flags, port WRITE) (12E3H): 513B (10|flags, P1). */
void planc_p_XMPFOPN(uint32_t pb)
{
    uint32_t ops[1] = {cell(pb, 1)};
    finish(xets(xcall(MON_XMSG, XFOPN, cell(pb, 0), 1, ops)));
}

/* XMPFCLS(flags, port): 513B (11|flags, P1). */
void planc_p_XMPFCLS(uint32_t pb)
{
    uint32_t ops[1] = {cell(pb, 1)};
    finish(xets(xcall(MON_XMSG, XFCLS, cell(pb, 0), 1, ops)));
}

/* XMPFGET(flags, size, ident WRITE) (130DH): 513B (2|flags, P1, P2). */
void planc_p_XMPFGET(uint32_t pb)
{
    uint32_t ops[2] = {cell(pb, 1), cell(pb, 2)};
    finish(xets(xcall(MON_XMSG, XFGET, cell(pb, 0), 2, ops)));
}

/* XMPFREL(flags, ident): 513B (3|flags, P1). */
void planc_p_XMPFREL(uint32_t pb)
{
    uint32_t ops[1] = {cell(pb, 1)};
    finish(xets(xcall(MON_XMSG, XFREL, cell(pb, 0), 1, ops)));
}

/* XMPFREA and XMPFWRI(flags, P1, address, P3, P4, P5 WRITE) (1338H, 136CH): the call
 * (fn|flags, P4, @(P2 + P3), P1, P5) - the third operand is not a cell but the user's
 * address P2 plus P3, worked out first (W2 := P2; W2 + P3). */
static void rw(uint32_t pb, uint32_t mon, uint32_t function)
{
    uint32_t ops[4];
    ops[0] = cell(pb, 4);
    ops[1] = planc_ld4(cell(pb, 2)) + planc_ld4(cell(pb, 3));
    ops[2] = cell(pb, 1);
    ops[3] = cell(pb, 5);
    finish(xets(xcall(mon, function, cell(pb, 0), 4, ops)));
}

void planc_p_XMPFREA(uint32_t pb)
{
    rw(pb, MON_XMSG, XFREA);
}

void planc_p_XMPFWRI(uint32_t pb)
{
    rw(pb, MON_XMSG_W, XFWRI);
}

/* XMPFSND(flags, port, magic) (13A0H): 513B (12|flags, P2, P1). */
static uint32_t fsnd(uint32_t flags_at, uint32_t port_at, uint32_t magic_at)
{
    uint32_t ops[2] = {magic_at, port_at};
    return xets(xcall(MON_XMSG, XFSND, flags_at, 2, ops));
}

void planc_p_XMPFSND(uint32_t pb)
{
    finish(fsnd(cell(pb, 0), cell(pb, 1), cell(pb, 2)));
}

/* XMPFSCM(flags, port, ident) (1420H): 513B (8|flags, P2, P1). */
static uint32_t fscm(uint32_t flags_at, uint32_t port_at, uint32_t ident_at)
{
    uint32_t ops[2] = {ident_at, port_at};
    return xets(xcall(MON_XMSG, XFSCM, flags_at, 2, ops));
}

void planc_p_XMPFSCM(uint32_t pb)
{
    finish(fscm(cell(pb, 0), cell(pb, 1), cell(pb, 2)));
}

/* XMPFRCV(flags, port, type WRITE, P3 WRITE, ident WRITE, P5 WRITE) (13CBH):
 * 513B (13|flags, P1, P3, P4, P5, P2). Then, as the real code at 13E6H:
 *   W1 <= 0: P2 := 0, the result is XMPXETS(W1);
 *   W1 > 0:  P2 := W1; if it is 4, P5 := XMPXETS(P5); the result is 0. */
void planc_p_XMPFRCV(uint32_t pb)
{
    uint32_t ops[5] = {cell(pb, 1), cell(pb, 3), cell(pb, 4), cell(pb, 5), cell(pb, 2)};
    uint32_t raw = xcall(MON_XMSG, XFRCV, cell(pb, 0), 5, ops);
    if (planc_s4(raw) <= 0)
    {
        planc_st4(cell(pb, 2), 0u);
        finish(xets(raw));
        return;
    }
    planc_st4(cell(pb, 2), raw);
    if (raw == 4u)
    {
        planc_st4(cell(pb, 5), xets(planc_ld4(cell(pb, 5))));
    }
    finish(0u);
}

/* XMPFMST(flags, ident, P2 WRITE, magic WRITE, P4 WRITE) (A22H in XECHO's link):
 * 513B (9|flags, P1, P3, P4); W1 > 0: P2 := W1, result 0; else P2 := 0, XMPXETS(W1). */
void planc_p_XMPFMST(uint32_t pb)
{
    uint32_t ops[3] = {cell(pb, 1), cell(pb, 3), cell(pb, 4)};
    uint32_t raw = xcall(MON_XMSG, XFMST, cell(pb, 0), 3, ops);
    if (planc_s4(raw) > 0)
    {
        planc_st4(cell(pb, 2), raw);
        finish(0u);
        return;
    }
    planc_st4(cell(pb, 2), 0u);
    finish(xets(raw));
}

/* ---- routines built of the ones above ---------------------------------------------------- */

/* XMPROUT(flags, ident, port) (129AH): own flags := flags AND 2**7; if ident is not 63,
 * XMPFSCM(own flags, port, ident) and return a non-zero result; then own flags + 2**10
 * (XFROU) and XMPFSND(own flags, port, 0). */
void planc_p_XMPROUT(uint32_t pb)
{
    uint32_t r;
    planc_st4(own(1), planc_ld4(cell(pb, 0)) & BIT_KEEP);
    if (planc_ld4(cell(pb, 1)) != XF_DIRECT)
    {
        r = fscm(own(1), cell(pb, 2), cell(pb, 1));
        if (r)
        {
            finish(r);
            return;
        }
    }
    planc_st4(own(1), planc_ld4(own(1)) | BIT_XFROU);
    planc_st4(own(2), 0u);
    finish(fsnd(own(1), cell(pb, 2), own(2)));
}

/* XMPSEND(flags, ident, port, magic) (84DH in XECHO's link): if ident is not 63,
 * XMPFSCM(flags AND 2**7, port, ident) and return a non-zero result; then
 * XMPFSND(flags, port, magic). */
void planc_p_XMPSEND(uint32_t pb)
{
    uint32_t r;
    if (planc_ld4(cell(pb, 1)) != XF_DIRECT)
    {
        planc_st4(own(1), planc_ld4(cell(pb, 0)) & BIT_KEEP);
        r = fscm(own(1), cell(pb, 2), cell(pb, 1));
        if (r)
        {
            finish(r);
            return;
        }
    }
    finish(fsnd(cell(pb, 0), cell(pb, 2), cell(pb, 3)));
}
