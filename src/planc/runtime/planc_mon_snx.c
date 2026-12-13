/*
 * planc_mon_snx.c - layer 2 of MONITOR_CALL for a .snx program (docs/snx-format.md): the
 * monitor call goes through the ONE door of sintranx, which carries it out with ndmonlib
 * on its kernel thread. It takes the place of planc_mon_ndmon.c in a .snx build; layer 1
 * (planc_monp.c) is the same in both.
 *
 * THE DOOR (owner, 2026-12-04): the argument block is the ND-500 CALL block a PLANC program
 * builds - the count, then the operand addresses - written into PLANC memory, in ND-500
 * byte order, at addresses that are offsets into the program's byte array (planc_mem).
 * sintranx reads it with ndmonlib's ND-500 parameter path through a reader over that array.
 *
 * THE IMPORT (owner, 2026-12-04: the call record; snxwasm src/docs/snx-format.md Part B,
 * reasoning in sintranx src/docs/analysis-snx-door.md). It lives ONLY in snx_door().
 *   import "snx" "mon_call": (i32 base, i32 record) -> i32
 *     base    where PLANC address 0 lies in the module's linear memory (planc_mem);
 *     record  the PLANC address of the call record, 32-bit big-endian words:
 *               0  header size in bytes (16 now; a larger one means newer fields follow)
 *               1  the monitor call number
 *               2  W1: the program's W1 before the call; the host writes the final W1
 *               3  flags, written by the host: bit 0 = K
 *             then, at record + header size, the ND-500 CALL block, unchanged: the count,
 *             then the operand addresses (at most 16 operands).
 *     result  0: done, K clear; >0: done, K set, the SINTRAN error code (also in W1);
 *             <0: the host could not carry it out and stops the program by name
 *             (-1 call unknown, -2 record or address outside memory, -3 call not built) -
 *             it does not come back.
 *   K and W1 are taken from the record (words 3 and 2), not from the result.
 *   The program ends with monitor call 0 through the door; _start returning is the same.
 *   Memory: 64 MiB by default (SYSTEM can change it in sintranx's settings).
 *
 * What a .snx program cannot have yet stops the program by name, never a made-up answer:
 * input without waiting (planc_mon_input_waiting), host handlers (planc_mon_host_served).
 */
#include "planc_mon_bind.h"
#include "planc_mon_ndmon.h"
#include "planc_rt.h"

#include <stdint.h>

#if defined(__wasm__)
__attribute__((import_module("snx"), import_name("mon_call"))) extern int32_t
snx_import_mon_call(int32_t base, int32_t record);
#endif

enum
{
    SNX_HEADER = 16u /* bytes of the record before the CALL block */
};

/* The one routine that knows the door. `record` is the record's PLANC address; the CALL
 * block is already written at record + SNX_HEADER. Writes the header, makes the call and,
 * when it comes back done (result 0 or above), sets K and W1 from the record. */
static int32_t snx_door(uint32_t number, uint32_t record)
{
#if defined(__wasm__)
    int32_t r;
    planc_st4(record, SNX_HEADER);
    planc_st4(record + 4u, number);
    planc_st4(record + 8u, planc_w1);
    planc_st4(record + 12u, 0u);
    r = snx_import_mon_call((int32_t)(uintptr_t)planc_mem, (int32_t)record);
    if (r >= 0)
    {
        planc_w1 = planc_ld4(record + 8u);
        planc_k = (int)(planc_ld4(record + 12u) & 1u);
    }
    return r;
#else
    (void)number;
    (void)record;
    planc_stop("a .snx monitor call made outside WebAssembly (planc_mon_snx.c is for .snx only)");
    return 0;
#endif
}

static int state; /* 0 never started, 1 running, 2 stopped        */
static void (*stop_hook)(const char *why);

enum
{
    MAX_START_HOOKS = 4,
    MAX_OPERANDS = 16
};
static void (*start_hooks[MAX_START_HOOKS])(void);
static int nstart_hooks;

void planc_mon_stop_hook(void (*hook)(const char *why))
{
    stop_hook = hook;
}

void planc_mon_input_hook(int (*next)(void))
{
    (void)next; /* input comes through the door, never from a hook */
}

int planc_mon_state(void)
{
    return state;
}

void planc_mon_add_start_hook(void (*hook)(void))
{
    int h;
    for (h = 0; h < nstart_hooks; h++)
    {
        if (start_hooks[h] == hook)
        {
            return;
        }
    }
    if (nstart_hooks == MAX_START_HOOKS)
    {
        planc_stop("too many start hooks of the monitor library");
    }
    start_hooks[nstart_hooks++] = hook;
}

void planc_mon_start(void)
{
    int h;
    if (state == 1)
    {
        return;
    }
    state = 1;
    for (h = 0; h < nstart_hooks; h++)
    {
        start_hooks[h]();
    }
}

void planc_mon_stop(void)
{
    state = 2; /* sintranx closes the program's files when the program ends */
}

void planc_mon_host_served(uint32_t number)
{
    char text[120];
    planc_format(text, sizeof text,
                 "monitor call %oB: a host handler is not possible in a .snx program",
                 (unsigned)number);
    planc_mon_bind_refuse(1, number, text);
}

int planc_mon_input_waiting(void)
{
    planc_mon_bind_refuse(0, 0u,
                          "input waiting without a wait is not built for a .snx program yet");
    return 0;
}

void planc_mon_bind_refuse(int known, uint32_t number, const char *why)
{
    char text[400];
    if (known)
    {
        planc_format(text, sizeof text, "monitor call %oB: %s", (unsigned)number, why);
    }
    else
    {
        planc_format(text, sizeof text, "monitor call: %s", why);
    }
    if (stop_hook)
    {
        stop_hook(text); /* does not come back */
    }
    planc_stop(text);
}

void planc_mon_bind_check(uint32_t number)
{
    if (state == 0)
    {
        planc_mon_bind_refuse(1, number,
                              "made before the runtime was started (planc_start was not called)");
    }
    if (state == 2)
    {
        planc_mon_bind_refuse(1, number, "made after the monitor library was shut down");
    }
    /* Which calls sintranx serves is its answer, through the door. */
}

/* The call record in PLANC memory: header, then room for the CALL block with MAX_OPERANDS
 * addresses. Placed on the first call and used for every call after it, monitor call 0
 * included. */
static uint32_t snx_record(void)
{
    static uint32_t record;
    if (!record)
    {
        record = planc_place(SNX_HEADER + 4u * (1u + MAX_OPERANDS));
    }
    return record;
}

void planc_mon_bind_call(uint32_t number, uint32_t count, const uint32_t *addr)
{
    uint32_t record = snx_record();
    uint32_t block;
    uint32_t i;
    int32_t r;

    planc_mon_bind_check(number);
    if (count > MAX_OPERANDS)
    {
        planc_mon_bind_refuse(1, number, "more operands than the block holds");
    }
    block = record + SNX_HEADER;
    planc_st4(block, count);
    for (i = 0; i < count; i++)
    {
        planc_st4(block + 4u * (1u + i), addr[i]);
    }
    r = snx_door(number, record);
    if (r < 0)
    {
        /* the host stops the program itself on a result below 0 and does not come back;
         * if one comes back all the same, it is never taken as an answer */
        planc_mon_bind_refuse(r == -1 || r == -3, number,
                              r == -1   ? "the host does not know this monitor call"
                              : r == -2 ? "the call record lies outside the program's memory"
                              : r == -3 ? "the host has not built this monitor call"
                                        : "the host gave a result below 0 that has no meaning");
    }
    /* K and W1 were set from the record by snx_door; the result above 0 is the error
     * code, which the host also wrote as W1 */
}

/* The end of a .snx program: monitor call 0, as a PLANC program ends on the machine. The
 * door does not come back from it; if it does, the program traps (WebAssembly unreachable),
 * which ends this instance only. `status` is the runtime's own exit number (planc_core.c:
 * 3 for a stop of the runtime); sintranx is not told it yet (not decided). */
void planc_mon_snx_end(int status)
{
    uint32_t record = snx_record();
    (void)status;
    planc_st4(record + SNX_HEADER, 0u); /* a CALL block with no operands */
    (void)snx_door(0u, record);
    __builtin_trap();
}

/* The entry sintranx calls, exported as _start (owner 2026-12-04, the wasi-sdk default name):
 * the program's main (the C back end writes int main(void)), then the end. A .snx module has
 * no C start code of its own (linked with --no-entry), so nothing of the C library's start
 * and exit, which would import WASI, is in it. */
int main(void);
__attribute__((export_name("_start"))) void planc_snx_main(void)
{
    planc_mon_snx_end(main());
}

