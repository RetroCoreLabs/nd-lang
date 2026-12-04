/*
 * planc_core.c - the address space, the registers, stack frames, block and string
 * moves, routine addresses. Design: docs/host/design.md.
 *
 * "ND5 n" is a line of the ND-500 Reference Manual ND-05.009.4; "HM n" a section of
 * docs/host/measurements.md.
 */
#include "planc_rt.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint8_t *planc_mem;
uint32_t planc_mem_top;
uint32_t planc_w1, planc_w2, planc_w3, planc_tos;
/* inline assembly ($*): W1..W4 in planc_aw[1..4], the result of the last COMP2 or TEST in
 * planc_ac (1 above, 0 equal, all ones below); src/be-c/emit_c.c gen_asm */
uint32_t planc_aw[5];
uint32_t planc_ac;
uint64_t planc_d1;
int planc_k;

static uint32_t mem_room; /* bytes allocated for planc_mem */

/* Addresses from PLANC_FIRST_DATA on hold the data of modules.
 * The 256 bytes below it hold nothing a program declared, so NIL (0) is the address of
 * no data-element, and a read or write there stops the program (planc_at, planc_rt.h):
 * the real library's #REMV does not test for a NIL record; it "finds" it at the end of
 * the list and then reads and clears the word at address 0 + the offset of the link
 * (docs/host/measurements.md 4; real-compiler-faults.md 3.8a). Under SINTRAN III that
 * read is a PROTECT VIOLATION (lane 2), and the host stops there the same way.
 * LIMIT: 256 is this runtime's own number (docs/host/design.md 1); on the machine every
 * address of segment 0 is outside the domain, and a link offset of 256 or more in a record
 * would reach into the data of the first module here. */
#define FIRST_DATA PLANC_FIRST_DATA

/* The runtime's own way out: something a native program cannot do, or an address
 * outside its storage. What was printed so far is flushed first, the message goes to
 * standard error and the exit status is 3. planc_mon_stop runs from atexit (files
 * closed, scratch files deleted). The status 3 is this runtime's own choice - no
 * document gives it a meaning; the gate only tests "not 0" (tests/host/e2e_host.c). */
#if defined(PLANC_SNX)
#include "planc_mon_bind.h"
#include "planc_mon_ndmon.h"
/* A .snx program has no standard error and no exit status of its own: the message goes to
 * its terminal (device 1, monitor call 2B through the door, planc_mon_snx.c) and the
 * program ends with monitor call 0, as a PLANC program on the machine ends. */
static void snx_say(const char *text)
{
    for (; *text; text++)
    {
        (void)planc_mon_outbyte(1u, (uint8_t)*text);
    }
}

void planc_stop(const char *why)
{
    static int stopping; /* a refusal while saying the message ends at once */
    planc_terminal_flush();
    if (!stopping)
    {
        stopping = 1;
        snx_say("\r\nplanc runtime: ");
        snx_say(why);
        snx_say("\r\n");
    }
    planc_mon_snx_end(3);
}
#else
void planc_stop(const char *why)
{
    planc_terminal_flush();
    fflush(stdout);
    fprintf(stderr, "\nplanc runtime: %s\n", why);
    exit(3);
}
#endif

void planc_bad_address(uint32_t addr, uint32_t bytes)
{
    char text[160];
    snprintf(text, sizeof text,
             "the program used %" PRIu64 " byte(s) at address %" PRIX64
             "H, which is outside its storage "
             "(%" PRIX64 "H bytes)",
             (uint64_t)bytes, (uint64_t)addr, (uint64_t)planc_mem_top);
    planc_stop(text);
}

void planc_protect_violation(uint32_t addr, uint32_t bytes)
{
#if defined(PLANC_SNX)
    char text[160];
    snprintf(text, sizeof text,
             "PROTECT VIOLATION: the program used %" PRIu64 " byte(s) at address %" PRIX64
             "H, below its storage (segment 0 on the machine)",
             (uint64_t)bytes, (uint64_t)addr);
    planc_stop(text);
#else
    planc_terminal_flush();
    fflush(stdout);
    fprintf(stderr,
            "\nPROTECT VIOLATION\nplanc runtime: the program used %" PRIu64 " byte(s) at "
            "address %" PRIX64 "H, below its storage (segment 0 on the machine)\n",
            (uint64_t)bytes, (uint64_t)addr);
    exit(PLANC_EXIT_PROTECT);
#endif
}

void planc_bad_return(uint32_t value)
{
    char text[120];
    snprintf(text, sizeof text,
             "a return through a frame slot that holds %" PRIX64 "H, which is no return address",
             (uint64_t)value);
    planc_stop(text);
}

/* Before anything else: the byte array, then the monitor library. The order matters:
 * planc_clock_start (planc_lib.c) starts ndmonlib, and no monitor call may come before
 * that (planc_mon_ndmon.c must_be_runnable stops the program if one does). 64 KiB is
 * only the first size of the array; planc_place makes it bigger as modules are placed. */
void planc_start(void)
{
    if (planc_mem)
    {
        return;
    }
    mem_room = 1u << 16;
    planc_mem = calloc(mem_room, 1);
    if (!planc_mem)
    {
        planc_stop("no memory for the storage of the program");
    }
    planc_mem_top = FIRST_DATA;
    planc_clock_start();
}

/* Room for the data of one module, zero-filled, on a multiple of four (a module of the
 * real linker's domain starts on a whole word too; src/be-nd500/emit.c does the same).
 * The array may move when it grows (realloc): that is why a PLANC address is an offset
 * and never a host pointer, and why planc_at is called again at every use.
 * The limit 7FFFFFFFH on the end of the data is this runtime's own; no document says
 * why that value. (Addresses are compared WITH sign in places that copy the real
 * library - planc_demand, take_room - and routine addresses start at E0000000H.) */
uint32_t planc_place(uint32_t bytes)
{
    uint32_t at;
    uint32_t end;
    planc_start();
    at = (planc_mem_top + 3u) & ~3u;
    end = at + bytes;
    if (end < at || end > 0x7FFFFFFFu)
    {
        planc_stop("the data of the program does not fit in the address space");
    }
    if (end > mem_room)
    {
        uint32_t want = mem_room;
        uint8_t *bigger;
        while (want < end)
        {
            want *= 2u;
        }
        bigger = realloc(planc_mem, want);
        if (!bigger)
        {
            planc_stop("no memory for the storage of the program");
        }
        memset(bigger + mem_room, 0, want - mem_room);
        planc_mem = bigger;
        mem_room = want;
    }
    planc_mem_top = end;
    return at;
}

void planc_load(uint32_t addr, const uint8_t *image, uint32_t bytes)
{
    if (bytes)
    {
        memcpy(planc_at(addr, bytes), image, bytes);
    }
}

/* BY BMOVE source,target,m (ND5 9249-9262): m bytes are moved, "Overlap is taken care
 * of" - so memmove, not memcpy. */
void planc_bmove(uint32_t source, uint32_t target, uint32_t bytes)
{
    if (bytes)
    {
        memmove(planc_at(target, bytes), planc_at(source, bytes), bytes);
    }
}

/*
 * W1 CLR; W2 CLR; BY SMOVE source,target (ND5 8329-8362): "String elements are moved
 * from the <source> operand to the <dest> operand until the end of <source> is reached
 * or the <dest> is full. Overlap is taken care of." Nothing is filled up after a short
 * source (probe BE14). The instruction also leaves the flag K: "Source empty: K=0",
 * "Dest full: K=1". Which of the two holds when both end together the manual does not
 * say and it was not measured; here the source is looked at first (K = 0).
 * That K = 0 for equal lengths is a CHOICE, not a fact (docs/host/measurements.md 7,
 * first point). Whether any compiled code tests K after a text store was not looked
 * up; before relying on this value, measure it.
 */
void planc_smove(uint32_t source, uint32_t source_len, uint32_t target, uint32_t target_len)
{
    uint32_t n = source_len < target_len ? source_len : target_len;
    if (n)
    {
        memmove(planc_at(target, n), planc_at(source, n), n);
    }
    planc_k = source_len > target_len;
}

/* W2 CLR; BYn SFILL target (ND5 8598-8630): the low byte of the register goes into
 * every element. "string filled: K=1" - the instruction leaves the flag K set.
 * This is what `value =: bytes` with a single value compiles to: a FILL of the whole
 * BYTES, not a store of one element (probe BE33,
 * docs/measurements/backend-2026-10-11.md 1.20). */
void planc_sfill(uint32_t target, uint32_t target_len, uint32_t value)
{
    if (target_len)
    {
        memset(planc_at(target, target_len), (int)(value & 0xFFu), target_len);
    }
    planc_k = 1;
}

/* W1 CLR; W2 CLR; BY SCOPA source-1,source-2,pad (ND-500 Reference Manual ND-05.009.4,
 * 14.12 "String compare with pad"): the bytes of the two strings are compared, WITHOUT
 * SIGN, until two differ or both end; the shorter string goes on as pad bytes. -1 when
 * source-1 has the smaller byte (K=1 S=1), 1 when the greater (K=1 S=0), 0 for an exact
 * match (Z=1). PLANC-500 G compares two BYTES as a whole with it, the pad 0 (BUGS.md T8,
 * tutorial ch08/T0809; src/be-nd500/regs.inc val_textrel). */
int planc_scopa(uint32_t a, uint32_t alen, uint32_t b, uint32_t blen, uint32_t pad)
{
    uint32_t i;
    uint32_t n = alen > blen ? alen : blen;
    for (i = 0; i < n; i++)
    {
        uint32_t x = i < alen ? planc_ld1(a + i) : (pad & 0xFFu);
        uint32_t y = i < blen ? planc_ld1(b + i) : (pad & 0xFFu);
        if (x != y)
        {
            return x < y ? -1 : 1;
        }
    }
    return 0;
}

/* W2 CLR; Hn SFILL or Wn SFILL target: the value goes into every halfword or word of
 * the target. "7 =: a" with a(1:4) an INTEGER ARRAY is W3 := 7B; W3 SFILL descriptor
 * (probe WM01 line 30, BUGS.md T7) and leaves 7 7 7 7 (tutorial program ch08/T0806).
 * target_len is in bytes; size is 2 or 4. The flag K as for BYn SFILL. */
void planc_sfill_wide(uint32_t target, uint32_t target_len, uint32_t size, uint32_t value)
{
    uint32_t i;
    for (i = 0; i + size <= target_len; i += size)
    {
        if (size == 2u)
        {
            planc_st2(target + i, value);
        }
        else
        {
            planc_st4(target + i, value);
        }
    }
    planc_k = 1;
}

/* ---- frames --------------------------------------------------------------------------
 *
 * A frame is on the PLANC stack, which is the array the program named in INISTACK
 * (RM 12329-12338; ND5 7758-7918):
 *
 *      B.0    PREVB   the frame of the caller
 *      B.4    RETA    the return address: the host has none to put there
 *      B.10B  SP      where the next frame will lie (PLANC calls it FREES)
 *      B.14B  AUX     ERRCODE
 *      B.20B  N       the number of operands of the CALL
 *      B.24B  ...     the operands or parameters, then the locals
 *
 * The entry instructions test for stack overflow (the new SP against TOS). That is a
 * trap condition and, like every trap condition, not enabled in a PLANC program as the
 * linker makes it (table 10 of ND5: STO is of the kind that can be ignored): the
 * program goes on and writes over what lies behind the stack. The host does the same;
 * only a write outside the whole address space stops the program.
 * (Seen on the real tool chain: a stack array that is too small gives no message and a
 * wrong answer - tutorial program ch10/T1014, docs/tutorial/new-findings.md A 9; the
 * ND-500 control store builds the frame past TOS when STO is off, docs/BUGS.md P7.
 * Do not add a stack test here: docs/host/design.md 3, last paragraph.)
 */

/* INIT bottom, demand of the main program, size of the stack (ND5 "Initialize stack"):
 * bottom -> B; bottom + size -> TOS; bottom + demand -> B.SP; 0 -> B.PREVB, B.RETA.
 * The 0 in PREVB is what makes IF K RET in the main program a stack underflow that
 * does nothing (ND5 8188; docs/measurements/backend-2026-10-11.md 1.7). */
uint32_t planc_init(uint32_t bottom, uint32_t demand, uint32_t total)
{
    planc_tos = bottom + total;
    planc_st4(bottom + 8u, bottom + demand);
    planc_st4(bottom, 0u);
    planc_st4(bottom + 4u, 0u);
    return bottom;
}

/* ENTS demand (ND5 "ENTS"): B.SP -> B; oldB -> B.PREVB; newB + demand -> B.SP; number of
 * arguments -> B.N; addresses of arguments -> B.ARG. The CALL of a STANDARD routine or
 * of #MON_P has operands: the caller's code has put their number and addresses where the
 * new frame lies (has_operands). Every other CALL has the count 0. */
uint32_t planc_ents(uint32_t pb, uint32_t demand, int has_operands)
{
    uint32_t b = planc_ld4(pb + 8u);
    planc_st4(b, pb);
    planc_st4(b + 8u, b + demand);
    if (!has_operands)
    {
        planc_st4(b + 16u, 0u);
    }
    return b;
}

/* ENTM bottom, demand, size (ND5 "ENTM"): a new stack. bottom -> B; oldB -> B.PREVB;
 * TOS -> IND(oldB.SP); bottom + size -> TOS; bottom + demand -> B.SP; number and
 * addresses of arguments -> B.N, B.ARG. */
uint32_t planc_entm(uint32_t pb, uint32_t bottom, uint32_t demand, uint32_t total, int has_operands)
{
    uint32_t old_sp = planc_ld4(pb + 8u);
    uint32_t n = 0;
    uint32_t i;
    if (has_operands) /* where the caller's code left them */
    {
        n = planc_ld4(old_sp + 16u);
    }
    planc_st4(bottom, pb);
    planc_st4(bottom + 8u, bottom + demand);
    planc_st4(bottom + 16u, n);
    for (i = 0; i < n; i++)
    {
        planc_st4(bottom + 20u + (4u * i), planc_ld4(old_sp + 20u + (4u * i)));
    }
    planc_st4(old_sp, planc_tos);
    planc_tos = bottom + total;
    return bottom;
}

/* ---- routine addresses ---------------------------------------------------------------
 *
 * "ADDR routine" is a 4-byte value on the ND-500, the entry address. A host function
 * pointer does not fit in 4 bytes on every host, so the runtime keeps a table of the
 * routines whose address was taken and gives out a number for each. The numbers start
 * far above every data address, are never 0 (NIL) and the same routine always gets the
 * same number, so pointers can be compared.
 * E0000000H and the step of 4 are this runtime's own numbers (docs/host/design.md 1,
 * last point). A program that prints a routine pointer, or does arithmetic on one,
 * sees other numbers than on the ND-500, where it is the entry address in the program
 * segment. A call through a pointer with an in-value is not measured and is refused
 * by the compiler (docs/measurements/backend-2026-10-11.md 1.13).
 */
#define ROUTINE_BASE 0xE0000000u

static planc_routine **routines;
static uint32_t nroutines, routine_room;

uint32_t planc_routine_address(planc_routine *routine)
{
    uint32_t i;
    for (i = 0; i < nroutines; i++)
    {
        if (routines[i] == routine)
        {
            return ROUTINE_BASE + (4u * i);
        }
    }
    if (nroutines == routine_room)
    {
        uint32_t room = routine_room ? routine_room * 2u : 32u;
        planc_routine **grown = realloc(routines, room * sizeof *routines);

        if (!grown)
        {
            planc_stop("no memory for the table of routine addresses");
        }
        routines = grown;
        routine_room = room;
    }
    routines[nroutines] = routine;
    return ROUTINE_BASE + (4u * nroutines++);
}

/* CALLG pointer,0B (CP 3.5). */
void planc_call_pointer(uint32_t address, uint32_t pb)
{
    uint32_t i = (address - ROUTINE_BASE) / 4u;
    if (address < ROUTINE_BASE || (address & 3u) || i >= nroutines)
    {
        char text[120];
        snprintf(text, sizeof text,
                 "a call through a routine pointer that holds %" PRIX64 "H, which is no routine",
                 (uint64_t)address);
        planc_stop(text);
    }
    routines[i](pb);
}
