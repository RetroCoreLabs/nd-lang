/*
 * planc_mon_ndmon.c - MONITOR_CALL for a native PLANC program.
 *
 * TWO LAYERS, AS ON THE ND-500
 *
 *   1. #MON_P, the routine PLANC-500 calls for MONITOR_CALL (docs/measurements/
 *      backend-2026-10-11.md 1.19). It is part of the SINTRAN III Monitor Call Package
 *      (ND-210913, file MON-CALL-LIB-A00:NRF), not of the monitor. It turns the operands
 *      the compiler passes into the operands the monitor wants, makes the monitor call
 *      (CALLG to segment 37B, address = the call number), and stores a result the
 *      monitor gave in register W1. Its code is written out below as it was READ FROM
 *      ITS MACHINE CODE: the program segment of the domain of probe BE29 as the real
 *      ND Linker made it, disassembled with nd500-dis, and the instruction trace of that
 *      domain under nd500x. "MP xxxx" is the address of an instruction in that segment
 *      (hexadecimal). The two tables come from the data segment of the same domain
 *      (57CH and 73CH). docs/host/ndmonlib-review.md section 5 says how it was read.
 *
 *   2. The monitor itself. That is ndmonlib (external/ndmonlib): mon_dispatch() is what
 *      the CALLG instruction reaches. This file fills in its call record the way the
 *      ND-500 emulator's adapter does (nd500x, src/cpu/nd500_mon_sintran.c, "ADAPTER").
 *
 * "ND5 n" is a line of the ND-500 Reference Manual ND-05.009.4, "MC" the manual SINTRAN
 * III Monitor Calls ND-860228.2.
 *
 * WHAT IS IN PLANC MEMORY AND WHAT IS NOT
 *   #MON_P has a frame on the PLANC stack (ENTS 10CH). The parts of it the monitor is
 *   handed addresses of - the six operand slots, the copies of texts, the word of the
 *   inner frame that holds a changed value - are written into the program's byte array
 *   at the addresses the real routine uses. Its other locals (loop counters, saved
 *   return addresses) are C variables, as in planc_io.c; a program cannot see them
 *   except in what a later frame's local holds before it is set.
 *
 * NO HOST TYPE TOUCHES PLANC DATA: every read and write goes through planc_ld1/2/4 and
 * planc_st1/2/4 (planc_rt.h), which work on single bytes, most significant first.
 *
 * RULES A LATER CHANGE MUST KEEP
 *   - A monitor call is NOT a pass-through. Handing the operands of MONITOR_CALL
 *     straight to ndmonlib would be a second, made-up #MON_P (review section 5). The
 *     routine below is ND's, step by step; where it looks wrong (a table read without
 *     a range test, a frame word read before it is written) it is kept and marked.
 *   - ndmonlib is the ONE implementation of the monitor for every target (decided
 *     2026-10-12, PLAN.md "Monitor calls"). The host runtime has no code of its own for
 *     any call. Nothing in external/ndmonlib is changed from here: what it needs is
 *     written into docs/host/ndmonlib-review.md section 8.
 *   - A call that cannot be carried out properly STOPS THE PROGRAM with the number and
 *     the name of the call (refuse()). It never comes back with a made-up value. Three
 *     kinds: a stub in ndmonlib (168 of 234), a call that needs what a native program
 *     does not have (cannot_supply), and four calls where ndmonlib's answer differs
 *     from SINTRAN III's (not_settled; BUGS.md H1).
 *
 * WHAT IS PROVED AND WHAT IS NOT (review section 10)
 *   Seen running in the trace of BE29: shapes 0 and 27, ways 0, 1 and 2 (calls 0, 2B,
 *   11B, 32B). Every other shape and way below is from the disassembly alone. Nothing
 *   was run on real SINTRAN; the handlers behind BE29's .out are these same ndmonlib
 *   handlers under nd500x, so that file proves #MON_P and not the monitor.
 */
#include "planc_mon_ndmon.h"
#include "planc_mon_bind.h"
#include "planc_rt.h"
#include "planc_term.h"

#include <ndmon/mon.h>
#include <ndmon/mon_clock.h>
#include <ndmon/mon_command.h>
#include <ndmon/mon_config.h>
#include <ndmon/mon_file_table.h>
#include <ndmon/mon_terminal_state.h>

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- state -------------------------------------------------------------------------- */

static int state;           /* 0 never started, 1 running, 2 stopped        */
static int exit_registered; /* planc_mon_stop is registered with atexit     */
static uint32_t cur_number; /* the monitor call being worked on             */
static int cur_known;       /* cur_number is set                            */
static void (*stop_hook)(const char *why);
static int (*input_hook)(void);

void planc_mon_stop_hook(void (*hook)(const char *why))
{
    stop_hook = hook;
}
void planc_mon_input_hook(int (*next)(void))
{
    input_hook = next;
}
int planc_mon_state(void)
{
    return state;
}

/* Extensions that register host handlers (planc_mon_add_start_hook). Four is plenty: the
 * extension library for the chat and nothing else uses it today. */
enum
{
    MAX_START_HOOKS = 4
};
static void (*start_hooks[MAX_START_HOOKS])(void);
static int nstart_hooks;

void planc_mon_add_start_hook(void (*hook)(void))
{
    int h;
    for (h = 0; h < nstart_hooks; h++)
    {
        if (start_hooks[h] == hook)
        {
            return; /* a program that starts twice adds it once      */
        }
    }
    if (nstart_hooks == MAX_START_HOOKS)
    {
        planc_stop("too many start hooks of the monitor library");
    }
    start_hooks[nstart_hooks++] = hook;
}

/* The program cannot go on: a message that names the call by number and by name, then
 * the end of the program. Never a made-up result. */
static void refuse(const char *why)
{
    char text[400];
    if (cur_known)
    {
        const char *longn = state == 1 ? mon_get_long_name(cur_number) : NULL;
        const char *shortn = state == 1 ? mon_get_name(cur_number) : NULL;
        snprintf(text, sizeof text, "monitor call %" PRIo64 "B (%s, %s): %s", (uint64_t)cur_number,
                 longn ? longn : "no name", shortn ? shortn : "-", why);
    }
    else
    {
        snprintf(text, sizeof text, "monitor call: %s", why);
    }
    if (stop_hook)
    {
        stop_hook(text); /* does not come back                           */
    }
    planc_stop(text);
}

/* ---- memory for the monitor ----------------------------------------------------------
 *
 * ndmonlib never touches the program's memory itself: it calls these. Each one checks
 * the address against the program's storage first, so that a wrong address stops the
 * program with the name of the monitor call (on the ND-500 the monitor answers such a
 * call with error 153B, "Illegal address reference in monitor call", or the memory
 * management stops the program; which of the two, call by call, was not measured).
 */
static void need(uint32_t addr, uint32_t bytes)
{
    if (addr >= planc_mem_top || planc_mem_top - addr < bytes)
    {
        char why[160];
        snprintf(why, sizeof why,
                 "the monitor was handed %" PRIu64 " byte(s) at address %" PRIX64
                 "H, which is outside "
                 "the storage of the program (%" PRIX64 "H bytes)",
                 (uint64_t)bytes, (uint64_t)addr, (uint64_t)planc_mem_top);
        refuse(why);
    }
}

/* A word of the ND-500 is 4 bytes (ND5 2604): uint32_t holds it exactly. */
static uint32_t cb_read_word(void *cpu, uint32_t addr)
{
    (void)cpu;
    need(addr, 4u);
    return planc_ld4(addr);
}

static void cb_write_word(void *cpu, uint32_t addr, uint32_t val)
{
    (void)cpu;
    need(addr, 4u);
    planc_st4(addr, val);
}

/* A halfword is 2 bytes: planc_ld2 gives 0 .. 65535, which uint16_t holds exactly. */
static uint16_t cb_read_halfword(void *cpu, uint32_t addr)
{
    (void)cpu;
    need(addr, 2u);
    return (uint16_t)planc_ld2(addr);
}

static void cb_write_halfword(void *cpu, uint32_t addr, uint16_t val)
{
    (void)cpu;
    need(addr, 2u);
    planc_st2(addr, val);
}

/* One byte: planc_ld1 gives 0 .. 255. */
static uint8_t cb_read_byte(void *cpu, uint32_t addr)
{
    (void)cpu;
    need(addr, 1u);
    return (uint8_t)planc_ld1(addr);
}

static void cb_write_byte(void *cpu, uint32_t addr, uint8_t val)
{
    (void)cpu;
    need(addr, 1u);
    planc_st1(addr, val);
}

/* Physical memory is the memory of the ND-500 seen without its page tables. A native
 * program has none. No handler that is implemented today uses these four (review,
 * section 3); if one ever does, the program stops here and does not read a made-up 0. */
static uint32_t cb_read_phys_word(void *machine, uint32_t phys)
{
    (void)machine;
    (void)phys;
    refuse("it reads the physical memory of an ND-500, which a native program does not have");
    return 0u;
}

static void cb_write_phys_word(void *machine, uint32_t phys, uint32_t val)
{
    (void)machine;
    (void)phys;
    (void)val;
    refuse("it writes the physical memory of an ND-500, which a native program does not have");
}

static uint8_t cb_read_phys_byte(void *machine, uint32_t phys)
{
    (void)machine;
    (void)phys;
    refuse("it reads the physical memory of an ND-500, which a native program does not have");
    return 0u;
}

static void cb_write_phys_byte(void *machine, uint32_t phys, uint8_t val)
{
    (void)machine;
    (void)phys;
    (void)val;
    refuse("it writes the physical memory of an ND-500, which a native program does not have");
}

/* ---- the flag K and the register W1 --------------------------------------------------
 *
 * ADAPTER: mon_set_k_flag_cb sets or clears bit K of ST1 with the value it is given;
 * mon_set_error_code_cb, mon_set_i1_cb and mon_get_i1_cb all work on I[0], which is W1.
 * So K is what the handler last said through set_k_flag (not ctx.error_flag: handler
 * 257B clears error_flag and then sets K - review section 7, D10; the binding follows
 * the adapter there and does not "repair" it), and W1 is what it last stored through
 * set_error_code or set_i1. After the call the adapter adds one rule, done in
 * monitor() below.
 */
static void cb_set_k_flag(void *cpu, int value)
{
    (void)cpu;
    planc_k = value ? 1 : 0;
}

/* The code is an int32_t and the register 32 bits: the conversion to uint32_t keeps the
 * bit pattern (C99 6.3.1.3: modulo 2**32), as the adapter's own cast does. */
static void cb_set_error_code(void *cpu, int32_t code)
{
    (void)cpu;
    planc_w1 = (uint32_t)code;
}

static void cb_set_i1(void *cpu, uint32_t value)
{
    (void)cpu;
    planc_w1 = value;
}

static uint32_t cb_get_i1(void *cpu)
{
    (void)cpu;
    return planc_w1;
}

/*
 * The handler of monitor call 11B (GetBasicTime) wants "the instruction counter" of the
 * processor and divides it by 40000 to get basic time units of 1/50 second (its own
 * comment: "At ~2 MHz execution, 40000 instructions = 1 basic time unit"). A native
 * program has no instruction counter. What it does have is time: ndmonlib's own clock
 * (mon_clock_tused_basic_units, the same one its handler 114B uses) counts 1/50 seconds
 * since planc_mon_start. This callback gives that count times 40000, so the handler's
 * division lands on the real time in the unit the manual names (MC, GetBasicTime: "50
 * basic time units in a second").
 * NOT SINTRAN: there the time counts from the start of the system, here from the start
 * of the program. NEEDED IN NDMONLIB (review, section 8): a clock callback in basic time
 * units, so that nobody has to dress time up as an instruction count.
 * uint64_t: the largest count is 2**32 - 1 units times 40000, below 2**48.
 * MUST STAY IN STEP with ndmonlib's mon_11B_GetBasicTime.c: the 40000 here is only
 * right as long as that handler divides by 40000. It is item N1 of the review; when
 * ndmonlib gets its clock callback this function goes away.
 * What the code this replaced did wrong: it gave whole seconds times 50, so the time
 * moved in steps of 50 units (review 5.3). Under nd500x the same call always gives 0
 * (its adapter does not set this callback), so BE29's .out says nothing about the
 * value; the unit test only holds it below an hour.
 */
static uint64_t cb_instruction_count(void *cpu)
{
    (void)cpu;
    return (uint64_t)mon_clock_tused_basic_units() * 40000u;
}

/* ---- the terminal --------------------------------------------------------------------
 *
 * ndmonlib sends every byte for a terminal or character device to the "console" it was
 * given, and asks it for input. The console of a native program is standard output and
 * standard input: logical device 1 is "your own terminal" (MC, OutByte).
 *
 * Output goes through planc_outbt(1, byte) of planc_io.c, the one place that knows how
 * the host shows the bytes of an ND terminal (carriage return + line feed becomes the
 * host's line end; the byte 0 shows nothing).
 *
 * Input: the line end key of an ND terminal sends carriage return (15B). The host's
 * line end is the line feed, so a line feed read from standard input is handed on as
 * a carriage return - the mirror of what output does. Measured 2026-10-14 under nd500x
 * (probe tests/oracle/be/IN04, monitor call 1B six times after the harness typed the
 * line 21): 62B 61B 15B, then the next line - a carriage return at the line end and no
 * line feed before or after it. INPUT reads through here (#INBYT, src/planc/runtime/planc_io.c).
 * Also to know: ndmonlib takes the byte 33B (escape) from the console as the break key
 * and ends the program unless monitor call 71B switched that off (review section 3,
 * last row). And every logical device from 0 to 77B is this one console in ndmonlib
 * (review D5) - the manual gives other numbers to other devices; not checked against
 * its appendix B.
 * Input was tried with the test hook only, never with a real terminal, a pipe or a
 * real PLANC program (review section 10; docs/host/design.md 5a).
 */
/* The bytes already taken from standard input (or the test hook) and not yet given to
 * the program, oldest first, after the line feed to carriage return change: the byte
 * con_available took to answer "is a byte there?", and every byte that 66B InBufferSpace
 * and 313B InBufferState counted (con_peek_waiting). AHEAD_MAX bounds how many can be
 * seen waiting; how big SINTRAN III's own terminal buffer is was not measured (ndmonlib
 * BUGS.md M7). */
enum
{
    AHEAD_MAX = 4096
};
static uint8_t ahead_buf[AHEAD_MAX];
static size_t ahead_head; /* index of the oldest byte                       */
static size_t ahead_n;    /* bytes held                                      */

static void ahead_push(int c)
{
    ahead_buf[(ahead_head + ahead_n) % AHEAD_MAX] = (uint8_t)c;
    ahead_n++;
}

static int ahead_pop(void)
{
    int c;
    if (ahead_n == 0u)
    {
        return -1;
    }
    c = ahead_buf[ahead_head];
    ahead_head = (ahead_head + 1u) % AHEAD_MAX;
    ahead_n--;
    return c;
}

static int line_end_in(int c)
{
    if (c == 0x0A)
    {
        c = 0x0D;
    }
    return c < 0 ? -1 : (c & 0xFF);
}

static int fetch(void)
{
    int c;
    if (input_hook)
    {
        c = input_hook();
    }
    else
    {
        planc_terminal_flush(); /* show what was written before waiting         */
        c = planc_term_get();   /* one reader of standard input (planc_term.h)  */
    }
    return line_end_in(c);
}

/* A byte that is there now, or -1; never waits. The test hook answers at once (-1 when
 * nothing is typed); standard input is asked first whether a read would wait. */
static int fetch_now(void)
{
    if (input_hook)
    {
        return line_end_in(input_hook());
    }
    if (planc_term_pending() <= 0)
    {
        return -1;
    }
    return line_end_in(planc_term_get());
}

/*
 * "Is a byte there?" On the ND-500 a program that reads from an empty terminal waits:
 * the emulator stops the processor with the program counter put back on the CALLG, and
 * runs the instruction again when a key was pressed. A native program has no program
 * counter to put back - it waits right here, inside the question, in the C library's
 * read. Seen from the program the two are the same: the monitor call comes back when
 * there is a byte, and not before.
 *
 * When standard input has ended (a pipe whose writer closed it, a file read to its end)
 * the answer is "yes, the read will not wait", so con_read gives EOF and InByte makes it
 * the error return with Standard Error Code 3, end of file - what SINTRAN III does at the
 * end of a file (Monitor Calls, InByte, appendix A; probe EOF01,
 * docs/measurements/end-of-input-2026-10-14.md; BUGS.md H16).
 */
static int eof_ahead; /* con_available met the end of input: the next
                                           con_read gives it, once. Not kept beyond that:
                                           a pipe that has ended ends again at the next
                                           read, and a terminal can go on after a ^D.   */

static bool con_available(void *context)
{
    int c;
    (void)context;
    if (ahead_n == 0u && !eof_ahead)
    {
        /* No Wait on (36B, 307B): the question must not wait. With nothing typed the
         * answer is no, and 1B takes the error return with error 3, as SINTRAN III does
         * (probe MC27, docs/measurements/moncalls-lane2-break-2026-11-30.md 3b). */
        if (mon_is_input_no_wait(1u) && planc_mon_input_waiting() == 0)
        {
            return false;
        }
        if (ahead_n > 0u)
        {
            return true; /* planc_mon_input_waiting took it                  */
        }
        c = fetch();
        if (c < 0)
        {
            eof_ahead = 1;
        }
        else
        {
            ahead_push(c);
        }
    }
    return true;
}

static int con_read(void *context)
{
    int c;
    (void)context;
    if (ahead_n > 0u)
    {
        return ahead_pop();
    }
    if (eof_ahead)
    {
        eof_ahead = 0;
        return EOF;
    }
    c = fetch();
    return c < 0 ? EOF : c;
}

/* How many bytes of input are there now, without waiting (66B InBufferSpace, "the
 * current number of bytes in the input buffer"; 313B InBufferState). Every byte there now
 * is taken into the read-ahead buffer and counted there; con_read gives them in order. */
int planc_mon_input_waiting(void)
{
    int c;
    while (ahead_n < AHEAD_MAX && !eof_ahead && (c = fetch_now()) >= 0)
    {
        ahead_push(c);
    }
    return (int)ahead_n;
}

/* ndmonlib's ConsoleIO peek_waiting: the bytes waiting, shown without being read. */
static size_t con_peek_waiting(void *context, uint8_t *out, size_t max)
{
    size_t i;
    size_t n;
    (void)context;
    n = (size_t)planc_mon_input_waiting();
    for (i = 0u; i < n && i < max; i++)
    {
        out[i] = ahead_buf[(ahead_head + i) % AHEAD_MAX];
    }
    return n;
}

/* Set while ndmonlib's terminal writes through con_write: those bytes come from a monitor call
 * that capture_out has already recorded, so note_outbt must not record them a second time. */
static int in_con_write;

static void con_write(void *context, int ch)
{
    (void)context;
    in_con_write = 1;
    planc_outbt(1u, (uint32_t)ch & 0xFFu);
    in_con_write = 0;
}

/* The file named by PLANC_ECHO_FILE, open while the program runs; NULL when not asked for. */
static FILE *echo_file;

/* The file named by PLANC_MON_OUT_FILE, open while the program runs; NULL when not asked for.
 * It gets the bytes the program PASSES to monitor calls 2B OutByte (the low 8 bits of the
 * second parameter, as ndmonlib's handler takes them) and 504B OutputString (the bytes of the
 * buffer), in order, read from the program's memory before ndmonlib runs the call. So it holds
 * the bytes as the program sent them: ndmonlib's terminal later takes bit 7 off and drops a
 * 0 byte, and ndmonlib's log (PLANC_MON_LOG) shows only the first 32 bytes of a 504B buffer
 * (mon_504B_OutputString.c), so neither the terminal stream nor the log shows what was sent.
 * Every device is taken, as tests/screen/golden-from-log.py takes every such call from the
 * real VTM's log; the screen gate compares the two (BUGS.md P40).
 * Also taken: what the PC's OUTPUT routines send to device 1. They call planc_outbt in
 * planc_io.c, not a monitor call, while the real library makes monitor call 2B for each of
 * those bytes; note_outbt records them at that point (planc_rt.h planc_outbt_note). */
static FILE *out_file;

static void capture_out(uint32_t number, uint32_t count, const uint32_t *addr)
{
    uint32_t n;
    uint32_t i;

    if (!out_file)
    {
        return;
    }
    if (number == 02u && count >= 2u)
    {
        (void)fputc((int)(cb_read_word(NULL, addr[1]) & 0xFFu), out_file);
    }
    else if (number == 0504u && count >= 3u)
    {
        n = cb_read_word(NULL, addr[1]);
        for (i = 0u; i < n; i++)
        {
            (void)fputc(cb_read_byte(NULL, addr[2] + i), out_file);
        }
    }
}

/* planc_outbt_note: a byte an OUTPUT routine sends to device 1, recorded as the real library's
 * monitor call 2B would carry it. Bytes that come through con_write are skipped: they belong to a
 * monitor call capture_out has recorded, or to the echo. */
static void note_outbt(uint8_t byte)
{
    if (out_file && !in_con_write)
    {
        (void)fputc(byte, out_file);
    }
}

/* ndmonlib's ConsoleIO write_echo: the terminal driver's echo of a typed byte, the BEL it
 * sends for a byte it drops, and the echo of a line read whole (ndmonlib mon_file_table.h).
 * With PLANC_ECHO_FILE set these bytes go to that file, so the program's own output and the
 * echo can each be compared with their own reference (tests/screen/gate.sh, BUGS.md P35);
 * without it they go to the terminal with everything else, as before. */
static void con_write_echo(void *context, int ch)
{
    if (echo_file)
    {
        (void)fputc(ch & 0xFF, echo_file);
        return;
    }
    con_write(context, ch);
}

/* 13B ClearInBuffer: the keys typed ahead are thrown away, as SINTRAN III does (probe
 * MC26, docs/measurements/moncalls-lane2-break-2026-11-30.md 2). Only when standard input
 * is a keyboard, or the test hook: the bytes of a pipe or a file are the next lines of a
 * script and stay (ndmonlib mon_file_table.h, discard_typeahead). An end of input already
 * seen stays seen. */
static void con_discard(void *context)
{
    (void)context;
    if (!input_hook && !planc_term_is_keyboard())
    {
        return;
    }
    do
    {
        ahead_head = 0u;
        ahead_n = 0u;
    } while (planc_mon_input_waiting() > 0); /* each byte there now is dropped */
}

/* user_break, wait_for_input and peek_char stay NULL: they serve the emulator's run
 * loop (a break key while the program computes), which a native program does not have.
 * wait_for_new_input stays NULL too: ndmonlib calls it only from mon_console_wait_for_input,
 * falls back to wait_for_input when it is NULL (mon_file_table.h), and that is NULL here,
 * because con_read itself waits for the next byte.
 * is_typed stays NULL: ndmonlib then runs each byte through its terminal driver step when a
 * read takes it, the script form (mon_terminal_input.h), as before that field existed.
 * line_gone stays NULL: ndmonlib then takes the line as gone when con_read gives the end of
 * the input, and every read after it answers 316B as SINTRAN III does (BUGS.md P14).
 * even_parity and converts_when_typed are false, as they were before the fields were written
 * out here (a missing field is zero).
 * write_echo is con_write_echo: the echo goes to PLANC_ECHO_FILE when that is set.
 * wait_for_input_until stays NULL: it lets a typed ESCAPE end a 104B wait at once, and this
 * console has no user_break (above); with NULL, 104B waits for its time only (mon_file_table.h).
 * capitals_changed stays NULL: it is for a console that sets converts_when_typed and takes keys
 * on another thread; this one does neither. */
static ConsoleIO console = {con_read,    con_write,        con_available, NULL, NULL, NULL, NULL,
                            con_discard, con_peek_waiting, NULL,          NULL, NULL,
                            false,       false,            con_write_echo, NULL, NULL};

/* ---- start and stop ------------------------------------------------------------------
 *
 * docs/host/ndmonlib-review.md section 2 has every start-up and clean-up function of
 * ndmonlib, what each sets up and why this order. docs/host/design.md section "Monitor
 * calls" has the environment variables.
 *
 * THE ORDER OF THE STEPS IS THE POINT - it mirrors what nd500x does, checked line by
 * line (review 2.2, 2.3), and each step says below why it stands where it does. Three
 * things that go wrong without a message if the order is changed:
 *   - configuration after mon_init: the scratch file is opened (or not) with the old
 *     setting;
 *   - mon_init a second time while files are open: the table of open files is zeroed
 *     without closing them (review D15) - hence the `state == 1` test;
 *   - at the stop, close-all before the scratch files: they are closed but never
 *     deleted (review D12).
 * NOT USED ON PURPOSE: mon_install_stdio_console. It puts the host terminal into raw
 * mode and writes around planc_outbt (review 2.3, step 6).
 * WHERE THIS IS NOT SINTRAN (design.md 5a): the scratch file 100B is OFF unless
 * PLANC_SCRATCH_FILE is 1 (on SINTRAN every terminal has it; ndmonlib would make a
 * directory SCRATCH in the root for every program that runs); time 0 is the start of
 * the program, not of the system; user, root and command line are settings.
 */
/* The runner of 70B CallCommand (ndmonlib mon_set_call_command): ndmonlib's own SINTRAN
 * commands, measured under SINTRAN III (probes MC41 to MC44,
 * docs/measurements/moncalls-m10-2026-11-30.md). Messages go to the console above. */
static int host_call_command(void *cpu, void *machine, const char *command, char *why,
                             size_t why_max)
{
    (void)cpu;
    (void)machine;
    return mon_command_run(command, why, why_max);
}

void planc_mon_start(void)
{
    const char *s;

    if (state == 1)
    {
        return; /* running: mon_init a second time would drop
                                           the table of open files without closing them */
    }
    /* 1. configuration first: mon_init reads the scratch file setting, and the first
     *    file name a program uses is turned into a host path from root and user. */
    s = getenv("PLANC_SINTRAN_ROOT");
    mon_config_set_sintran_root(s && s[0] ? s : ".");
    s = getenv("PLANC_SINTRAN_USER");
    mon_config_set_current_user(s && s[0] ? s : "GUEST");
    s = getenv("PLANC_SCRATCH_FILE");
    mon_config_set_auto_scratch_64(s && s[0] == '1');

    /* 2. the log of ndmonlib (to standard error), off unless asked for */
    s = getenv("PLANC_MON_LOG");
    if (s && s[0] >= '1' && s[0] <= '5' && s[1] == 0)
    {
        mon_log_set_level((MonLogLevel)(s[0] - '0'));
        mon_log_enable(1);
    }
    else
    {
        mon_log_enable(0);
    }

    /* 3. what the dispatcher does with a call it has only a stub for: it tells us
     *    (break_requested) and we stop the program. These are the defaults; set here
     *    because they are global and a second start must not inherit anything. */
    mon_set_unimpl_behavior(MON_UNIMPL_BREAK);
    mon_set_inprogress_behavior(MON_UNIMPL_CONTINUE);

    /* 4. the table of handlers, the table of open files, the scratch file if asked for */
    mon_init();

    /* 5. mon_init does not clear the terminal settings (break and echo strategy, escape,
     *    terminal type); they are static and only empty at the very first start. */
    mon_terminal_state_init();

    /* 6. the terminal. The console pointer outlives mon_init and mon_file_table_init. */
    ahead_head = 0u;
    ahead_n = 0u;
    s = getenv("PLANC_ECHO_FILE");
    echo_file = (s && s[0]) ? fopen(s, "wb") : NULL;
    s = getenv("PLANC_MON_OUT_FILE");
    out_file = (s && s[0]) ? fopen(s, "wb") : NULL;
    planc_outbt_note = out_file ? note_outbt : NULL;
    mon_file_table_set_console(&console);

    /* 6b. monitor call 70B CallCommand: the commands ndmonlib carries out as SINTRAN III
     *     does (today CREATE-FILE, ndmonlib mon_command.h); any other stops the program. */
    mon_set_call_command(host_call_command);

    /* 7. logical device 0, the command buffer: the line the program was started with. */
    s = getenv("PLANC_COMMAND_LINE");
    mon_set_command_buffer(s ? s : "");

    /* 8. time 0 of monitor calls 11B and 114B is now. */
    mon_clock_reset_session();

    /* 9. the terminal: raw mode on a tty (planc_term.h), and the host handlers that a
     *    linked-in extension library asks to be registered (planc_mon_add_start_hook).
     *    Last, so that mon_init has made the table they are put into. */
    planc_term_raw(1);
    {
        int h;
        for (h = 0; h < nstart_hooks; h++)
        {
            start_hooks[h]();
        }
    }

    state = 1;
    if (!exit_registered)
    {
        /* After mon_init, which registers ndmonlib's own clean-up: atexit runs the last
         * one registered first, so our stop runs while ndmonlib's tables still stand. */
        exit_registered = 1;
        atexit(planc_mon_stop);
    }
}

/* Runs from atexit: at the end of the main program, at monitor call 0 and at planc_stop.
 * It does NOT run after abort() or a signal - files stay as the C library leaves them
 * and scratch files stay on the disk (review 2.3; design.md 5a). */
void planc_mon_stop(void)
{
    if (state != 1)
    {
        return;
    }
    /* Scratch files first: this closes and deletes them. The call after it closes
     * scratch files too but leaves them on the disk (mon_file_table.c). */
    mon_close_all_scratch_files();
    /* Every other open file: a length set with monitor call 73B or by a sequential
     * write is applied, then the file is closed. NULL: no segments to write back. */
    mon_file_table_close_all_for_exit(NULL);
    mon_file_table_set_console(NULL);
    if (echo_file)
    {
        (void)fclose(echo_file);
        echo_file = NULL;
    }
    if (out_file)
    {
        (void)fclose(out_file);
        out_file = NULL;
    }
    planc_outbt_note = NULL;
    planc_term_raw(0); /* the tty as it was                            */
    mon_shutdown();    /* the table of handlers is given back          */
    state = 2;
    cur_known = 0;
}

/* ---- the monitor call itself: CALLG number in segment 37B ----------------------------
 *
 * `count` operand addresses, as the CALLG instruction works them out. Leaves K and W1
 * as the monitor leaves them.
 */

/* Calls a HOST HANDLER serves (planc_mon_host_served): a linked-in extension library put
 * its own handler into ndmonlib's table (src/planc/runtime/planc_monx.c). For these the three
 * checks below (a stub in ndmonlib, "cannot be supplied", "not settled") do not apply:
 * they were made about ndmonlib's handler, and it is not the one that runs. */
enum
{
    HOST_SERVED_MAX = 512
};
static uint8_t host_served[HOST_SERVED_MAX];

void planc_mon_host_served(uint32_t number)
{
    if (number < HOST_SERVED_MAX)
    {
        host_served[number] = 1u;
    }
}

/* Calls ndmonlib can run but a native program cannot give what they need (review,
 * section 4, the rows marked "REFUSED: cannot be given"). The `case` values are the
 * call numbers in DECIMAL; the octal number, as the manuals write it, is in the
 * comment beside each (24 is 30B). This list and the review's table MUST STAY IN STEP: a call that
 * gets a handler in ndmonlib needing segments, an RT description or a command processor
 * has to be added here, or the program gets a made-up answer. */
static const char *cannot_supply(uint32_t number)
{
    switch (number)
    {
    case 24: /* 30B GetOwnRTAddress */
        return "it writes an RT description at address F8001000H, in segment 37B of an "
               "ND-500; a native program has no such segment and is no RT program";
    case 207: /* 317B ExecuteCommand */
        return "it runs a SINTRAN command; a native program has no command processor "
               "(ndmonlib would say it was done without doing anything)";
    case 266: /* 412B FileAsSegment */
    case 267: /* 413B FileNotAsSegment */
    case 270: /* 416B SaveND500Segment */
    case 274: /* 422B GetScratchSegment */
        return "it works on segments of the ND-500; a native program has one storage and "
               "no segments";
    default:
        return NULL;
    }
}

/* Calls where ndmonlib's answer is known to differ from what SINTRAN III gives, so that
 * the result would be wrong. OPEN DEFECT: BUGS.md H1. Do NOT take a call off this list
 * because a program needs it: a result that is known to be wrong is not handed to a
 * program. A call comes off when real SINTRAN (the nd100x + ND-5000 lane) has shown the
 * answer and ndmonlib gives it - then a test in tests/host/test_mon_binding.c holds the
 * call to the SINTRAN answer.
 * Taken off on 2026-11-30 with ndmonlib de96316, each with a test there: 22B, 24B, 162B,
 * 327B (function 3) (probes MC22, MC23, MC24, docs/measurements/moncalls-lane2-2026-11-30.md);
 * 21B, 13B, 36B and 307B (MC26, MC27, moncalls-lane2-break-2026-11-30.md).
 * Taken off with ndmonlib 430df6d: 66B and 313B, which count the bytes waiting on the
 * console in use (ndmonlib BUGS.md M7; MC23, MC26, MC27;
 * docs/measurements/moncalls-m7-122b-214b-2026-11-30.md).
 * Taken off with ndmonlib e6c1877: 122B, which answers from the device lists SINTRAN III
 * gave on the lane-2 pack and stops by name outside them (ndmonlib BUGS.md M2; probes MC28,
 * MC32, docs/measurements/moncalls-m8-2026-11-30.md); its test is test_settled_m8.
 * Taken off with ndmonlib 5f1b694: 214B GetUserName, whose three-argument form names a user
 * as SINTRAN III did on lane 2 (from the root's USERS.JSON); every other form, and a second
 * call in one program, stop by name inside ndmonlib (test_refused checks five arguments).
 * The tests of test_refused make each call below and check it is refused by name. */
static const char *not_settled(uint32_t number)
{
    switch (number)
    {
    default:
        return NULL;
    }
}

/* Stops the program unless ndmonlib can really carry out call `number`.
 * The registry is asked BEFORE the call is made because the dispatcher has no result
 * of its own for "only a stub": it sets K and break_requested and comes back (review
 * section 1, and N9). Asking first also means the program is stopped before #MON_P has
 * changed anything in its frame. The 234 / 45 / 17 / 172 split the tests hold the
 * registry to is in tests/host/test_mon_binding.c test_registry. */
void planc_mon_bind_check(uint32_t number)
{
    const MonRegistryEntry *entry;
    const char *why;

    cur_number = number; /* a refusal below names this call                */
    cur_known = 1;
    if (state == 0)
    {
        refuse("made before the runtime was started (planc_start was not called)");
    }
    if (state == 2)
    {
        refuse("made after the monitor library was shut down");
    }
    if (number < HOST_SERVED_MAX && host_served[number])
    {
        return; /* a host handler runs, not ndmonlib's          */
    }
    entry = mon_get_entry(number);
    if (!entry)
    {
        refuse("ndmonlib does not know a call with this number");
    }
    if (entry->status == MON_STATUS_NOT_IMPLEMENTED)
    {
        refuse("ndmonlib has only a stub for it; it is not in the host runtime");
    }
    why = cannot_supply(number);
    if (!why)
    {
        why = not_settled(number);
    }
    if (why)
    {
        refuse(why);
    }
}

void planc_mon_bind_call(uint32_t number, uint32_t count, const uint32_t *addr)
{
    static int cpu; /* handlers want a pointer that is not NULL
                                           (11B tests it); they never look inside       */
    MonContext ctx;
    uint32_t i;

    cur_number = number;
    cur_known = 1;
    planc_mon_bind_check(number);

    memset(&ctx, 0, sizeof ctx);
    ctx.cpu = &cpu;
    ctx.machine = NULL; /* only 317B hands it on, and 317B is refused   */
    ctx.mon_number = number;
    ctx.instruction_address = 0u; /* a native program has no code addresses;      */
    ctx.return_address = 0u;      /* both are used for the log and by 30B only    */
    ctx.arg_count = count;
    for (i = 0; i < count && i < MON_MAX_ARGS; i++)
    {
        ctx.arg_addresses[i] = addr[i];
    }
    ctx.read_word = cb_read_word;
    ctx.write_word = cb_write_word;
    ctx.read_halfword = cb_read_halfword;
    ctx.write_halfword = cb_write_halfword;
    ctx.read_byte = cb_read_byte;
    ctx.write_byte = cb_write_byte;
    ctx.read_phys_word = cb_read_phys_word;
    ctx.write_phys_word = cb_write_phys_word;
    ctx.read_phys_byte = cb_read_phys_byte;
    ctx.write_phys_byte = cb_write_phys_byte;
    ctx.set_k_flag = cb_set_k_flag;
    ctx.set_error_code = cb_set_error_code;
    ctx.set_i1 = cb_set_i1;
    ctx.get_i1 = cb_get_i1;
    ctx.get_instruction_count = cb_instruction_count;
    /* allocate_segment, connect_file_as_segment, writeback_file_segment and
     * release_file_segment stay NULL: the handlers test them, and the calls that need
     * them are refused above. */

    capture_out(number, count, addr); /* PLANC_MON_OUT_FILE, the bytes as passed (BUGS.md P40) */
    (void)mon_dispatch(&ctx); /* ADAPTER: "check flags instead" of the result */

    /* ADAPTER: "Place error code in W1 if error occurred": if (ctx.error_flag &&
     * ctx.error_code != 0) cpu->I[0] = (uint32_t)ctx.error_code. */
    if (ctx.error_flag && ctx.error_code != 0)
    {
        planc_w1 = (uint32_t)ctx.error_code;
    }

    /* ADAPTER, in its order: wait, halt, break. */
    if (ctx.wait_requested)
    {
        /* The handler found no input and wants the call made again later. The console
         * above waits inside con_available and gives the end of a file when standard
         * input has ended, so this only happens for logical device 0 (the command
         * buffer) read past its end - what SINTRAN III does there was not measured. A
         * native program says so and ends. */
        char why[160];
        snprintf(why, sizeof why,
                 "the program waits for input on logical device %" PRIu64 " and there is no "
                 "more input",
                 (uint64_t)ctx.wait_device);
        refuse(why);
    }
    if (ctx.halt_requested)
    {
        /* The handler of 0B has closed every file ("Background programs close all
         * files", MC) but does not delete scratch files; planc_mon_stop, from atexit,
         * deletes them first (review D12, 5.3). Exit status 0 whatever K or W1 hold. */
        if (number == 0u)
        { /* ExitFromProgram: "Terminates the program" (MC) */
            planc_terminal_flush();
            exit(0); /* planc_mon_stop runs from atexit              */
        }
        refuse(ctx.halt_reason ? ctx.halt_reason : "the monitor ended the program");
    }
    if (ctx.break_requested)
    {
        refuse("ndmonlib could not carry it out");
    }
    cur_known = 0;
}

/* Layer 1 (planc_monp.c) stops the program through this, naming the call it works on. */
void planc_mon_bind_refuse(int known, uint32_t number, const char *why)
{
    cur_known = known;
    cur_number = number;
    refuse(why);
}
