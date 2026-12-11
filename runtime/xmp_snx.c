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
 * time: every routine not in ndchat's table.
 */
#include "planc_mon_bind.h"
#include "planc_rt.h"

#include <stdint.h>

/* -1, from the short constant 3FH in the real XMP-500-B02 code. A :S constant is six bits and
 * is sign extended to a word (ND-05.009.4 Table 13, SX), so 3FH is -1, not 63.
 *   XMP_FAIL: what XMPBINI, the type routine, XMPBAST and XMPBAIN give on a failure
 *             (W1 := 3FH:S at 6EBFH, 6EC7H, 6EFAH, 6F26H, 6FABH ... in CHATSV's link).
 *   XF_DIRECT: the message number that makes XMPROUT/XMPSEND skip XFSCM (W COMP2 B.18H,3FH:S
 *             at 6B43H and 6B7EH); XMPOPCN passes it with W MOVE 3FH:S (68F1H, 69B7H). */
#define XMP_FAIL 0xFFFFFFFFu
#define XF_DIRECT 0xFFFFFFFFu

enum
{
    MON_XMSG = 0513, /* 513B: the ND-500 XMSG call, function in the first operand  */
    MON_XMSG_W = 0512, /* 512B: the one XMPFWRI uses (F800014AH)                   */
    ARG_BASE = 0x14,   /* B+14H: the first parameter, as in the real ND-500 code    */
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
    XFRCV = 13,
    XFM2P = 22, /* ndmonlib's handler names T 26B (22) XFM2P: magic number in, port out */
    XFP2M = 23 /* ndmonlib's handler names T 27B (23) XFP2M: port in, magic number out */
};

/* ---- the frame and the routine's own cells -------------------------------------------- */

static uint32_t cell(uint32_t pb, unsigned i)
{
    return planc_ld4(pb + 8u) + ARG_BASE + (4u * i);
}

/* Cells of the routines' own in PLANC memory (the real routines keep them in their stack
 * frame): [0] the function word; [1..3] values XMPROUT and XMPSEND pass to XMPFSCM and
 * XMPFSND; [4..14] XMPOPNM's (OPN_*). Then XMPOPNM's 38-byte letter. Placed on the first use. */
enum
{
    OWN_CELLS = 16,
    OPN_FLAGS = 4, /* b.7CH: the caller's flags AND 2**7 (2**15 added before XMPFRCV) */
    OPN_PORT = 5,  /* b.34H: the port XMPFOPN opened                                 */
    OPN_OFF = 6,   /* b.78H: the letter's length so far                              */
    OPN_IDENT = 7, /* b.48H: the message                                             */
    OPN_ZERO = 8,  /* a cell holding 0 (the real code writes 0 into the inner frame) */
    OPN_LEN = 9,   /* a cell holding 2, the bytes XMPFREA reads of the answer        */
    OPN_CURRENT = 10, /* a cell holding -1: XFREL of -1 releases the current message       */
    OPN_TYPE = 11, /* b.30H: XMPFRCV's message type                                  */
    OPN_X1 = 12,   /* b.44H: an XMPFRCV output                                       */
    OPN_X2 = 13,   /* b.40H: an XMPFRCV output                                       */
    OPN_X3 = 14,   /* b.38H / b.3CH: XMPFWRI's and XMPFREA's last output             */
    OPN_LETTER_SIZE = 38, /* 26H: XMPOPNM's XMPBINI size; the letter is bytes 0..37 (25H) */
    OPC_LETTER_SIZE = 46  /* 2EH: XMPOPCN's XMPBINI size; the letter is bytes 0..45 (2DH) */
};

static uint32_t own(unsigned i)
{
    static uint32_t base;
    if (!base)
    {
        base = planc_place(4u * OWN_CELLS + OPC_LETTER_SIZE + 2u);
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

/* XMPFP2M(flags, port, magic WRITE) (6DB1H in CHATSV's link with the real XMP-500-B02):
 * 513B (23|flags, P1, P2); the result is XMPXETS(W1). */
void planc_p_XMPFP2M(uint32_t pb)
{
    uint32_t ops[2] = {cell(pb, 1), cell(pb, 2)};
    finish(xets(xcall(MON_XMSG, XFP2M, cell(pb, 0), 2, ops)));
}

/* XMPFM2P(flags, P1, P2, P3, P4, port WRITE) (6DDCH in CHATSV's link with the real
 * XMP-500-B02): 513B (22|flags, P1, P2, P3, P4); W1 > 0: P5 := W1, result 0; else the result
 * is XMPXETS(W1) and P5 is not written (unlike XMPFMST, which writes 0). ndmonlib's handler
 * names T 26B (22) XFM2P: magic number in, port out. */
void planc_p_XMPFM2P(uint32_t pb)
{
    uint32_t ops[4] = {cell(pb, 1), cell(pb, 2), cell(pb, 3), cell(pb, 4)};
    uint32_t raw = xcall(MON_XMSG, XFM2P, cell(pb, 0), 4, ops);
    if (planc_s4(raw) > 0)
    {
        planc_st4(cell(pb, 5), raw);
        finish(0u);
        return;
    }
    finish(xets(raw));
}

/* ---- routines built of the ones above ---------------------------------------------------- */

/* XMPROUT(flags, ident, port) (129AH): own flags := flags AND 2**7; if ident is not -1,
 * XMPFSCM(own flags, port, ident) and return a non-zero result; then own flags + 2**10
 * (XFROU) and XMPFSND(own flags, port, 0). */
static uint32_t rout(uint32_t flags_at, uint32_t ident_at, uint32_t port_at)
{
    uint32_t r;
    planc_st4(own(1), planc_ld4(flags_at) & BIT_KEEP);
    if (planc_ld4(ident_at) != XF_DIRECT)
    {
        r = fscm(own(1), port_at, ident_at);
        if (r)
        {
            return r;
        }
    }
    planc_st4(own(1), planc_ld4(own(1)) | BIT_XFROU);
    planc_st4(own(2), 0u);
    return fsnd(own(1), port_at, own(2));
}

void planc_p_XMPROUT(uint32_t pb)
{
    finish(rout(cell(pb, 0), cell(pb, 1), cell(pb, 2)));
}

/* XMPSEND(flags, ident, port, magic) (84DH in XECHO's link): if ident is not -1,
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

/* ---- building a letter: XMPBINI, XMPBAST, XMPBLENGTH and the type routine ---------------- */
/* A BYTES parameter is three words: the address of element 0, the lowest index, the highest
 * index (the real routines take the same 12 bytes, moved with BMOVE ... 0CH). */

/* XMPBLENGTH (BEAH): highest - lowest + 1. */
static int32_t blength(uint32_t low, uint32_t high)
{
    return planc_s4(high) - planc_s4(low) + 1;
}

static int32_t s2(uint32_t a)
{
    return (int32_t)(int16_t)planc_ld2(a);
}

/* XMPBINI(buffer, size, offset WRITE) (A86H): an odd lowest index or a size below 4 gives -1;
 * else halfword 0 of the letter := size, halfword 1 := 0, offset := 4, result 0. */
static uint32_t bini(uint32_t addr0, uint32_t low, uint32_t size, uint32_t off_at)
{
    uint32_t a;
    if (low & 1u)
    {
        return XMP_FAIL;
    }
    if (planc_s4(size) < 4)
    {
        return XMP_FAIL;
    }
    a = addr0 + low;
    planc_st2(a, size);
    planc_st2(a + 2u, 0u);
    planc_st4(off_at, 4u);
    return 0u;
}

/* The routine right after XMPBINI in its module (AC1H; no entry name in the link log):
 * (buffer, b1, b0): an odd lowest index gives -1; else byte 1 := b1, byte 0 := b0, result 0.
 * It overwrites halfword 0, the size XMPBINI wrote, with the letter's two type bytes
 * ("{A" = 7BH 41H in the real CHAT-MON's letter, the sintranx MON-LOG). */
static uint32_t btype(uint32_t addr0, uint32_t low, uint32_t b1, uint32_t b0)
{
    uint32_t a;
    if (low & 1u)
    {
        return XMP_FAIL;
    }
    a = addr0 + low;
    planc_st1(a + 1u, b1);
    planc_st1(a, b0);
    return 0u;
}

/* XMPBAST(buffer, offset, string, code) (AEDH): adds one string field.
 *   n = the string's length; even = (n + 1) / 2 * 2; used = halfword 1, size = halfword 0
 *   (both signed); used + even + 6 > size gives -1; offset not equal to used + 4 gives -1;
 *   at the letter + offset: byte -code, byte n, the n bytes; halfword 1 := used + even + 2;
 *   offset := offset + even + 2; result 0. */
static uint32_t bast(uint32_t addr0, uint32_t low, uint32_t off_at, uint32_t saddr0,
                     uint32_t slow, uint32_t shigh, uint32_t code)
{
    uint32_t base;
    int32_t n;
    int32_t even;
    int32_t used;
    int32_t size;
    uint32_t p;
    int32_t i;
    if (low & 1u)
    {
        return XMP_FAIL;
    }
    base = addr0 + low;
    n = blength(slow, shigh);
    even = (n + 1) / 2 * 2;
    used = s2(base + 2u);
    size = s2(base);
    if (used + even + 6 > size)
    {
        return XMP_FAIL;
    }
    if (planc_s4(planc_ld4(off_at)) != (int32_t)(int16_t)(used + 4))
    {
        return XMP_FAIL;
    }
    p = base + planc_ld4(off_at);
    planc_st1(p, (uint32_t)(-(int32_t)code));
    planc_st1(p + 1u, (uint32_t)n);
    for (i = 0; i < n; i++)
    {
        planc_st1(p + 2u + (uint32_t)i, planc_ld1(saddr0 + slow + (uint32_t)i));
    }
    planc_st2(base + 2u, (uint32_t)(used + even + 2));
    planc_st4(off_at, planc_ld4(off_at) + (uint32_t)(even + 2));
    return 0u;
}

/* XMPBAIN(buffer, offset, value INTEGER2, code) (6F13H in CHATSV's link): adds one 2-byte
 * integer field. Each failure gives -1: the real code loads the short literal 3FH, which is
 * signed six bits (ND-500 short constants run -32..31; the real compiler writes 2DH and up
 * in the long form, and the XECHO MON-LOG read the same 3FH as -1 in XMPOPNM's XMPFREL).
 *   An odd lowest index gives -1; used = halfword 1, size = halfword 0 (both signed);
 *   used + 8 > size gives -1; offset not equal to used + 4 (halfword sum) gives -1;
 *   at the letter + offset: byte code (not negated, unlike XMPBAST), byte 2, the halfword
 *   value; halfword 1 := used + 4; offset := offset + 4; result 0. */
static uint32_t bain(uint32_t addr0, uint32_t low, uint32_t off_at, uint32_t value,
                     uint32_t code)
{
    uint32_t base;
    int32_t used;
    int32_t size;
    uint32_t p;
    if (low & 1u)
    {
        return XMP_FAIL;
    }
    base = addr0 + low;
    used = s2(base + 2u);
    size = s2(base);
    if (used + 8 > size)
    {
        return XMP_FAIL;
    }
    if (planc_s4(planc_ld4(off_at)) != (int32_t)(int16_t)(used + 4))
    {
        return XMP_FAIL;
    }
    p = base + planc_ld4(off_at);
    planc_st1(p, code);
    planc_st1(p + 1u, 2u);
    planc_st2(p + 2u, value);
    planc_st2(base + 2u, (uint32_t)(used + 4));
    planc_st4(off_at, planc_ld4(off_at) + 4u);
    return 0u;
}

/* XMPBLET(letter BYTES, size, offset WRITE, type, system BYTES, name BYTES) (88CH in XPING's
 * link): XMPBINI(letter, size, offset); XMPBAST(letter, offset, name, 1); if the system's
 * length is above 0, XMPBAST(letter, offset, system, 2); then the type routine with 'A' (41H)
 * as byte 1 and the type as byte 0. Each step's non-zero result is returned at once. */
void planc_p_XMPBLET(uint32_t pb)
{
    uint32_t a0 = planc_ld4(cell(pb, 0));
    uint32_t lo = planc_ld4(cell(pb, 1));
    uint32_t r = bini(a0, lo, planc_ld4(cell(pb, 3)), cell(pb, 4));
    if (!r)
    {
        r = bast(a0, lo, cell(pb, 4), planc_ld4(cell(pb, 9)), planc_ld4(cell(pb, 10)),
                 planc_ld4(cell(pb, 11)), 1u);
    }
    if (!r && blength(planc_ld4(cell(pb, 7)), planc_ld4(cell(pb, 8))) > 0)
    {
        r = bast(a0, lo, cell(pb, 4), planc_ld4(cell(pb, 6)), planc_ld4(cell(pb, 7)),
                 planc_ld4(cell(pb, 8)), 2u);
    }
    if (!r)
    {
        r = btype(a0, lo, 0x41u, planc_ld4(cell(pb, 5)));
    }
    finish(r);
}

/* ---- XMPOPNM ------------------------------------------------------------------------------ */

/* XMPXRTS (BD0H): the answer's status byte b: 0 -> 0, else b + 4240H. */
static uint32_t xrts(uint32_t b)
{
    return (b & 0xFFu) ? (b & 0xFFu) + 0x4240u : 0u;
}

/* The XMPFCLS and XMPFREL the real XMPOPNM makes on a failure after the port is open. */
static void opn_close(void)
{
    uint32_t ops[1] = {own(OPN_PORT)};
    (void)xets(xcall(MON_XMSG, XFCLS, own(OPN_FLAGS), 1, ops));
}

static void opn_release(void)
{
    uint32_t ops[1] = {own(OPN_IDENT)};
    (void)xets(xcall(MON_XMSG, XFREL, own(OPN_FLAGS), 1, ops));
}

/* XMPOPNM(flags, name BYTES, port WRITE) (57DH in XECHO's link), step by step as the code:
 *   own flags := flags AND 2**7; XMPFOPN(own flags, port); a non-zero result is returned.
 *   The letter (38 bytes of its own): XMPBINI(letter 0..37, 38, length); XMPBAST(letter,
 *   length, name, 1); the type routine with 'B' as byte 1, 'S' as byte 0.
 *   XMPFGET(own flags, length, message); XMPFWRI(own flags, 0, the letter, 0, length, out);
 *   XMPROUT(own flags, -1, port) - -1: no XFSCM, the message XMPFGET made is the current one.
 *   own flags + 2**15; XMPFRCV(own flags, port, type, x, message, x); XMPFREA(own flags, 0,
 *   the letter, 0, 2, out); XMPFREL(own flags, -1) - measured: the real XMP-500-B02 reads -1
 *   from that cell (XECHO.DOM MON-LOG, sintranx 37b8803, 2026-12-05); -1 = the current message.
 *   On a failure of any step after XMPFOPN: XMPFCLS(own flags, port) (and XMPFREL of the
 *   message after XMPFWRI, XMPROUT, XMPFRCV and XMPFREA), and that step's result.
 *   The answer: a type other than 2, or byte 0 other than 'S' (53H): XMPFCLS and the result
 *   of the last step (XMPFREL, so 0). Else byte 1 not 0: XMPFCLS; the result is
 *   XMPXRTS(byte 1). The caller's port is the port XMPFOPN opened. */
/* The first steps of XMPOPNM and XMPOPCN (the same code in both): own flags := flags AND
 * 2**7; XMPFOPN(own flags, port); the caller's port parameter `port_param` := the port
 * (written before the result is tested). Returns XMPFOPN's result. */
static uint32_t opn_start(uint32_t pb, unsigned port_param)
{
    uint32_t r;
    uint32_t ops[1];

    planc_st4(own(OPN_FLAGS), planc_ld4(cell(pb, 0)) & BIT_KEEP);
    planc_st4(own(OPN_ZERO), 0u);
    planc_st4(own(OPN_LEN), 2u);
    planc_st4(own(OPN_CURRENT), 0xFFFFFFFFu); /* -1, as the real XMP-500-B02 reads it */

    ops[0] = own(OPN_PORT);
    r = xets(xcall(MON_XMSG, XFOPN, own(OPN_FLAGS), 1, ops));
    planc_st4(cell(pb, port_param), planc_ld4(own(OPN_PORT)));
    return r;
}

static void opn_exchange(uint32_t letter, uint32_t r);

void planc_p_XMPOPNM(uint32_t pb)
{
    uint32_t letter = own(OWN_CELLS);
    uint32_t r = opn_start(pb, 4u);
    if (r)
    {
        finish(r);
        return;
    }

    r = bini(letter, 0u, OPN_LETTER_SIZE, own(OPN_OFF));
    if (!r)
    {
        r = bast(letter, 0u, own(OPN_OFF), planc_ld4(cell(pb, 1)), planc_ld4(cell(pb, 2)),
                 planc_ld4(cell(pb, 3)), 1u);
    }
    if (!r)
    {
        r = btype(letter, 0u, 0x42u, 0x53u);
    }
    opn_exchange(letter, r);
}

/* XMPOPCN(flags, name BYTES, unique, seats, port WRITE) (6730H in CHATSV's link with the real
 * XMP-500-B02), step by step as the code. The same as XMPOPNM but for the letter:
 *   XMPFOPN as XMPOPNM, into parameter 6 (the port).
 *   The letter (46 bytes of its own): XMPBINI(letter 0..45, 46, length); XMPBAST(letter,
 *   length, name, 1); XMPBAIN(letter, length, seats as a halfword (W HCONV), 2); if unique
 *   is not 0, XMPBAIN(letter, length, 1, 3); the type routine with 'P' (50H) as byte 1, 'S'
 *   (53H) as byte 0. A failure of any of these: XMPFCLS(own flags, port), that result.
 *   Then XMPFGET, XMPFWRI, XMPROUT(own flags, -1, port), XMPFRCV, XMPFREA, XMPFREL(-1) and
 *   the answer exactly as XMPOPNM (the code from 6807H on is XMPOPNM's with other frame
 *   offsets). */
void planc_p_XMPOPCN(uint32_t pb)
{
    uint32_t letter = own(OWN_CELLS);
    int32_t seats;
    uint32_t r = opn_start(pb, 6u);
    if (r)
    {
        finish(r);
        return;
    }

    r = bini(letter, 0u, OPC_LETTER_SIZE, own(OPN_OFF));
    if (!r)
    {
        r = bast(letter, 0u, own(OPN_OFF), planc_ld4(cell(pb, 1)), planc_ld4(cell(pb, 2)),
                 planc_ld4(cell(pb, 3)), 1u);
    }
    if (!r)
    {
        /* W HCONV of a word outside the halfword range sets overflow on the ND-500; what the
         * real routine then does is not read here, so it stops by name instead of guessing. */
        seats = planc_s4(planc_ld4(cell(pb, 5)));
        if (seats < -32768 || seats > 32767)
        {
            planc_stop("XMPOPCN: seats do not fit in a halfword (W HCONV overflow, not built)");
        }
        r = bain(letter, 0u, own(OPN_OFF), (uint32_t)seats & 0xFFFFu, 2u);
    }
    if (!r && planc_ld4(cell(pb, 4)))
    {
        r = bain(letter, 0u, own(OPN_OFF), 1u, 3u);
    }
    if (!r)
    {
        r = btype(letter, 0u, 0x50u, 0x53u);
    }
    opn_exchange(letter, r);
}

/* XMPINFC(flags, port, value, type) (6A2FH in CHATSV's link with the real XMP-500-B02), step
 * by step as the code:
 *   own flags := flags AND 2**7. The letter (8 bytes of its own): XMPBINI(letter 0..7, 8,
 *   length); XMPBAIN(letter, length, value as a halfword (W HCONV), 1); the type routine with
 *   'Q' (51H) as byte 1 and the type as byte 0. A failure of any of these: that result, with
 *   nothing to undo (no port is opened here).
 *   XMPFGET(own flags, length, message); a failure: its result.
 *   XMPFWRI(own flags, 0, the letter, 0, length, out); a failure: XMPFREL(own flags, message)
 *   and the XMPFWRI result.
 *   XMPROUT(own flags, message, port); a failure: XMPFREL(own flags, message) and the
 *   XMPROUT result. Else 0. */
void planc_p_XMPINFC(uint32_t pb)
{
    uint32_t letter = own(OWN_CELLS);
    int32_t value;
    uint32_t r;
    uint32_t ops[4];

    planc_st4(own(OPN_FLAGS), planc_ld4(cell(pb, 0)) & BIT_KEEP);
    planc_st4(own(OPN_ZERO), 0u);
    r = bini(letter, 0u, 8u, own(OPN_OFF));
    if (!r)
    {
        /* W HCONV overflow: as in XMPOPCN, stopped by name instead of guessed. */
        value = planc_s4(planc_ld4(cell(pb, 2)));
        if (value < -32768 || value > 32767)
        {
            planc_stop("XMPINFC: value does not fit in a halfword (W HCONV overflow, not built)");
        }
        r = bain(letter, 0u, own(OPN_OFF), (uint32_t)value & 0xFFFFu, 1u);
    }
    if (!r)
    {
        r = btype(letter, 0u, 0x51u, planc_ld4(cell(pb, 3)));
    }
    if (!r)
    {
        ops[0] = own(OPN_OFF);
        ops[1] = own(OPN_IDENT);
        r = xets(xcall(MON_XMSG, XFGET, own(OPN_FLAGS), 2, ops));
    }
    if (r)
    {
        finish(r);
        return;
    }

    /* XMPFWRI(own flags, 0, letter, 0, length, out): (7|flags, P4, @(P2+P3), P1, P5) */
    ops[0] = own(OPN_OFF);
    ops[1] = letter;
    ops[2] = own(OPN_ZERO);
    ops[3] = own(OPN_X3);
    r = xets(xcall(MON_XMSG_W, XFWRI, own(OPN_FLAGS), 4, ops));
    if (!r)
    {
        r = rout(own(OPN_FLAGS), own(OPN_IDENT), cell(pb, 1));
    }
    if (r)
    {
        opn_release();
    }
    finish(r);
}

/* The rest of XMPOPNM and XMPOPCN, from XMPFGET on; `r` is the result of building the
 * letter, which closes the port when it is not 0. */
static void opn_exchange(uint32_t letter, uint32_t r)
{
    uint32_t raw;
    uint32_t ops[5];

    if (!r)
    {
        ops[0] = own(OPN_OFF);
        ops[1] = own(OPN_IDENT);
        r = xets(xcall(MON_XMSG, XFGET, own(OPN_FLAGS), 2, ops));
    }
    if (r)
    {
        opn_close();
        finish(r);
        return;
    }

    /* XMPFWRI(own flags, 0, letter, 0, length, out): (7|flags, P4, @(P2+P3), P1, P5) */
    ops[0] = own(OPN_OFF);
    ops[1] = letter;
    ops[2] = own(OPN_ZERO);
    ops[3] = own(OPN_X3);
    r = xets(xcall(MON_XMSG_W, XFWRI, own(OPN_FLAGS), 4, ops));
    if (!r)
    {
        /* XMPROUT(own flags, -1, port): -1 skips XFSCM; XFSND(flags AND 2**7 + XFROU, port, 0) */
        planc_st4(own(1), (planc_ld4(own(OPN_FLAGS)) & BIT_KEEP) | BIT_XFROU);
        r = fsnd(own(1), own(OPN_PORT), own(OPN_ZERO));
    }
    if (!r)
    {
        planc_st4(own(OPN_FLAGS), planc_ld4(own(OPN_FLAGS)) | (1u << 15));
        /* XMPFRCV(own flags, port, type, x, message, x): (13|flags, P1, P3, P4, P5, P2) */
        ops[0] = own(OPN_PORT);
        ops[1] = own(OPN_X1);
        ops[2] = own(OPN_IDENT);
        ops[3] = own(OPN_X2);
        ops[4] = own(OPN_TYPE);
        raw = xcall(MON_XMSG, XFRCV, own(OPN_FLAGS), 5, ops);
        if (planc_s4(raw) <= 0)
        {
            planc_st4(own(OPN_TYPE), 0u);
            r = xets(raw);
        }
        else
        {
            planc_st4(own(OPN_TYPE), raw);
            if (raw == 4u)
            {
                planc_st4(own(OPN_X2), xets(planc_ld4(own(OPN_X2))));
            }
        }
    }
    if (!r)
    {
        /* XMPFREA(own flags, 0, letter, 0, 2, out) */
        ops[0] = own(OPN_LEN);
        ops[1] = letter;
        ops[2] = own(OPN_ZERO);
        ops[3] = own(OPN_X3);
        r = xets(xcall(MON_XMSG, XFREA, own(OPN_FLAGS), 4, ops));
    }
    if (r)
    {
        opn_close();
        opn_release();
        finish(r);
        return;
    }

    ops[0] = own(OPN_CURRENT);
    r = xets(xcall(MON_XMSG, XFREL, own(OPN_FLAGS), 1, ops));
    if (r)
    {
        opn_close();
        finish(r);
        return;
    }

    if (planc_ld4(own(OPN_TYPE)) != 2u || planc_ld1(letter) != 0x53u)
    {
        opn_close();
        finish(r);
        return;
    }
    if (planc_ld1(letter + 1u))
    {
        opn_close();
    }
    finish(xrts(planc_ld1(letter + 1u)));
}
