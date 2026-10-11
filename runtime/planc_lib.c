/*
 * planc_lib.c - the other routines of the ND-500 PLANC library the compiler calls:
 * #DEMAND, #NEW, #DISPOSE, #APPD, #REMV, #FATA, and #MON_P of the monitor call library.
 *
 * As in planc_io.c the algorithms are those of the real PLANC-LIB-F00, read from its
 * machine code in the domains of the probes BE18, BE19 and GEN19
 * (docs/host/measurements.md section 5, "HM 5"). "LIB name" names the real routine.
 */
#include "planc_rt.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static time_t started;

void planc_clock_start(void) { started = time(NULL); }

/* Monitor call 0, ExitFromProgram: "Terminates the program. Returns to SINTRAN III"
 * (SINTRAN III Monitor Calls). The main program ends with it (CALL 37'0B,0B, CP 2.1). */
void planc_leave(void)
{
    planc_terminal_flush();
    exit(0);
}

/*
 * #DEMAND - NEW type: W1 bytes from the stack. LIB #DEMAND is entered with ENTD, so it
 * has no frame: B is still the frame of the routine that called it.
 *      CLRK; W1 := size + B.10B; if W1 >= TOS (with sign): SETK and back
 *      else B.10B gets the new value and W1 the old one: the address of the storage
 * The storage is the room between the frame and the next frame; nothing is cleared and
 * the size is not rounded. No room: the error exit, W1 = the SP that was asked for.
 */
void planc_demand(uint32_t b)
{
    uint32_t old = planc_ld4(b + 8u), want = planc_w1 + old;
    planc_k = 0;
    if (planc_s4(want) >= planc_s4(planc_tos)) {
        planc_w1 = want;
        planc_k = 1;
        return;
    }
    planc_st4(b + 8u, want);
    planc_w1 = old;
}

/* The heap #NEW keeps inside the array it is given (LIB #NEW, #DISPOSE):
 *      base + 0        the next address that was never handed out
 *      base + 4        the limit: the address of the last element of the array
 *      base + 10B on   16 lists of blocks that were given back, one for each value of
 *                      "size AND 17B"
 *      base + 110B     the first block
 * A block: the address of the heap (while in use) or the next free block of its list;
 * the size in bytes as it was asked for; then the storage itself. */
#define HEAP_FIRST 0x48u

/*
 * #NEW - NEW type IN array: W1 = the size in bytes, the descriptor of the array (of
 * words) is the parameter. LIB #NEW.
 *      a heap that was never used (its first word is 0) is set up first
 *      a block of exactly this size from the free list for it is used again
 *      else the storage is taken at the next unused address
 *      the storage is cleared, a word at a time; W1 = its address
 * No room, or a heap that is not in order: the error exit with W1 = 0.
 */
void planc_new(uint32_t pb)
{
    uint32_t r = planc_ld4(pb + 8u), size = planc_w1;
    uint32_t base = planc_ld4(r + 20u) + 4u * planc_ld4(r + 24u);
    uint32_t limit = planc_ld4(r + 20u) + 4u * planc_ld4(r + 28u);
    uint32_t words = (size + 3u) / 4u, head = base + 8u + 4u * (size & 15u);
    uint32_t top, cell, p, i;

    if (planc_ld4(base) == 0u) {
        planc_st4(base, base + HEAP_FIRST);
        planc_st4(base + 4u, limit);
        for (i = 0; i < 16u; i++)
            planc_st4(base + 8u + 4u * i, 0u);
    }
    top = planc_ld4(base);
    limit = planc_ld4(base + 4u);
    if (top < base + HEAP_FIRST || top > limit) {
        planc_w1 = 0u;
        planc_k = 1;                    /* RETK */
        return;
    }
    /* a block of this size that was given back: taken out of its list, as #REMV does */
    for (cell = head, p = planc_ld4(cell); p != 0u; cell = p, p = planc_ld4(cell))
        if (planc_ld4(p + 4u) == size)
            break;
    if (p != 0u) {
        planc_st4(cell, planc_ld4(p));
    } else {
        uint32_t next;
        p = top;
        next = p + 8u + 4u * words;
        if (next < top || next > limit) {
            planc_w1 = 0u;
            planc_k = 1;                /* RETK */
            return;
        }
        planc_st4(base, next);
    }
    planc_st4(p + 4u, size);
    planc_st4(p, base);
    for (i = 0; i < words; i++)
        planc_st4(p + 8u + 4u * i, 0u);
    planc_w1 = p + 8u;
    planc_k = 0;                        /* RET */
}

/*
 * #DISPOSE - W1 = the pointer. LIB #DISPOSE: the block goes to the front of the free
 * list for its size. A pointer that does not lie in the heap its block names is left
 * alone without any sign. There is no error exit.
 */
void planc_dispose(uint32_t pb)
{
    uint32_t ptr = planc_w1, p = ptr - 8u, base = planc_ld4(p), head;
    (void)pb;
    planc_k = 0;                        /* every way out is RET */
    if (ptr < base + HEAP_FIRST || ptr > planc_ld4(base + 4u))
        return;
    head = base + 8u + 4u * (planc_ld4(p + 4u) & 15u);
    planc_st4(p, planc_ld4(head));
    planc_st4(head, p);
}

/*
 * #APPD - record APPEND head:link. W1 = the record, W2 = the address of the head of
 * the list, W3 = the offset of the link in a record. LIB #APPD (ENTD: no frame, and the
 * flag K is left as it is - the compiler's code clears it before the call).
 *      nothing for a NIL record
 *      the list is walked to its end; the record is stored into the last link
 *      A RECORD THAT IS ALREADY IN THE LIST ENDS THE PROGRAM: monitor call 0.
 * The link of the record itself is not cleared. W2 is left as record + offset.
 */
void planc_appd(uint32_t b)
{
    uint32_t rec = planc_w1, cell = planc_w2, off = planc_w3, n;
    (void)b;
    if (rec == 0u)
        return;
    while ((n = planc_ld4(cell)) != 0u) {
        if (n == rec)
            planc_leave();
        cell = n + off;
    }
    planc_st4(cell, rec);
    planc_w2 = rec + off;
}

/*
 * #REMV - record REMOVE head:link. LIB #REMV (ENTD, K left as it is).
 *      the list is walked until the link that holds the record is found
 *      A RECORD THAT IS NOT IN THE LIST ENDS THE PROGRAM: monitor call 0 - the real
 *      routine has "CALL 37'0B,0B" there, not an error exit (HM 5; the trace of probe
 *      BE19 ends in that instruction).
 *      the record is taken out and its own link is cleared
 * A NIL record is not looked for as such: it is "found" at the end of the list, and the
 * routine then reads and clears the word at address 0 + offset. On the host that is a
 * word of the 256 unused bytes at the start of the address space (HM 4).
 */
void planc_remv(uint32_t b)
{
    uint32_t rec = planc_w1, cell = planc_w2, off = planc_w3, n, next;
    (void)b;
    for (;;) {
        n = planc_ld4(cell);
        if (n == rec)
            break;
        if (n == 0u)
            planc_leave();
        cell = n + off;
    }
    next = planc_ld4(rec + off);
    planc_st4(rec + off, 0u);
    planc_st4(cell, next);
}

/*
 * #FATA - an ASSERT that did not hold and has no handler. LIB #FATA writes the text
 * "ASSERT VIOLATION AT " and the return address of its caller as 11 octal digits, then
 * ends the program with monitor call 0.
 * NOT THE SAME ON THE HOST: there is no ND-500 code address to print. The text is
 * written as the real routine writes it; in place of the address stands "(HOST)".
 * BUGS.md H2.
 */
void planc_fata(uint32_t pb)
{
    static const char text[] = "ASSERT VIOLATION AT (HOST)";
    size_t i;
    (void)pb;
    for (i = 0; text[i]; i++)
        planc_outbt(1u, (uint8_t)text[i]);
    planc_leave();
}

/*
 * #MON_P - MONITOR_CALL(number, parameters). The CALL has the number first and every
 * parameter as an address (probe BE29); the entry point finds the count in N and the
 * addresses from B.24B on (ND5 "ENTS").
 *
 * The real routine is in the SINTRAN III Monitor Call Package (ND-210913), not in
 * PLANC-LIB, and its code was not read. What each call does is taken from the manual
 * "SINTRAN III Monitor Calls":
 *      0B   ExitFromProgram   the program ends
 *      2B   OutByte           (device, byte): one byte to a device; both are words
 *      11B  GetBasicTime      (time): the time since the system started, in units of
 *                             1/50 second. The host counts from the start of the program.
 * Every other number stops the program with a message that names it: no call is ever
 * answered with a made-up result. BUGS.md H1 has 32B (OutMessage).
 */
void planc_mon_p(uint32_t pb)
{
    uint32_t r = planc_ld4(pb + 8u), n = planc_ld4(r + 16u);
    uint32_t number = planc_ld4(planc_ld4(r + 20u));
    char text[120];

    switch (number) {
    case 0:
        planc_leave();
        break;
    case 2:
        if (n != 3u)
            break;
        planc_outbt(planc_ld4(planc_ld4(r + 24u)), planc_ld4(planc_ld4(r + 28u)));
        planc_k = 0;
        return;
    case 9:                             /* 11B */
        if (n != 2u)
            break;
        planc_st4(planc_ld4(r + 24u), (uint32_t)(difftime(time(NULL), started) * 50.0));
        planc_k = 0;
        return;
    default:
        snprintf(text, sizeof text, "monitor call %loB is not in the host runtime",
                 (unsigned long)number);
        planc_stop(text);
    }
    snprintf(text, sizeof text, "monitor call %loB with %lu parameter(s): not what the "
             "host runtime knows for this call", (unsigned long)number, (unsigned long)(n - 1u));
    planc_stop(text);
}
