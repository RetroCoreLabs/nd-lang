/*
 * planc_rt.h - what C code made by the host back end (src/planc/be-c/emit_c.c) needs from the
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

/* -g: the types of the named views DATA and LOCALS that the C back end writes for a
 * debugger (src/planc/be-c/emit_c.c, "-g: the names a C debugger shows"). The ND-500 keeps its
 * numbers big-endian. GCC can mark a struct big-endian (scalar_storage_order, written as
 * DW_AT_endianity, which gdb reads), so there a member is a plain number and gdb shows the
 * value the ND-500 holds. clang has no such attribute (it ignores it with a warning,
 * -Wunknown-attributes, and writes no DW_AT_endianity); there a member is a struct of its
 * bytes in ND-500 order, never a number read in the wrong byte order, and the gdb
 * pretty-printer below shows that struct as the number. */
#if defined(__GNUC__) && !defined(__clang__)
#define PLANC_DBG_VIEW __attribute__((packed, scalar_storage_order("big-endian")))
typedef int32_t planc_dbg_i32;
typedef int16_t planc_dbg_i16;
typedef uint32_t planc_dbg_u32;
#else
#define PLANC_DBG_VIEW __attribute__((packed))
typedef struct
{
    uint8_t be[4]; /* big-endian: be[0] is the high byte */
} planc_dbg_i32;
typedef struct
{
    uint8_t be[2]; /* big-endian: be[0] is the high byte */
} planc_dbg_i16;
typedef struct
{
    uint8_t be[4]; /* big-endian: be[0] is the high byte */
} planc_dbg_u32;
/* So that gdb still shows these three as numbers, every ELF program carries a gdb
 * pretty-printer in its section .debug_gdb_scripts (gdb manual, "The .debug_gdb_scripts
 * section"; entry kind 4 = an inlined Python script). gdb runs it when it loads the program,
 * if the program's folder is in gdb's auto-load safe-path (gdb manual, "Security restriction
 * for auto-loading"; e.g. -iex "add-auto-load-safe-path DIR"). The printer reads be[] high
 * byte first and shows the number, signed for _i32 and _i16: the value the ND-500 holds, as
 * GCC's big-endian struct shows it. The memory layout is not changed. The section is "MS"
 * (strings, merged by the linker), so the copy in every file that includes this header
 * becomes one. A target without ELF (clang on macOS: Mach-O) gets no printer, and there the
 * debugger shows the bytes. */
#if defined(__ELF__)
__asm__(".pushsection \".debug_gdb_scripts\", \"MS\",%progbits,1\n"
        ".byte 4\n"
        ".ascii \"gdb.inlined-script.planc_dbg_view\\n\"\n"
        ".ascii \"import gdb\\n\"\n"
        ".ascii \"class PlancDbgBigEndian:\\n\"\n"
        ".ascii \"    def __init__(self, val, signed):\\n\"\n"
        ".ascii \"        self.val = val\\n\"\n"
        ".ascii \"        self.signed = signed\\n\"\n"
        ".ascii \"    def to_string(self):\\n\"\n"
        ".ascii \"        be = self.val['be']\\n\"\n"
        ".ascii \"        n = be.type.sizeof\\n\"\n"
        ".ascii \"        x = 0\\n\"\n"
        ".ascii \"        for i in range(n):\\n\"\n"
        ".ascii \"            x = (x << 8) | int(be[i])\\n\"\n"
        ".ascii \"        if self.signed and x >> (8 * n - 1):\\n\"\n"
        ".ascii \"            x -= 1 << (8 * n)\\n\"\n"
        ".ascii \"        return x\\n\"\n"
        ".ascii \"def planc_dbg_lookup(val):\\n\"\n"
        ".ascii \"    name = val.type.unqualified().name\\n\"\n"
        ".ascii \"    if name in ('planc_dbg_i32', 'planc_dbg_i16'):\\n\"\n"
        ".ascii \"        return PlancDbgBigEndian(val, True)\\n\"\n"
        ".ascii \"    if name == 'planc_dbg_u32':\\n\"\n"
        ".ascii \"        return PlancDbgBigEndian(val, False)\\n\"\n"
        ".ascii \"    return None\\n\"\n"
        ".ascii \"obj = gdb.current_objfile()\\n\"\n"
        ".ascii \"(obj.pretty_printers if obj is not None else gdb.pretty_printers)"
        ".append(planc_dbg_lookup)\\n\"\n"
        ".byte 0\n"
        ".popsection\n");
#endif
#endif

/* ---- the address space -------------------------------------------------------------- */

/* All storage a PLANC program can address. A PLANC address is an offset into it; it is
 * never a host pointer. Addresses from PLANC_FIRST_DATA up to planc_mem_top are valid.
 * The first 256 bytes hold nothing, so that NIL (0) is the address of nothing a program
 * declared. A read or write there stops the program as a protect violation: on the
 * machine NIL and the addresses near it lie in segment 0, outside the domain
 * (docs/measurements/lane2-2026-10-14.md section 2; BUGS.md H18). */
#define PLANC_FIRST_DATA 0x100u
extern uint8_t *planc_mem;
extern uint32_t planc_mem_top;

/* The registers a program can see across a call (ND5 chapter 2): W1 carries the
 * in-value, the out-value and the error value; W2 and W3 are parameters of two library
 * routines; TOS is the top of the stack in use; K is the flag an error exit sets. */
extern uint32_t planc_w1, planc_w2, planc_w3, planc_tos;
/** @brief Inline assembly: copies of W1..W4 (index 1 to 4) and the result of the last COMP2 or
 * TEST (src/planc/be-c/emit_c.c gen_asm). */
extern uint32_t planc_aw[5];
extern uint32_t planc_ac;
/* D1: the in-value and the out-value of a routine whose value is a REAL8 (the 64-bit word
 * of the ND-500 double, docs/measurements/real8-2026-10-19.md 3) */
extern uint64_t planc_d1;
extern int planc_k;

/**
 * @brief Stops the program: an address outside the address space was used. On the
 * ND-500 the memory management system would stop the program there. Does not return.
 * @param addr the first address used.
 * @param bytes how many bytes the program used there.
 */
void planc_bad_address(uint32_t addr, uint32_t bytes);

/* The exit status of a protect violation. */
#define PLANC_EXIT_PROTECT 4

/**
 * @brief Stops the program as the machine does for a read or write below
 * PLANC_FIRST_DATA: what was printed is flushed, "PROTECT VIOLATION" and the address go
 * to standard error, and the exit status is PLANC_EXIT_PROTECT. Does not return.
 * @param addr the first address used.
 * @param bytes how many bytes the program used there.
 */
void planc_protect_violation(uint32_t addr, uint32_t bytes);

/**
 * @brief Stops the program: a return through a slot that holds no return address. Does
 * not return.
 * @param value what the slot held.
 */
void planc_bad_return(uint32_t value);

static inline uint8_t *planc_at(uint32_t addr, uint32_t bytes)
{
    if (addr < PLANC_FIRST_DATA)
    {
        planc_protect_violation(addr, bytes);
    }
    if (addr >= planc_mem_top || planc_mem_top - addr < bytes)
    {
        planc_bad_address(addr, bytes);
    }
    return planc_mem + addr;
}

/* Load and store in the ND-500's byte order: the most significant byte lies first (ND5
 * 2604). A narrow load fills the rest with zeros (ND5 2718); a narrow store takes the
 * low bytes of the value. */
static inline uint32_t planc_ld1(uint32_t a)
{
    return planc_at(a, 1)[0];
}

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

static inline void planc_st1(uint32_t a, uint32_t v)
{
    planc_at(a, 1)[0] = (uint8_t)(v & 0xFFu);
}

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

/* Eight bytes, the high word first: a REAL8 in memory is the two words of the ND-500 double
 * (ND-05.009.4 7.2.6), the word with the sign and the exponent at the lower address
 * (docs/measurements/real8-2026-10-19.md 4: "the eight bytes of the double, high word
 * first"). */
static inline uint64_t planc_ld8(uint32_t a)
{
    return ((uint64_t)planc_ld4(a) << 32) | planc_ld4(a + 4u);
}

static inline void planc_st8(uint32_t a, uint64_t v)
{
    planc_st4(a, (uint32_t)(v >> 32));
    planc_st4(a + 4u, (uint32_t)(v & 0xFFFFFFFFu));
}

/* The low 1, 2 or 4 bytes of a register without sign ... */
static inline uint32_t planc_z1(uint32_t v)
{
    return v & 0xFFu;
}
static inline uint32_t planc_z2(uint32_t v)
{
    return v & 0xFFFFu;
}
static inline uint32_t planc_z4(uint32_t v)
{
    return v;
}

/* ... and with sign. Written without a cast from an unsigned to a signed type of the
 * same width, whose result C leaves to the compiler for values above the largest
 * signed one. */
static inline int32_t planc_s1(uint32_t v)
{
    return (int32_t)((v & 0xFFu) ^ 0x80u) - 0x80;
}
static inline int32_t planc_s2(uint32_t v)
{
    return (int32_t)((v & 0xFFFFu) ^ 0x8000u) - 0x8000;
}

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
    uint32_t a = planc_bit_byte(base, n);
    uint32_t mask = 0x80u >> (n & 7u);
    uint32_t v = planc_ld1(a);
    planc_st1(a, one ? (v | mask) : (v & ~mask));
}


/* The byte loops of PLANC-500 G for sets (ND-500 layout): `bytes` bytes at a and b, byte i
 * of a set is the member numbers 8i to 8i+7 counted from the top bit. */
static inline uint32_t planc_setrel(uint32_t a, uint32_t b, uint32_t bytes, int op)
{
    uint32_t i;
    uint32_t differs = 0;
    uint32_t subset_ab = 1;
    uint32_t subset_ba = 1;
    for (i = 0; i < bytes; i++)
    {
        uint32_t x = planc_ld1(a + i);
        uint32_t y = planc_ld1(b + i);
        if (x != y)
        {
            differs = 1;
        }
        if ((x & y) != x)
        {
            subset_ab = 0; /* a has a member that b has not */
        }
        if ((x & y) != y)
        {
            subset_ba = 0;
        }
    }
    switch (op)
    {
    case 0:
        return !differs; /* =                              */
    case 1:
        return differs; /* ><                             */
    case 2:
        return subset_ab; /* <=  a is a subset of b         */
    case 3:
        return subset_ab && differs; /* <                              */
    case 4:
        return subset_ba; /* >=                             */
    default:
        return subset_ba && differs; /* >                              */
    }
}

/* dst := a AND / OR / XOR b (op 0, 1, 2), or NOT a (op 3), byte by byte. */
static inline void planc_setop(uint32_t a, uint32_t b, uint32_t dst, uint32_t bytes, int op)
{
    uint32_t i;
    uint32_t v;
    for (i = 0; i < bytes; i++)
    {
        v = planc_ld1(a + i);
        if (op == 3)
        {
            v = ~v;
        }
        else if (op == 0)
        {
            v &= planc_ld1(b + i);
        }
        else if (op == 1)
        {
            v |= planc_ld1(b + i);
        }
        else
        {
            v ^= planc_ld1(b + i);
        }
        planc_st1(dst + i, v);
    }
}

/* ---- arithmetic the machine does in one instruction (planc_arith.c) ------------------ */

/* `size` is 1, 2 or 4: the bytes of the data type (BY, H, W). The operands are the low
 * `size` bytes of a and b; the answer is a register, the rest of it zero. */

/**
 * @brief Xn / b (ND5 5850): divide with sign, the quotient cut towards 0.
 * @param size the bytes of the data type: 1, 2 or 4.
 * @param a the dividend (its low `size` bytes).
 * @param b the divisor (its low `size` bytes).
 * @return the quotient as a register.
 */
uint32_t planc_div(int size, uint32_t a, uint32_t b);

/**
 * @brief Xn DIV4: the remainder, with the sign of the dividend.
 * @param size the bytes of the data type: 1, 2 or 4.
 * @param a the dividend (its low `size` bytes).
 * @param b the divisor (its low `size` bytes).
 * @return the remainder as a register.
 */
uint32_t planc_mod(int size, uint32_t a, uint32_t b);

/**
 * @brief Wn UDIV: the quotient of two numbers without sign. The answer is a whole word
 * and is not cut to `size` (planc_arith.c).
 * @param size the bytes of the data type: 1, 2 or 4.
 * @param a the dividend (its low `size` bytes).
 * @param b the divisor (its low `size` bytes).
 * @return the quotient as a register.
 */
uint32_t planc_udiv(int size, uint32_t a, uint32_t b);

/**
 * @brief Wn UDIV: the remainder of two numbers without sign.
 * @param size the bytes of the data type: 1, 2 or 4.
 * @param a the dividend (its low `size` bytes).
 * @param b the divisor (its low `size` bytes).
 * @return the remainder as a register.
 */
uint32_t planc_umod(int size, uint32_t a, uint32_t b);

/**
 * @brief Xn IXI i,j: i ** j.
 * @param size the bytes of the data type: 1, 2 or 4.
 * @param i the base (its low `size` bytes).
 * @param j the exponent (its low `size` bytes).
 * @return the power as a register.
 */
uint32_t planc_ixi(int size, uint32_t i, uint32_t j);

/**
 * @brief X SHA v,count: arithmetic shift. Right: the sign fills from the top.
 * @param size the bytes of the data type: 1, 2 or 4.
 * @param v the value (its low `size` bytes).
 * @param count the shift count; only its low byte counts, as a signed number: positive
 *        shifts left, negative shifts right.
 * @return the shifted value as a register.
 */
uint32_t planc_sha(int size, uint32_t v, uint32_t count);

/**
 * @brief X SHL v,count: logical shift; zeros come in at either end.
 * @param size the bytes of the data type: 1, 2 or 4.
 * @param v the value (its low `size` bytes).
 * @param count the shift count, a signed byte: positive shifts left, negative shifts
 *        right.
 * @return the shifted value as a register.
 */
uint32_t planc_shl(int size, uint32_t v, uint32_t count);

/**
 * @brief Xn ABS: the absolute value.
 * @param size the bytes of the data type: 1, 2 or 4.
 * @param v the value (its low `size` bytes).
 * @return the absolute value as a register.
 */
uint32_t planc_abs(int size, uint32_t v);

/* ---- storage and frames (planc_core.c) ------------------------------------------------ */

/** @brief Before anything else: makes the byte array and starts the monitor library. */
void planc_start(void);

/**
 * @brief Room for the data of one module, zero-filled, on a multiple of four.
 * @param bytes the size of the data.
 * @return the PLANC address of the room.
 */
uint32_t planc_place(uint32_t bytes);

/**
 * @brief Copies bytes into the byte array.
 * @param addr the PLANC address to copy to.
 * @param image the bytes to copy.
 * @param bytes how many bytes.
 */
void planc_load(uint32_t addr, const uint8_t *image, uint32_t bytes);

/**
 * @brief BY BMOVE source,target,m: moves bytes; overlap is taken care of.
 * @param source the PLANC address to move from.
 * @param target the PLANC address to move to.
 * @param bytes how many bytes.
 */
void planc_bmove(uint32_t source, uint32_t target, uint32_t bytes);

/**
 * @brief BY SMOVE: moves elements until the end of the source or the target is full;
 * overlap is taken care of, nothing is filled up after a short source. Sets planc_k
 * to 1 when the target was full first, to 0 otherwise.
 * @param source the PLANC address of the source.
 * @param source_len the bytes of the source.
 * @param target the PLANC address of the target.
 * @param target_len the bytes of the target.
 */
void planc_smove(uint32_t source, uint32_t source_len, uint32_t target, uint32_t target_len);

/**
 * @brief BYn SFILL: the low byte of the value goes into every byte of the target. Sets
 * planc_k to 1.
 * @param target the PLANC address of the target.
 * @param target_len the bytes of the target.
 * @param value the register; its low byte is used.
 */
void planc_sfill(uint32_t target, uint32_t target_len, uint32_t value);

/**
 * @brief BY SCOPA with W1, W2 cleared: compares two strings without sign; the shorter
 * one goes on as pad bytes.
 * @param a the PLANC address of the first string.
 * @param alen the bytes of the first string.
 * @param b the PLANC address of the second string.
 * @param blen the bytes of the second string.
 * @param pad the pad byte (the low byte of the register).
 * @return -1 when the first string is smaller, 0 when they are equal, 1 when it is
 *         greater.
 */
int planc_scopa(uint32_t a, uint32_t alen, uint32_t b, uint32_t blen, uint32_t pad);

/**
 * @brief Hn SFILL, Wn SFILL: the value goes into every halfword or word of the target.
 * Sets planc_k to 1.
 * @param target the PLANC address of the target.
 * @param target_len the bytes of the target.
 * @param size 2 or 4: the bytes of one element.
 * @param value the value to store.
 */
void planc_sfill_wide(uint32_t target, uint32_t target_len, uint32_t size, uint32_t value);

/**
 * @brief INIT: starts the stack of the main program.
 * @param bottom the PLANC address of the stack array.
 * @param demand the bytes the frame of the main program needs.
 * @param total the size of the stack.
 * @return the new frame (bottom).
 */
uint32_t planc_init(uint32_t bottom, uint32_t demand, uint32_t total);

/**
 * @brief ENTS: makes the frame of a called routine.
 * @param pb the frame of the caller.
 * @param demand the bytes the new frame needs.
 * @param has_operands not 0 when the caller's code has put the count and addresses of
 *        operands where the new frame lies (STANDARD routines, #MON_P).
 * @return the new frame.
 */
uint32_t planc_ents(uint32_t pb, uint32_t demand, int has_operands);

/**
 * @brief ENTM: makes a frame on a new stack.
 * @param pb the frame of the caller.
 * @param bottom the PLANC address of the new stack.
 * @param demand the bytes the new frame needs.
 * @param total the size of the new stack.
 * @param has_operands not 0 when the caller's code has left operands to copy.
 * @return the new frame (bottom).
 */
uint32_t planc_entm(uint32_t pb, uint32_t bottom, uint32_t demand, uint32_t total,
                    int has_operands);

/* A routine as C code: it gets the frame of its caller. */
typedef void planc_routine(uint32_t pb);

/**
 * @brief "ADDR routine": the number that stands for a routine in a PLANC address. The
 * same routine always gets the same number; it is never 0.
 * @param routine the routine.
 * @return the number.
 */
uint32_t planc_routine_address(planc_routine *routine);

/**
 * @brief CALLG pointer,0B: calls the routine that a number from planc_routine_address
 * stands for.
 * @param address the number.
 * @param pb the frame of the caller.
 */
void planc_call_pointer(uint32_t address, uint32_t pb);

/* ---- the library routines the compiler calls (planc_io.c, planc_lib.c) ---------------- */

/* Each takes the frame of the caller in `pb`; the values are in the frame and in the
 * registers as the real PLANC-LIB routine of the same name takes them. */

/** @brief #UTI4: OUTPUT of an integer. @param pb the frame of the caller. */
void planc_uti4(uint32_t pb);
/** @brief #UTBY: OUTPUT of BYTES. @param pb the frame of the caller. */
void planc_utby(uint32_t pb);
/** @brief #UTBO: OUTPUT of a BOOLEAN. @param pb the frame of the caller. */
void planc_utbo(uint32_t pb);
/** @brief #INI4: INPUT of an integer. @param pb the frame of the caller. */
void planc_ini4(uint32_t pb);
/** @brief #INBY: INPUT of a text into BYTES. @param pb the frame of the caller. */
void planc_inby(uint32_t pb);
/** @brief #DEMAND: NEW type, storage from the stack. @param b the frame of the routine
 * that called it. */
void planc_demand(uint32_t b);
/** @brief #NEW: NEW type IN array. @param pb the frame of the caller. */
void planc_new(uint32_t pb);
/** @brief #DISPOSE. @param pb the frame of the caller. */
void planc_dispose(uint32_t pb);
/**
 * @brief #APPD: record APPEND head:link. There is NO error exit: a record already in
 * the list ends the program with monitor call 0 (docs/measurements/backend-2026-10-11.md
 * 1.13; planc_lib.c).
 * @param b the frame of the caller.
 */
void planc_appd(uint32_t b);
/**
 * @brief #REMV: record REMOVE head:link. There is NO error exit: a record that is not in
 * the list (an empty list too) ends the program with monitor call 0.
 * @param b the frame of the caller.
 */
void planc_remv(uint32_t b);
/**
 * @brief #FATA: an ASSERT that did not hold. Prints "(HOST)" in place of the code
 * address: BUGS.md H2. Does not return.
 * @param pb the frame of the caller.
 */
void planc_fata(uint32_t pb);
/**
 * @brief #MON_P: MONITOR_CALL. Refuses seven calls: BUGS.md H1.
 * @param pb the frame of the caller.
 */
void planc_mon_p(uint32_t pb);
/** @brief CALL 37'0B,0B: monitor call 0, the program ends. Does not return. */
void planc_leave(void);

/* ---- REAL: the ND-500's own floating point (planc_real.c) ---------------------------------
 * A REAL is the 32-bit float word of the ND-500 (manual ND-05.009.4 7.2.5): sign, 9-bit
 * exponent with bias 256, 22 stored mantissa bits. A REAL8 and the double of the output
 * routine are the 64-bit form (7.2.6). These are NOT IEEE numbers and no host float is
 * used. Each routine takes and gives the raw bits; `dbl` is 0 for the single, 1 for the
 * double. Rounding is the rule of 7.2.7, overflow gives the largest value, underflow zero,
 * division by zero the largest value with the sign of the dividend (6.5.1). */
uint64_t planc_fx_add(uint64_t a, uint64_t b, int dbl);
uint64_t planc_fx_sub(uint64_t a, uint64_t b, int dbl); /* a - b */
uint64_t planc_fx_mul(uint64_t a, uint64_t b, int dbl);
uint64_t planc_fx_div(uint64_t a, uint64_t b, int dbl); /* a / b */
uint64_t planc_fx_neg(uint64_t a, int dbl);
uint64_t planc_fx_abs(uint64_t a, int dbl);
/** @brief Compares two floats as numbers: below 0, 0 or above 0 (an exponent field of 0 is
 * zero whatever the sign and mantissa say, 7.2.5). */
int planc_fx_cmp(uint64_t a, uint64_t b, int dbl);
/** @brief W FCONV / W DCONV (round 0: the result is not rounded, 15.2) and the CONR forms
 * (round 1, 15.3). */
uint64_t planc_fx_from_int(int32_t v, int dbl, int round);
/** @brief F WCONV / D WCONV: the fraction is dropped. *over is set when the number does not
 * fit a word with a sign; the low 32 bits are then given (integer overflow, no trap). */
uint32_t planc_fx_to_int(uint64_t a, int dbl, int *over);
/** @brief F DCONV: a single as a double (exact). */
uint64_t planc_fx_to_double(uint32_t f);
/** @brief D FCONV (round 0) and D FCONR (round 1). */
uint32_t planc_fx_to_float(uint64_t d, int round);

/* The REAL (single) forms the compiled code calls. */
uint32_t planc_f_add(uint32_t a, uint32_t b);
uint32_t planc_f_sub(uint32_t a, uint32_t b);
uint32_t planc_f_mul(uint32_t a, uint32_t b);
uint32_t planc_f_div(uint32_t a, uint32_t b);
uint32_t planc_f_neg(uint32_t a);
uint32_t planc_f_abs(uint32_t a);
/** @brief a cmp b as a number: below 0, 0, above 0. */
int planc_f_cmp(uint32_t a, uint32_t b);
/** @brief The float word of a whole number of `size` bytes with its sign (1, 2 or 4):
 * "i CONVERT REAL". */
uint32_t planc_f_from_int(int size, uint32_t v);
/** @brief "r CONVERT INTEGER" into `size` bytes: the fraction dropped, the register is the
 * value cut to `size` bytes with the rest zero. */
uint32_t planc_f_to_int(int size, uint32_t f);
/** @brief F AXI, r ** n: the value only where ND5 12.1 settles it (n = 0, r = 0 with n above
 * 0, an exact power); every other case stops the program by name (BUGS.md H21 item 2). */
uint32_t planc_f_axi(uint32_t a, int32_t n);
/** @brief D AXI, r ** n on a REAL8: the same cases as planc_f_axi (ND5 12.1 gives F AXI and
 * D AXI one rule) with the 55 significant bits of the double; the rest stops by name. */
uint64_t planc_d_axi(uint64_t a, int32_t n);

/* The REAL8 (double, 64 bits: sign, 9-bit exponent, 54 stored mantissa bits, 7.2.6) forms
 * the compiled code calls: the D instructions. The value is the raw 64-bit word, never a
 * host double (53 bits: two bits short of the 55 significant bits of the ND-500 double). */
uint64_t planc_d_add(uint64_t a, uint64_t b); /* D ADD2, Dn + */
uint64_t planc_d_sub(uint64_t a, uint64_t b); /* D SUB2, Dn - : a - b */
uint64_t planc_d_mul(uint64_t a, uint64_t b); /* D MUL2, Dn * */
uint64_t planc_d_div(uint64_t a, uint64_t b); /* D DIV2, Dn / : a / b */
uint64_t planc_d_neg(uint64_t a);             /* Dn NEG */
uint64_t planc_d_abs(uint64_t a);             /* Dn ABS */
/** @brief D COMP2, Dn COMP: below 0, 0, above 0. */
int planc_d_cmp(uint64_t a, uint64_t b);
/** @brief W DCONV / H DCONV / BY DCONV: a whole number of `size` bytes with its sign as a
 * double, not rounded (15.2; every 32-bit number fits the 55 significant bits exactly). */
uint64_t planc_d_from_int(int size, uint32_t v);
/** @brief D WCONV / D HCONV / D BYCONV into `size` bytes: the fraction dropped; a double that
 * does not fit stops the program (15.2 names no value, as planc_f_to_int). */
uint32_t planc_d_to_int(int size, uint64_t d);
/** @brief F DCONV: the REAL as a REAL8, exact. */
uint64_t planc_d_from_f(uint32_t f);
/** @brief D FCONR: the REAL8 as a REAL, rounded by 7.2.7 at the bit after the 23rd
 * significant bit (15.3). */
uint32_t planc_d_to_f(uint64_t d);

/* ---- REAL as the PC's IEEE floating point: the compile-time switch -DPLANC_REAL_IEEE ------
 * (src/planc/runtime/planc_real_ieee.inc; owner 2026-12-04, docs/snx-format.md). Without it a REAL is
 * the ND-500's float word as above; with it a REAL is an IEEE single and a REAL8 an IEEE
 * double, and the planc_f_* and planc_d_* forms above are the host's float operations.
 * planc_f_k / planc_d_k turn a constant the compiler wrote as ND bits into the REAL of the
 * build. The conversions below are built in both choices. */
#if defined(PLANC_REAL_IEEE)
uint32_t planc_f_k(uint32_t nd);
uint64_t planc_d_k(uint64_t nd);
/** @brief #UTRE's operand, an IEEE single, as the ND double; stops on an infinity or NaN. */
uint64_t planc_real_out_value(uint32_t ieee);
/** @brief #INRE's result, an ND double, as an IEEE single rounded once. */
uint32_t planc_real_in_value(uint64_t nd);
#else
#define planc_f_k(nd) ((uint32_t)(nd))
#define planc_d_k(nd) ((uint64_t)(nd))
#endif
/** @brief ND bits (dbl 0 single, 1 double) as IEEE single bits, rounded once to nearest
 * even; *ok 0 outside the normal range of an IEEE single. */
uint32_t planc_real_ieee_f_of_nd(uint64_t nd, int dbl, int *ok);
/** @brief ND bits as IEEE double bits, rounded once to nearest even; *ok as above. */
uint64_t planc_real_ieee_d_of_nd(uint64_t nd, int dbl, int *ok);
/** @brief IEEE double bits as the ND double, exactly. 0 for an infinity, a NaN or a value
 * outside the ND double's range. */
int planc_real_nd_of_ieee_d(uint64_t w, uint64_t *nd);

/** @brief #UTRE: OUTPUT of a REAL. @param pb the frame of the caller. */
void planc_utre(uint32_t pb);

/**
 * @brief The field of a value that does not fit: one blank and width - 1 asterisks (LIB
 * #ERROR, planc_io.c). @param dev the device. @param width the field width.
 * @return the number of characters written.
 */
uint32_t planc_star_field(uint32_t dev, uint32_t width);

/**
 * @brief The body of #UTRE (planc_real_out.c): writes a double, given as the two words the
 * routine reads, in the format letter F, E or D.
 * @param dev the device. @param letter the format letter. @param width the width after it.
 * @param decimals the number after the point. @param hi the high word of the double (the
 * REAL). @param lo the low word. @param count gets the number of characters written.
 * @return 0 when the routine leaves with K set, else 1.
 */
int planc_real_out(uint32_t dev, uint32_t letter, uint32_t width, uint32_t decimals, uint32_t hi,
                   uint32_t lo, uint32_t *count);

/**
 * @brief #INRE - INPUT(device, format, REAL) (planc_io.c, the body in planc_real_in.c).
 * @param pb the caller's B; the block is at its B.10B as for OUTPUT. The double read goes
 * into the value slot R.44B (the REAL is its high word), W1 is the number of bytes read.
 */
void planc_inre(uint32_t pb);

/**
 * @brief The body of #INRE (planc_real_in.c, U 0817 to 09AB of probe RX03's domain).
 * @param dev the device. @param width the field width (16 when the format gives none).
 * @param inbyt the byte reader of U 0E73 (planc_lib_inbyt; a unit test gives its own).
 * @param hi gets the high word of the double. @param lo gets its low word.
 * @param w1 gets W1: the bytes read, or with K the character the routine stopped at.
 * @return 1 normal, 0 K set by the routine's own test, -1 K from the monitor call.
 */
int planc_real_in(uint32_t dev, uint32_t width, int (*inbyt)(uint32_t), uint32_t *hi, uint32_t *lo,
                  uint32_t *w1);

/** @brief One byte for #INRE (U 0E73): #INBYT of planc_io.c; -1 with planc_k set. */
int planc_lib_inbyt(uint32_t dev);

/**
 * @brief The 64-bit number high:low times ten (#UTRE U 0C01, #INRE U 0F55: the same code).
 * @return 0 where the routine leaves with RETK (the product does not fit 64 bits), else 1.
 */
int planc_real_mul10(uint32_t *h, uint32_t *l);

/** @brief The library's powers of ten 10**0 to 10**76 as doubles (#UTRE data 069C of RL12,
 * #INRE data 05FC of RX03). */
extern const uint64_t planc_real_pow10[77];

/* For the runtime itself and its tests. */

/**
 * @brief Prints a message on standard error, then ends the program with status 3.
 * @param why the message. Does not return.
 */
void planc_stop(const char *why);

/**
 * @brief The runtime's own snprintf for its messages (planc_fmt.c): %s, %u, %X, %o and %%
 * only, each number an `unsigned`. Writes at most `size` bytes with the closing 0 and
 * gives the length the whole text needs. Any other conversion stops the program.
 */
size_t planc_format(char *text, size_t size, const char *format, ...);

/**
 * @brief One byte to the terminal, as the OUTPUT routines and the monitor's console send
 * it (monitor call 2B, OutByte). Device 1 only; the byte 0 is not written and CR LF comes
 * out as the host's line end (planc_io.c). MONITOR_CALL(2B, ...) does not come here
 * directly: it goes through #MON_P and ndmonlib.
 * @param device the logical device number.
 * @param byte the byte to send.
 */
void planc_outbt(uint32_t device, uint32_t byte);
/* Called with every byte an OUTPUT routine sends to device 1, before the terminal rules (the 0
 * drop, the CR rule) apply; NULL: not called. The real library makes monitor call 2B for each of
 * these bytes, so planc_mon_ndmon.c sets it to record them with the bytes of the monitor calls
 * (PLANC_MON_OUT_FILE, BUGS.md P40). */
extern void (*planc_outbt_note)(uint8_t byte);

/** @brief Sends a carriage return that is held back, and flushes standard output. */
void planc_terminal_flush(void);

/** @brief Starts the monitor library; called by planc_start. */
void planc_clock_start(void);

/**
 * @brief Tests only: every byte for device 1 is handed to `sink` in place of standard
 * output.
 * @param sink the function that gets each byte.
 */
void planc_terminal_sink(void (*sink)(uint8_t byte));

#endif /* PLANC_RT_H */
