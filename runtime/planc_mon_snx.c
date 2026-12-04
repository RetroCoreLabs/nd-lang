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
 * NOT DECIDED YET (docs/snx-format.md, "Not decided yet"): the name of the imported
 * function. The name, the module and the signature below are this file's working form and
 * live ONLY in snx_door(); when the owner decides, that one routine changes.
 *   import "snx" "mon_call": (i32 number, i32 memory base, i32 block) -> i32
 *     memory base  where PLANC address 0 lies in the module's linear memory (planc_mem);
 *     block        the PLANC address of the block: word 0 the count, then the addresses;
 *     result       0: K clear; otherwise K set and the result is the error code for W1.
 *
 * What a .snx program cannot have yet stops the program by name, never a made-up answer:
 * input without waiting (planc_mon_input_waiting), host handlers (planc_mon_host_served).
 */
#include "planc_mon_bind.h"
#include "planc_mon_ndmon.h"
#include "planc_rt.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#if defined(__wasm__)
__attribute__((import_module("snx"), import_name("mon_call"))) extern int32_t
snx_import_mon_call(int32_t number, int32_t base, int32_t block);
#endif

/* The one routine that knows the door. */
static int32_t snx_door(uint32_t number, uint32_t block)
{
#if defined(__wasm__)
    return snx_import_mon_call((int32_t)number, (int32_t)(uintptr_t)planc_mem, (int32_t)block);
#else
    (void)number;
    (void)block;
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
    snprintf(text, sizeof text,
             "monitor call %" PRIo32 "B: a host handler is not possible in a .snx program", number);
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
        snprintf(text, sizeof text, "monitor call %" PRIo32 "B: %s", number, why);
    }
    else
    {
        snprintf(text, sizeof text, "monitor call: %s", why);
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

void planc_mon_bind_call(uint32_t number, uint32_t count, const uint32_t *addr)
{
    static uint32_t block; /* the CALL block, placed on the first call    */
    uint32_t i;
    int32_t r;

    planc_mon_bind_check(number);
    if (count > MAX_OPERANDS)
    {
        planc_mon_bind_refuse(1, number, "more operands than the block holds");
    }
    if (!block)
    {
        block = planc_place(4u * (1u + MAX_OPERANDS));
    }
    planc_st4(block, count);
    for (i = 0; i < count; i++)
    {
        planc_st4(block + 4u * (1u + i), addr[i]);
    }
    r = snx_door(number, block);
    if (r == 0)
    {
        planc_k = 0;
    }
    else
    {
        planc_k = 1;
        planc_w1 = (uint32_t)r;
    }
}

/* The end of a .snx program: monitor call 0, as a PLANC program ends on the machine. The
 * door does not come back from it; if it does, the program traps (WebAssembly unreachable),
 * which ends this instance only. `status` is the runtime's own exit number (planc_core.c:
 * 3 for a stop of the runtime); sintranx is not told it yet (not decided). */
void planc_mon_snx_end(int status)
{
    (void)status;
    (void)snx_door(0u, 0u);
    __builtin_trap();
}

/* The entry sintranx calls: the program's main (the C back end writes int main(void)),
 * then the end. A .snx module has no C start code of its own (linked with --no-entry), so
 * nothing of the C library's start and exit, which would import WASI, is in it. */
int main(void);
__attribute__((export_name("planc_snx_main"))) void planc_snx_main(void)
{
    planc_mon_snx_end(main());
}

