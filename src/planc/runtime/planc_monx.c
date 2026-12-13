/*
 * planc_monx.c - HOST HANDLERS for the monitor calls the chat client and server need and
 * ndmonlib has only a stub for (or hands over in a form #MON_P does not give).
 *
 * THIS IS AN OPTIONAL EXTENSION, NOT PART OF libplanc. It is built as an object
 * (`planc_monx`), and a program gets it only when that object is on the link line. The
 * decision of 2026-10-12 (planc_mon_ndmon.c "RULES A LATER CHANGE MUST KEEP") is that
 * ndmonlib is the one implementation of the monitor for every target and the host
 * runtime has no code of its own for any call. These five handlers are a departure from
 * that decision, made so that the chat can run on the host while ndmonlib's owner has
 * not got to them: PLAN.md phase 5, owner question Q19. Taking them away, when
 * ndmonlib has the calls, is deleting this file and its line in src/planc/runtime/CMakeLists.txt.
 *
 * Every handler follows the MANUAL (SINTRAN III Monitor Calls, ND-860228.2), not a guess,
 * and says where it follows it. What each takes from #MON_P is read from #MON_P's own
 * table of ways (planc_mon_ndmon.c monp_way): how many parameters it hands the monitor
 * and where it stores W1.
 *
 *   36B  NoWaitSwitch   (device, input/output flag, no-wait flag)          way 30H
 *   66B  InBufferSpace  (device) -> bytes in the input buffer, in W1       way 18H
 *  214B  GetUserName    (name, directory index) name as a DESCRIPTOR       way 88H
 *  267B  TimeOut        (units, unit type, restart cause)                  way 30H
 *  307B  TerminalNoWait (device, input/output flag, no-wait flag)          way 30H
 *
 * WHAT IS NOT DONE (and what a program notices):
 *   - With no-wait switched on, 1B InByte must return error 3 when no byte is there
 *     ("Monitor calls like InByte return the error code 3 instead"). ndmonlib's 1B waits.
 *     The chat client asks 66B before it reads, so it never reads an empty buffer; a
 *     program that does is NOT served. Needs a change in ndmonlib's 1B (review N10).
 *   - 267B returns the restart cause 0 (time elapsed), 1 (a key came while input no-wait
 *     was on) and -1 (a message arrived at a port the program watches: the "doorbell"
 *     of XMSG). The monitor's "restart flag" (continue at once if set) is not modelled.
 *   - 514B ND500TimeOut, the call the manual says an ND-500 program should use instead
 *     of 267B, is not registered; the chat uses 267B.
 *
 * 214B AND BUGS.md H1. #MON_P hands the monitor a string parameter as the address of
 * two words (count, address of the bytes). ndmonlib's 214B handler writes the name AT
 * that address, over the two words - which is why 214B was refused. The real client on
 * real SINTRAN printed "joining (LOBBY) as SYSTEM" (docs/chat/status.md 5.5): the real
 * monitor wrote the name where the descriptor points. This handler does that. It is
 * therefore backed by one measurement and by the manual's word "string descriptor"; the
 * other six calls of H1 stay refused.
 */
#include "planc_mon_ndmon.h"
#include "planc_rt.h"
#include "planc_term.h"

#include <ndmon/mon.h>
#include <ndmon/mon_config.h>
#include <ndmon/mon_errors.h>

#include <ctype.h>
#include <string.h>

/* The numbers are decimal; the octal number the manuals use is in the comment. */
enum host_call
{
    CALL_NOWAIT_SWITCH = 30,   /* 36B  */
    CALL_IN_BUFFER_SPACE = 54, /* 66B  */
    CALL_GET_USER_NAME = 140,  /* 214B */
    CALL_TIMEOUT = 183,        /* 267B */
    CALL_TERMINAL_NOWAIT = 199 /* 307B */
};

/* The input/output flag of 36B and 307B: "Use 0 for input and 1 for output". */
enum io_flag
{
    IO_INPUT = 0,
    IO_OUTPUT = 1
};

/* The unit types of 267B: "1 = basic time units, i.e. 1/50th of a second, 2 = seconds,
 * 3 = minutes, 4 = hours". */
enum time_unit
{
    TU_BASIC = 1,
    TU_SECONDS = 2,
    TU_MINUTES = 3,
    TU_HOURS = 4
};

enum
{
    MS_PER_BASIC_UNIT = 20, /* 1/50 second                                  */
    MS_PER_SECOND = 1000,
    MS_PER_MINUTE = 60000,
    MS_PER_HOUR = 3600000,
    NAME_LENGTH = 16,         /* GetUserName: "terminal apostrophe if less than 16" */
    MAX_DEVICE_CHARACTER = 63 /* logical devices 0 to 77B are character devices   */
};

/* No-wait switched on, for input and for output, one flag each for the one terminal. */
static int no_wait[2];

/* ---- 36B and 307B ------------------------------------------------------------------- */

static MonResult set_no_wait(MonContext *ctx)
{
    uint32_t device;
    uint32_t io;
    uint32_t flag;
    if (ctx->arg_count < 3)
    {
        mon_set_error(ctx, MON_ERR_MISSING_PARAMETER);
        return MON_ERROR;
    }
    device = mon_read_param_word(ctx, 0);
    io = mon_read_param_word(ctx, 1);
    flag = mon_read_param_word(ctx, 2);
    if (device > MAX_DEVICE_CHARACTER)
    {
        mon_set_error(ctx, MON_ERR_NO_SUCH_DEVICE_NAME);
        return MON_ERROR;
    }
    if (io != IO_INPUT && io != IO_OUTPUT)
    {
        mon_set_error(ctx, MON_ERR_ILLEGAL_PARAMETER);
        return MON_ERROR;
    }
    no_wait[io] = flag != 0u; /* "any other number switches it on"            */
    /* TerminalNoWait has a fourth parameter, the return status, when the caller gives
     * one (a direct CALLG); #MON_P hands the monitor three. */
    if (ctx->mon_number == CALL_TERMINAL_NOWAIT && ctx->arg_count >= 4)
    {
        mon_write_param_word(ctx, 3, 0u);
    }
    mon_set_success(ctx);
    return MON_SUCCESS;
}

/* ---- 66B ---------------------------------------------------------------------------- */

static MonResult in_buffer_space(MonContext *ctx)
{
    uint32_t device;
    uint32_t n;
    if (ctx->arg_count < 1)
    {
        mon_set_error(ctx, MON_ERR_MISSING_PARAMETER);
        return MON_ERROR;
    }
    device = mon_read_param_word(ctx, 0);
    if (device > MAX_DEVICE_CHARACTER)
    { /* a file has no input buffer in this sense */
        mon_set_error(ctx, MON_ERR_NO_SUCH_DEVICE_NAME);
        return MON_ERROR;
    }
    n = (uint32_t)planc_mon_input_waiting();
    /* #MON_P hands the monitor ONE parameter and stores W1 into the second; a direct
     * CALLG gives two and reads the second. Both are served. */
    ctx->set_i1(ctx->cpu, n);
    if (ctx->arg_count >= 2)
    {
        mon_write_param_word(ctx, 1, n);
    }
    mon_set_success(ctx);
    return MON_SUCCESS;
}

/* ---- 214B --------------------------------------------------------------------------- */

static MonResult get_user_name(MonContext *ctx)
{
    uint32_t desc;
    uint32_t count;
    uint32_t at;
    uint32_t i;
    uint32_t len;
    const char *user;
    if (ctx->arg_count < 1)
    {
        mon_set_error(ctx, MON_ERR_MISSING_PARAMETER);
        return MON_ERROR;
    }
    desc = ctx->arg_addresses[0]; /* the descriptor: count, address of bytes */
    count = ctx->read_word(ctx->cpu, desc);
    at = ctx->read_word(ctx->cpu, desc + 4u);
    if (count == 0u || at == 0u)
    {
        mon_set_error(ctx, MON_ERR_ILLEGAL_PARAMETER);
        return MON_ERROR;
    }
    user = mon_config_get_current_user();
    if (!user)
    {
        user = "GUEST";
    }
    len = (uint32_t)strlen(user);
    if (len > NAME_LENGTH)
    {
        len = NAME_LENGTH;
    }
    /* "User name (terminal apostrophe if less than 16 characters)" */
    for (i = 0; i < count && i < NAME_LENGTH; i++)
    {
        uint8_t c;
        if (i < len)
        {
            c = (uint8_t)toupper((unsigned char)user[i]);
        }
        else if (i == len)
        {
            c = 0x27u; /* '                                        */
        }
        else
        {
            c = 0x20u;
        }
        ctx->write_byte(ctx->cpu, at + i, c);
    }
    ctx->set_i1(ctx->cpu, 0u);
    mon_set_success(ctx);
    return MON_SUCCESS;
}

/* ---- 267B --------------------------------------------------------------------------- */

static MonResult time_out(MonContext *ctx)
{
    int32_t units;
    uint32_t type;
    uint32_t ms;
    uint32_t per;
    int cause;
    if (ctx->arg_count < 3)
    {
        mon_set_error(ctx, MON_ERR_MISSING_PARAMETER);
        return MON_ERROR;
    }
    units = (int32_t)mon_read_param_word(ctx, 0);
    type = mon_read_param_word(ctx, 1);
    switch (type)
    {
    case TU_BASIC:
        per = MS_PER_BASIC_UNIT;
        break;
    case TU_SECONDS:
        per = MS_PER_SECOND;
        break;
    case TU_MINUTES:
        per = MS_PER_MINUTE;
        break;
    case TU_HOURS:
        per = MS_PER_HOUR;
        break;
    default:
        mon_set_error(ctx, MON_ERR_ILLEGAL_PARAMETER);
        return MON_ERROR;
    }
    /* "Use 0 to restart programs immediately" is the manual's text for 514B; a negative
     * number of units is not defined anywhere read here and is taken as 0. */
    ms = units > 0 ? (uint32_t)units * per : 0u;
    planc_terminal_flush(); /* what was drawn is on the screen before the wait */
    cause = planc_term_sleep(ms, no_wait[IO_INPUT]);
    mon_write_param_word(ctx, 2, (uint32_t)cause);
    mon_set_success(ctx);
    return MON_SUCCESS;
}

/* ---- registration ------------------------------------------------------------------- */

static void put(uint32_t number, const char *octal, const char *name, const char *long_name,
                const char *what, const char *params, MonHandler handler, uint8_t count)
{
    mon_register_ex(number, octal, name, long_name, what, params, handler, MON_STATUS_IN_PROGRESS,
                    count);
    planc_mon_host_served(number);
}

static void register_host_handlers(void)
{
    put(CALL_NOWAIT_SWITCH, "36B", "NOWT", "NoWaitSwitch",
        "Switches No Wait on and off (host handler, src/planc/runtime/planc_monx.c).",
        "[I] DeviceNumber [I] IOFlag [I] NoWaitFlag", set_no_wait, 3);
    put(CALL_IN_BUFFER_SPACE, "66B", "ISIZE", "InBufferSpace",
        "Number of bytes in the input buffer (host handler, src/planc/runtime/planc_monx.c).",
        "[I] DeviceNumber [O] NoOfBytes", in_buffer_space, 2);
    put(CALL_GET_USER_NAME, "214B", "GUSNA", "GetUserName",
        "Name of the current user, written where the string descriptor points (host "
        "handler, src/planc/runtime/planc_monx.c).",
        "[O] UserName (descriptor) [I] DirectoryIndex", get_user_name, 2);
    put(CALL_TIMEOUT, "267B", "TMOUT", "TimeOut",
        "Suspends the program for a time (host handler, src/planc/runtime/planc_monx.c).",
        "[I] TimeUnits [I] UnitType [O] RestartCause", time_out, 3);
    put(CALL_TERMINAL_NOWAIT, "307B", "TNOWAI", "TerminalNoWait",
        "Switches No Wait on and off for a terminal (host handler, src/planc/runtime/planc_monx.c).",
        "[I] DeviceNumber [I] IOFlag [I] NoWaitFlag", set_no_wait, 3);
}

/* Runs before main: asks the monitor library to call register_host_handlers at every
 * start. The object is on the link line only for programs that want the handlers, so
 * the constructor is not dropped as it would be in an archive member nothing refers to. */
__attribute__((constructor)) static void planc_monx_install(void)
{
    planc_mon_add_start_hook(register_host_handlers);
}
