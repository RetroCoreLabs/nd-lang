/*
 * planc_rt.h - what C code made by the host back end (src/be-c/emit_c.c) needs from the
 * runtime library libplanc. Plain C99, nothing beyond the C library.
 *
 * Design: docs/host/design.md. Measured facts: docs/host/measurements.md ("HM n").
 * "ND5 n" is a line of the ND-500 Reference Manual ND-05.009.4, "RM n" a line of the
 * PLANC Reference Manual ND-60.117.5, "LIB name" the routine `name` of the real
 * PLANC-LIB-F00 as read from its machine code (docs/host/measurements.md section 5).
 *
 * WHY THESE C TYPES
 *   An ND-500 address, a W register and an INTEGER are 32 bits: uint32_t holds each of
 *   them exactly and its arithmetic wraps the way the machine's does. A value with a
 *   sign is only made where the sign matters (planc_s1/2/4 give an int32_t, which holds
 *   every 8, 16 and 32 bit value). `int` and `long` are never used for a PLANC value:
 *   their width is the host's.
 *
 * DECIDED BY THE OWNER (2026-10-12), not to be reopened here: the host runtime keeps the
 * ND-500's memory layout - one byte array, most significant byte first, 4-byte addresses
 * that are offsets - and the ND-500's integer sizes, on every host, and no host type
 * touches PLANC data directly. The inline functions below are the only door to the
 * array. The Windows tool chain is MinGW GCC (w64devkit), not MSVC; nothing here may
 * need more than C99 and the C library.
 */
#ifndef PLANC_RT_H
#define PLANC_RT_H

#include <stddef.h>
#include <stdint.h>

/* ---- the address space -------------------------------------------------------------- */

/* All storage a PLANC program can address. A PLANC address is an offset into it; it is
 * never a host pointer. Addresses from PLANC_FIRST_DATA up to planc_mem_top are valid.
 * The first 256 bytes hold nothing, so that NIL (0) is the address of nothing a program
 * declared, and a read or write there stops the program as a protect violation: on the
 * machine NIL and the addresses near it lie in segment 0, which is no part of a PLANC
 * domain, and SINTRAN III stops the program with PROTECT VIOLATION (lane 2, 2026-10-14:
 * BE19, BE41, BE42, ND01 - docs/measurements/lane2-2026-10-14.md; owner, PLAN.md B5).
 * Until 2026-10-15 they could be read and written, as under nd500x, which aliased
 * segment 0 onto segment 1 (BUGS.md H18). */
#define PLANC_FIRST_DATA 0x100u
extern uint8_t *planc_mem;
extern uint32_t planc_mem_top;

/* The registers a program can see across a call (ND5 chapter 2): W1 carries the
 * in-value, the out-value and the error value; W2 and W3 are parameters of two library
 * routines; TOS is the top of the stack in use; K is the flag an error exit sets. */
extern uint32_t planc_w1, planc_w2, planc_w3, planc_tos;
extern int planc_k;

/* Stops the program: an address outside the address space was used. On the ND-500 the
 * memory management system would stop the program there. */
void planc_bad_address(uint32_t addr, uint32_t bytes);

/* Stops the program as the machine does for a read or write below PLANC_FIRST_DATA: what
 * was printed is flushed, "PROTECT VIOLATION" and the address go to standard error, and
 * the exit status is PLANC_EXIT_PROTECT. */
#define PLANC_EXIT_PROTECT 4
void planc_protect_violation(uint32_t addr, uint32_t bytes);

/* Stops the program: a return through a slot that holds no return address. */
void planc_bad_return(uint32_t value);

static inline uint8_t *planc_at(uint32_t addr, uint32_t bytes)
{
    if (addr < PLANC_FIRST_DATA)
        planc_protect_violation(addr, bytes);
    if (addr >= planc_mem_top || planc_mem_top - addr < bytes)
        planc_bad_address(addr, bytes);
    return planc_mem + addr;
}

/* Load and store in the ND-500's byte order: the most significant byte lies first (ND5
 * 2604). A narrow load fills the rest with zeros (ND5 2718); a narrow store takes the
 * low bytes of the value. */
static inline uint32_t planc_ld1(uint32_t a) { return planc_at(a, 1)[0]; }

static inline uint32_t planc_ld2(uint32_t a)
{
    const uint8_t *p = planc_at(a, 2);
    return ((uint32_t)p[0] << 8) | p[1];
}

static inline uint32_t planc_ld4(uint32_t a)
{
    const uint8_t *p = planc_at(a, 4);
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static inline void planc_st1(uint32_t a, uint32_t v) { planc_at(a, 1)[0] = (uint8_t)(v & 0xFFu); }

static inline void planc_st2(uint32_t a, uint32_t v)
{
    uint8_t *p = planc_at(a, 2);
    p[0] = (uint8_t)((v >> 8) & 0xFFu);
    p[1] = (uint8_t)(v & 0xFFu);
}

static inline void planc_st4(uint32_t a, uint32_t v)
{
    uint8_t *p = planc_at(a, 4);
    p[0] = (uint8_t)((v >> 24) & 0xFFu);
    p[1] = (uint8_t)((v >> 16) & 0xFFu);
    p[2] = (uint8_t)((v >> 8) & 0xFFu);
    p[3] = (uint8_t)(v & 0xFFu);
}

/* The low 1, 2 or 4 bytes of a register without sign ... */
static inline uint32_t planc_z1(uint32_t v) { return v & 0xFFu; }
static inline uint32_t planc_z2(uint32_t v) { return v & 0xFFFFu; }
static inline uint32_t planc_z4(uint32_t v) { return v; }

/* ... and with sign. Written without a cast from an unsigned to a signed type of the
 * same width, whose result C leaves to the compiler for values above the largest
 * signed one. */
static inline int32_t planc_s1(uint32_t v) { return (int32_t)((v & 0xFFu) ^ 0x80u) - 0x80; }
static inline int32_t planc_s2(uint32_t v) { return (int32_t)((v & 0xFFFFu) ^ 0x8000u) - 0x8000; }

static inline int32_t planc_s4(uint32_t v)
{
    return (v & 0x80000000u) ? -(int32_t)(~v) - 1 : (int32_t)v;
}

/* One bit of a row of bits: bit 0 is the top bit of the first byte (CP 1.2; the data
 * type BI of ND5).
 *
 * THE INDEX IS A 32-BIT REGISTER WITH SIGN. Bit n lies in the byte at base + (n / 8
 * rounded toward minus infinity), and is bit (n - 8 * that) from the top of the byte: bit
 * -8 is the top bit of the byte in FRONT of base, bit -1 the lowest bit of that byte.
 * Measured on PLANC-500 G, tests/oracle/be PKA01 and PKA03: "BOOLEAN ARRAY PACKED :
 * pd(-8:7)" lies at 755B, every instruction names 756B(Wn) with the index as it stands,
 * and TRUE into pd(-8) and pd(-1) makes the byte at 755B 129.
 * Host types: n is a uint32_t that holds the register's 32 bits. The rounding is done
 * without a signed host shift (C leaves that to the compiler): the logical shift by 3,
 * and the three top bits set when the sign bit of n is set. The sum with base wraps in
 * 32 bits, as an ND-500 address does. Until 2026-10-13 the top bits were not set, so a
 * negative index reached an address far outside the storage; a member of a set never
 * has one. */
static inline uint32_t planc_bit_byte(uint32_t base, uint32_t n)
{
    return base + ((n >> 3) | ((n & 0x80000000u) ? 0xE0000000u : 0u));
}

static inline uint32_t planc_bit(uint32_t base, uint32_t n)
{
    return (planc_ld1(planc_bit_byte(base, n)) >> (7u - (n & 7u))) & 1u;
}

static inline void planc_bit_put(uint32_t base, uint32_t n, int one)
{
    uint32_t a = planc_bit_byte(base, n), mask = 0x80u >> (n & 7u), v = planc_ld1(a);
    planc_st1(a, one ? (v | mask) : (v & ~mask));
}


/* The byte loops of PLANC-500 G for sets (ND-500 layout): `bytes` bytes at a and b, byte i
 * of a set is the member numbers 8i to 8i+7 counted from the top bit. */
static inline uint32_t planc_setrel(uint32_t a, uint32_t b, uint32_t bytes, int op)
{
    uint32_t i, differs = 0, subset_ab = 1, subset_ba = 1;
    for (i = 0; i < bytes; i++) {
        uint32_t x = planc_ld1(a + i), y = planc_ld1(b + i);
        if (x != y)
            differs = 1;
        if ((x & y) != x)
            subset_ab = 0;                  /* a has a member that b has not */
        if ((x & y) != y)
            subset_ba = 0;
    }
    switch (op) {
    case 0:  return !differs;                       /* =                              */
    case 1:  return differs;                        /* ><                             */
    case 2:  return subset_ab;                      /* <=  a is a subset of b         */
    case 3:  return subset_ab && differs;           /* <                              */
    case 4:  return subset_ba;                      /* >=                             */
    default: return subset_ba && differs;           /* >                              */
    }
}

/* dst := a AND / OR / XOR b (op 0, 1, 2), or NOT a (op 3), byte by byte. */
static inline void planc_setop(uint32_t a, uint32_t b, uint32_t dst, uint32_t bytes, int op)
{
    uint32_t i, v;
    for (i = 0; i < bytes; i++) {
        v = planc_ld1(a + i);
        if (op == 3)
            v = ~v;
        else if (op == 0)
            v &= planc_ld1(b + i);
        else if (op == 1)
            v |= planc_ld1(b + i);
        else
            v ^= planc_ld1(b + i);
        planc_st1(dst + i, v);
    }
}

/* ---- arithmetic the machine does in one instruction (planc_arith.c) ------------------ */

/* `size` is 1, 2 or 4: the bytes of the data type (BY, H, W). The operands are the low
 * `size` bytes of a and b; the answer is a register, the rest of it zero. */
uint32_t planc_div(int size, uint32_t a, uint32_t b);   /* Xn / b (ND5 5850)            */
uint32_t planc_mod(int size, uint32_t a, uint32_t b);   /* Xn DIV4: the remainder       */
uint32_t planc_udiv(int size, uint32_t a, uint32_t b);  /* Wn UDIV: the quotient        */
uint32_t planc_umod(int size, uint32_t a, uint32_t b);  /* Wn UDIV: the remainder       */
uint32_t planc_ixi(int size, uint32_t i, uint32_t j);   /* Xn IXI i,j: i ** j           */
uint32_t planc_sha(int size, uint32_t v, uint32_t count);   /* X SHA v,count            */
uint32_t planc_shl(int size, uint32_t v, uint32_t count);   /* X SHL v,count            */
uint32_t planc_abs(int size, uint32_t v);               /* Xn ABS                       */

/* ---- storage and frames (planc_core.c) ------------------------------------------------ */

void planc_start(void);                                 /* before anything else         */
uint32_t planc_place(uint32_t bytes);                   /* room for the data of a module */
void planc_load(uint32_t addr, const uint8_t *image, uint32_t bytes);

void planc_bmove(uint32_t source, uint32_t target, uint32_t bytes);     /* BY BMOVE     */
void planc_smove(uint32_t source, uint32_t source_len, uint32_t target, uint32_t target_len);
void planc_sfill(uint32_t target, uint32_t target_len, uint32_t value); /* BYn SFILL    */
/* BY SCOPA with W1, W2 cleared: -1, 0 or 1 (source-1 smaller, equal, greater; unsigned)  */
int planc_scopa(uint32_t a, uint32_t alen, uint32_t b, uint32_t blen, uint32_t pad);
/* Hn SFILL, Wn SFILL: target_len in bytes, size 2 or 4                                  */
void planc_sfill_wide(uint32_t target, uint32_t target_len, uint32_t size, uint32_t value);

uint32_t planc_init(uint32_t bottom, uint32_t demand, uint32_t total);  /* INIT         */
uint32_t planc_ents(uint32_t pb, uint32_t demand, int has_operands);    /* ENTS         */
uint32_t planc_entm(uint32_t pb, uint32_t bottom, uint32_t demand, uint32_t total,
                    int has_operands);                                  /* ENTM         */

/* A routine as C code: it gets the frame of its caller. */
typedef void planc_routine(uint32_t pb);

uint32_t planc_routine_address(planc_routine *routine); /* "ADDR routine"               */
void planc_call_pointer(uint32_t address, uint32_t pb); /* CALLG pointer,0B             */

/* ---- the library routines the compiler calls (planc_io.c, planc_lib.c) ---------------- */

void planc_uti4(uint32_t pb);       /* #UTI4    OUTPUT of an integer                      */
void planc_utby(uint32_t pb);       /* #UTBY    OUTPUT of BYTES                           */
void planc_utbo(uint32_t pb);       /* #UTBO    OUTPUT of a BOOLEAN                       */
void planc_ini4(uint32_t pb);       /* #INI4    INPUT of an integer                       */
void planc_inby(uint32_t pb);       /* #INBY    INPUT of a text into BYTES                */
void planc_demand(uint32_t b);      /* #DEMAND  NEW type: storage from the stack          */
void planc_new(uint32_t pb);        /* #NEW     NEW type IN array                         */
void planc_dispose(uint32_t pb);    /* #DISPOSE                                           */
void planc_appd(uint32_t b);        /* #APPD    record APPEND head:link                   */
void planc_remv(uint32_t b);        /* #REMV    record REMOVE head:link                   */
/* #APPD and #REMV have NO error exit: a record already in the list (APPEND) or not in it
 * (REMOVE, an empty list too) ends the program with monitor call 0
 * (docs/measurements/backend-2026-10-11.md 1.13; planc_lib.c). #FATA prints "(HOST)" in
 * place of the code address: BUGS.md H2. #MON_P refuses seven calls: BUGS.md H1. */
void planc_fata(uint32_t pb);       /* #FATA    an ASSERT that did not hold               */
void planc_mon_p(uint32_t pb);      /* #MON_P   MONITOR_CALL                              */
void planc_leave(void);             /* CALL 37'0B,0B: monitor call 0, the program ends     */

/* For the runtime itself and its tests. */
void planc_stop(const char *why);                       /* message, then the program ends */
/* planc_outbt: one byte to the terminal, as the OUTPUT routines and the monitor's
 * console send it. Device 1 only; the byte 0 is not written and CR LF comes out as the
 * host's line end (planc_io.c). MONITOR_CALL(2B, ...) does not come here directly: it
 * goes through #MON_P and ndmonlib. */
void planc_outbt(uint32_t device, uint32_t byte);       /* monitor call 2B, OutByte       */
void planc_terminal_flush(void);
void planc_clock_start(void);                           /* called by planc_start        */
/* Tests only: every byte for device 1 is handed to `sink` in place of standard output. */
void planc_terminal_sink(void (*sink)(uint8_t byte));

#endif /* PLANC_RT_H */
