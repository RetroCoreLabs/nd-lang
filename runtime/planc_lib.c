/*
 * planc_lib.c - the other routines of the ND-500 PLANC library the compiler calls:
 * #DEMAND, #NEW, #DISPOSE, #APPD, #REMV, #FATA, and #MON_P of the monitor call library.
 *
 * As in planc_io.c the algorithms are those of the real PLANC-LIB-F00, read from its
 * machine code in the domains of the probes BE18, BE19 and GEN19
 * (docs/host/measurements.md section 5, "HM 5"). "LIB name" names the real routine.
 */
#include "planc_rt.h"
#include "planc_mon_ndmon.h"

/* planc_start (planc_core.c) calls this once, before any code of the program runs. It
 * was the start of the runtime's own clock for monitor call 11B. The clock is ndmonlib's
 * now, and this is where the monitor library is started: no monitor call can come
 * before it. */
void planc_clock_start(void)
{
    planc_mon_start();
}

/* Monitor call 0, ExitFromProgram: "Terminates the program. Returns to SINTRAN III"
 * (SINTRAN III Monitor Calls). The main program ends with it (CALL 37'0B,0B, CP 2.1).
 * The call is made in ndmonlib (planc_mon_ndmon.c), which closes the files the program
 * left open. */
void planc_leave(void)
{
    planc_mon_leave();
}

/*
 * #DEMAND - NEW type: W1 bytes from the stack. LIB #DEMAND is entered with ENTD, so it
 * has no frame: B is still the frame of the routine that called it.
 *      CLRK; W1 := size + B.10B; if W1 >= TOS (with sign): SETK and back
 *      else B.10B gets the new value and W1 the old one: the address of the storage
 * The storage is the room between the frame and the next frame; nothing is cleared and
 * the size is not rounded. No room: the error exit, W1 = the SP that was asked for.
 * Read from the domain of probe BE18, program segment 0918 (HM 5). The compare is WITH
 * sign, as the real routine's is - hence planc_s4 on both sides.
 */
void planc_demand(uint32_t b)
{
    uint32_t old = planc_ld4(b + 8u);
    uint32_t want = planc_w1 + old;
    planc_k = 0;
    if (planc_s4(want) >= planc_s4(planc_tos))
    {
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
 * the size in bytes as it was asked for; then the storage itself.
 * Read from the domain of probe BE19, program segment 07B2 and 08C0 (HM 5). HEAP_FIRST
 * is the 110B of the list above: 72 bytes of header before the first block. A program
 * can see this layout (the first record of a heap of 50 INTEGERs lies at byte 80 of
 * the array - tutorial program ch12/T1207, docs/tutorial/new-findings.md A 8: 72 for
 * the header and 8 for the two words of the block), so the numbers must stay. */
#define HEAP_FIRST 0x48u

/*
 * #NEW - NEW type IN array: W1 = the size in bytes, the descriptor of the array (of
 * words) is the parameter. LIB #NEW.
 *      a heap that was never used (its first word is 0) is set up first
 *      a block of exactly this size from the free list for it is used again
 *      else the storage is taken at the next unused address
 *      the storage is cleared, a word at a time; W1 = its address
 * No room, or a heap that is not in order: the error exit with W1 = 0.
 * A block that was given back is used again only for a request of exactly the same
 * size; after DISPOSE the next NEW of that size gets the same address (probe BE19
 * printed 1 for `q = cur`).
 * The "no room" way out (RETK, so K set) is read from the disassembly. A run of the
 * real program showed the eighth NEW in a full heap giving NIL and an ON ROUTINEERROR
 * handler in force NOT running (tutorial program ch12/T1207; the manual promises
 * ROUTINEERROR, RM 6.8). Settled 2026-10-13 by probe ND01: the compiler's code behind
 * CALL #NEW is IF K RET, never a call of the handler (docs/be-nd500/byte-differences.md
 * 36), and IF K RET in the main program does nothing. So K is set here as read, and
 * the C back end (emit_c.c, IRX_NEW) writes the same IF K RET.
 */
void planc_new(uint32_t pb)
{
    uint32_t r = planc_ld4(pb + 8u);
    uint32_t size = planc_w1;
    uint32_t base = planc_ld4(r + 20u) + (4u * planc_ld4(r + 24u));
    uint32_t limit = planc_ld4(r + 20u) + (4u * planc_ld4(r + 28u));
    uint32_t words = (size + 3u) / 4u;
    uint32_t head = base + 8u + (4u * (size & 15u));
    uint32_t top;
    uint32_t cell;
    uint32_t p;
    uint32_t i;

    if (planc_ld4(base) == 0u)
    {
        planc_st4(base, base + HEAP_FIRST);
        planc_st4(base + 4u, limit);
        for (i = 0; i < 16u; i++)
        {
            planc_st4(base + 8u + (4u * i), 0u);
        }
    }
    top = planc_ld4(base);
    limit = planc_ld4(base + 4u);
    if (top < base + HEAP_FIRST || top > limit)
    {
        planc_w1 = 0u;
        planc_k = 1; /* RETK */
        return;
    }
    /* a block of this size that was given back: taken out of its list, as #REMV does */
    for (cell = head, p = planc_ld4(cell); p != 0u; cell = p, p = planc_ld4(cell))
    {
        if (planc_ld4(p + 4u) == size)
        {
            break;
        }
    }
    if (p != 0u)
    {
        planc_st4(cell, planc_ld4(p));
    }
    else
    {
        uint32_t next;
        p = top;
        next = p + 8u + (4u * words);
        if (next < top || next > limit)
        {
            planc_w1 = 0u;
            planc_k = 1; /* RETK */
            return;
        }
        planc_st4(base, next);
    }
    planc_st4(p + 4u, size);
    planc_st4(p, base);
    for (i = 0; i < words; i++)
    {
        planc_st4(p + 8u + (4u * i), 0u);
    }
    planc_w1 = p + 8u;
    planc_k = 0; /* RET */
}

/*
 * #DISPOSE - W1 = the pointer. LIB #DISPOSE: the block goes to the front of the free
 * list for its size. A pointer that does not lie in the heap its block names is left
 * alone without any sign. There is no error exit.
 */
void planc_dispose(uint32_t pb)
{
    uint32_t ptr = planc_w1;
    uint32_t p = ptr - 8u;
    uint32_t base = planc_ld4(p);
    uint32_t head;
    (void)pb;
    planc_k = 0; /* every way out is RET */
    if (ptr < base + HEAP_FIRST || ptr > planc_ld4(base + 4u))
    {
        return;
    }
    head = base + 8u + (4u * (planc_ld4(p + 4u) & 15u));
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
 * Read from the domain of probe BE19, program segment 090E (HM 5; docs/measurements/
 * backend-2026-10-11.md 1.13). DIFFERS FROM THE MANUAL, which promises no error
 * indication only for NIL and the empty list (HM 5, point 12 of the list): there is no
 * error exit at all, the program just ends. Do not turn the planc_leave below into
 * `planc_k = 1`.
 */
void planc_appd(uint32_t b)
{
    uint32_t rec = planc_w1;
    uint32_t cell = planc_w2;
    uint32_t off = planc_w3;
    uint32_t n;
    (void)b;
    if (rec == 0u)
    {
        return;
    }
    while ((n = planc_ld4(cell)) != 0u)
    {
        if (n == rec)
        {
            planc_leave();
        }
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
 *
 * WHAT WAS BELIEVED BEFORE: that REMOVE of a record that is not in the list "leaves
 * through the error exit". It does not - the routine never sets K. Its code (program
 * segment 0938 of the domain of BE19) is in docs/measurements/backend-2026-10-11.md
 * 1.13, corrected 2026-10-12, and two probes show it: BE41 (the REMOVE stands under an
 * ON ROUTINEERROR handler; the handler does not run and nothing after it is printed)
 * and BE42 (the same for an EMPTY list). The empty list DIFFERS FROM THE MANUAL, which
 * says REMOVE gives no error indication then (RM 6073). Both probes are in the gate.
 * LIMIT: with a NIL record the word at address 0 + offset reads 0 under nd500x, so the
 * list is left as it was. What a real machine has there is not measured.
 */
void planc_remv(uint32_t b)
{
    uint32_t rec = planc_w1;
    uint32_t cell = planc_w2;
    uint32_t off = planc_w3;
    uint32_t n;
    uint32_t next;
    (void)b;
    for (;;)
    {
        n = planc_ld4(cell);
        if (n == rec)
        {
            break;
        }
        if (n == 0u)
        {
            planc_leave();
        }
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
 * BUGS.md H2 (closed with the reason, measured 2026-10-19): the real number is the
 * address behind the call in the linked domain, 01000000103 octal = 0x08000043 for
 * tutorial program ch11/T1106; the ND-500 back end writes assembler text, so the host has
 * no such place. The two bytes the routine was thought to send before the text (HM 5,
 * #FATA, program segment 0070 of the domain of GEN19) do not show in the console log of
 * nd500x (not verified where else they go); they are not sent here. No probe of the
 * gate reaches this routine, so the gate cannot tell.
 */
void planc_fata(uint32_t pb)
{
    static const char text[] = "ASSERT VIOLATION AT (HOST)";
    size_t i;
    (void)pb;
    for (i = 0; text[i]; i++)
    {
        planc_outbt(1u, (uint8_t)text[i]);
    }
    planc_leave();
}

/*
 * #MON_P - MONITOR_CALL(number, parameters). The CALL has the number first and every
 * parameter as an address (probe BE29); the entry point finds the count in N and the
 * addresses from B.24B on (ND5 "ENTS").
 *
 * The real routine is in the SINTRAN III Monitor Call Package (ND-210913), not in
 * PLANC-LIB. It is written out in planc_mon_ndmon.c as it was read from its machine
 * code, and the monitor calls it makes are carried out by ndmonlib. The host runtime
 * has no code of its own for any monitor call. A call ndmonlib cannot carry out stops
 * the program with a message that names it: no call is ever answered with a made-up
 * result.
 */
void planc_mon_p(uint32_t pb)
{
    planc_mon_call(pb);
}
