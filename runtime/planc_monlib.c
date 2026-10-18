/*
 * planc_monlib.c - the monitor call ROUTINES of the PLANC runtime: MON1, MON2, MON3, ...
 * MN113, MN117, MN120 (ND-60.117.5, appendix E "Using SINTRAN monitor calls", section 0.2).
 *
 * WHAT THEY ARE
 *   A PLANC program that declares  IMPORT (ROUTINE VOID, BYTE (INTEGER) : MON1)  calls
 *   a library routine named MON1. On the ND machines the linker takes it from the
 *   Monitor Call Package (MON-CALL-LIB-A00 for the ND-500, MON-CALL-1B-A00 for the
 *   ND-100). The routine makes monitor call 1B (INBT) with the parameters of the manual.
 *   The chat client and server (NDInsight, SINTRAN/XMSG/SINTRAN-CHAT) call 20 of them.
 *
 * HOW THEY ARE DONE HERE
 *   Every routine is `MONITOR_CALL(number, parameters)` written out: it builds the
 *   operands the compiler would have passed to #MON_P and calls planc_mon_call(), the
 *   host form of #MON_P (planc_mon_ndmon.c). So a MONn routine goes through the same
 *   two layers as MONITOR_CALL: #MON_P's table of shapes, then ndmonlib. A call that
 *   ndmonlib has only a stub for STOPS THE PROGRAM with a message that names it
 *   (planc_mon_ndmon.c "RULES A LATER CHANGE MUST KEEP"); no routine here answers with
 *   a made-up value.
 *
 * WHAT IS READ AND WHAT IS NOT (the honest part: verify first, never assume)
 *   Read: the signatures, from ND-60.117.5 appendix E; the order and meaning of the
 *   monitor call's own parameters, from the handler of ndmonlib for that call (its
 *   header gives the manual's list, SINTRAN III Monitor Calls ND-860228.2).
 *   NOT read: the machine code of the real MONn routines. They live in
 *   MON-CALL-LIB-A00:NRF, which is not on this machine (only COBOL-85-LIB, which holds
 *   copies, is). Whether the real MON1 goes through #MON_P or makes the CALLG itself is
 *   therefore NOT known. What a program can see is the same either way - the out-value,
 *   W1 and K - and that is what these routines give. If the real routines differ in
 *   something a program can see (the frame they leave, the register they leave behind),
 *   that is a defect of this file and goes into BUGS.md H6.
 *
 * NUMBERS: the routine name is OCTAL (MON50 is monitor call 50B = 40 decimal); the
 * `number` below is decimal, as #MON_P and ndmonlib count.
 *
 * THE FRAME. The compiled caller has put the parameters at R+20 on, R = B.10B of its own
 * frame, four bytes for a value, twelve for a BYTES or ARRAY parameter (the address of
 * element 0, the lowest index, the highest index - docs/host/design.md). The in-value of
 * a routine that has one (MON2) is in W1. The out-value goes back in W1 with K clear;
 * an error leaves K set with the error code in W1, as every library routine does.
 */
#include "planc_monlib.h"
#include "planc_mon_ndmon.h"
#include "planc_rt.h"

/* What one operand of the monitor call is made of. */
enum monn_operand
{
    MO_END = 0, /* no more operands                                               */
    MO_VALUE,   /* a one-word parameter of the routine: operand = its address     */
    MO_RESULT,  /* a word the monitor writes: operand = a cell of the frame; the
                       routine's out-value is read from it afterwards                  */
    MO_INVALUE, /* the in-value of the routine (W1 at entry), put in a cell       */
    MO_ARRAY,   /* an ARRAY or BYTES parameter given to the monitor as the address
                       of its first element (one operand, #MON_P shape S)             */
    MO_TEXT     /* a BYTES parameter given to #MON_P as a text: the three words
                       (address, lowest, highest) are passed on as they are           */
};

/* The offsets of the cells of the frame of a MONn routine, behind its parameters. A
 * routine has at most 6 parameters of 12 bytes, so 20 + 72 = 92 is the largest end. */
enum monn_frame
{
    MF_DEMAND = 0x80,  /* ENTS demand: the next frame starts here                */
    MF_NUMBER = 0x60,  /* the cell that holds the call number                    */
    MF_RESULT = 0x64,  /* the cell for MO_RESULT                                 */
    MF_INVALUE = 0x68, /* the cell for MO_INVALUE                                */
    MF_PARAMS = 20     /* B.24B: the first parameter                             */
};

/* How the routine's out-value is given back. */
enum monn_out
{
    OUT_NONE = 0, /* VOID                                                   */
    OUT_BYTE,     /* BYTE: the low 8 bits of the result cell                */
    OUT_WORD      /* INTEGER, INTEGER4: the whole cell                      */
};

enum
{
    MONN_MAX_OPERANDS = 6
};

typedef struct
{
    uint8_t kind; /* enum monn_operand                                   */
    uint8_t at;   /* byte offset of the parameter behind B.24B           */
} monn_op;

typedef struct
{
    uint32_t number; /* monitor call, decimal                  */
    enum monn_out out;
    monn_op operands[MONN_MAX_OPERANDS]; /* MO_END after the last                  */
} monn_def;

/* The routine `def` called with the frame `pb` of its caller. */
static void monn(uint32_t pb, const monn_def *def)
{
    uint32_t in_value = planc_w1; /* the caller put the in-value in W1      */
    uint32_t b = planc_ents(pb, MF_DEMAND, 0);
    uint32_t r; /* the frame the call of #MON_P gets      */
    uint32_t n = 0;
    uint32_t i;

    planc_st4(b + MF_NUMBER, def->number);
    planc_st4(b + MF_RESULT, 0u);
    planc_st4(b + MF_INVALUE, in_value);
    r = planc_ld4(b + 8u);
    /* the operand list: the number first, then one address for each operand; where the
     * CALL instruction of the ND-500 puts them (B.20B is the count, B.24B the first) */
    planc_st4(r + 20u, b + MF_NUMBER);
    for (i = 0; i < MONN_MAX_OPERANDS && def->operands[i].kind != MO_END; i++)
    {
        uint32_t at = r + 24u + (4u * n);
        uint32_t param = b + MF_PARAMS + def->operands[i].at;
        switch (def->operands[i].kind)
        {
        case MO_VALUE:
            planc_st4(at, param);
            n++;
            break;
        case MO_RESULT:
            planc_st4(at, b + MF_RESULT);
            n++;
            break;
        case MO_INVALUE:
            planc_st4(at, b + MF_INVALUE);
            n++;
            break;
        case MO_ARRAY:
            /* the address of element 0 plus the lowest index, as #MON_P's A routine
             * (planc_mon_ndmon.c take_array) finds the first element */
            planc_st4(at, planc_ld4(param) + planc_ld4(param + 4u));
            n++;
            break;
        default: /* MO_TEXT: three words, passed on        */
            planc_st4(at, planc_ld4(param));
            planc_st4(at + 4u, planc_ld4(param + 4u));
            planc_st4(at + 8u, planc_ld4(param + 8u));
            n += 3u;
            break;
        }
    }
    planc_st4(r + 16u, n + 1u); /* the number counts as an operand        */
    planc_mon_call(b);          /* K and W1 as #MON_P leaves them         */
    if (planc_k)
    {
        return; /* an error: K set, the code in W1        */
    }
    if (def->out == OUT_BYTE)
    {
        planc_w1 = planc_ld4(b + MF_RESULT) & 0xFFu;
    }
    else if (def->out == OUT_WORD)
    {
        planc_w1 = planc_ld4(b + MF_RESULT);
    }
}

/* The routines. The comment on each says: the signature (ND-60.117.5 E.0.2), the
 * monitor call and its parameters in the order the handler of ndmonlib reads them. */

/* One operand: its kind and the byte offset of the routine's parameter it takes from
 * (behind B.24B; a value takes 4 bytes, a BYTES or ARRAY parameter 12). */
#define VAL(at) {MO_VALUE, at}
#define RES     {MO_RESULT, 0}
#define INV     {MO_INVALUE, 0}
#define ARR(at) {MO_ARRAY, at}
#define TXT(at) {MO_TEXT, at}

#define DEF(name, number, out, ...)                                                                \
    static const monn_def def_##name = {number, out, {__VA_ARGS__}};                               \
    void planc_p_##name(uint32_t pb)                                                               \
    {                                                                                              \
        monn(pb, &def_##name);                                                                     \
    }

/* MON1 INBIT:  ROUTINE VOID,BYTE (INTEGER) : MON1 (dev).  1B InByte (device, byte read) */
DEF(MON1, 1u, OUT_BYTE, VAL(0), RES)

/* MON2 OUTBIT: ROUTINE BYTE,VOID (INTEGER) : MON2 (dev); the byte is the in-value.
 * 2B OutByte (device, byte). */
DEF(MON2, 2u, OUT_NONE, VAL(0), INV)

/* MON3 ECHOM:  ROUTINE VOID,VOID (INTEGER,INTEGER,BOOLEAN ARRAY PACKED) : MON3
 * (dev,mode,table). 3B SetEcho (device, strategy, table of 4 words, strategy 7 only). */
DEF(MON3, 3u, OUT_NONE, VAL(0), VAL(4), ARR(8))

/* MON4 BRKM:   ROUTINE VOID,VOID (INTEGER,INTEGER,BOOLEAN ARRAY PACKED,INTEGER) : MON4
 * (dev,mode,table,max). 4B SetBreak (device, strategy, table, maximum). */
DEF(MON4, 4u, OUT_NONE, VAL(0), VAL(4), ARR(8), VAL(20))

/* MON11 TIME:  ROUTINE VOID,INTEGER4 : MON11. 11B GetBasicTime: the time in basic units
 * (1/50 second) is the result. #MON_P takes it from W1 (way 08H); the handler gives it
 * to W1 and to its parameter. */
DEF(MON11, 9u, OUT_WORD, RES)

/* MON16 MGTIY: ROUTINE VOID,INTEGER (INTEGER) : MON16 (dev). 16B GetTerminalType
 * (device, type). */
DEF(MON16, 14u, OUT_WORD, VAL(0), RES)

/* MON17 MSTIY: ROUTINE INTEGER,VOID (INTEGER) : MON17 (dev); the type is the in-value.
 * 17B SetTerminalType (device, type). */
DEF(MON17, 15u, OUT_NONE, VAL(0), INV)

/* MON43 CLOSE: ROUTINE VOID,VOID (INTEGER) : MON43 (dev). 43B CloseFile (file number). */
DEF(MON43, 35u, OUT_NONE, VAL(0))

/* MON50 OPEN:  ROUTINE VOID,INTEGER (BYTES,BYTES,INTEGER) : MON50 (file,default,code).
 * 50B OpenFile (file number in and out, access code, name, default type): the out-value
 * is the file number. The cell is 0 on the way in: the monitor chooses the number. */
DEF(MON50, 40u, OUT_WORD, RES, VAL(24), TXT(0), TXT(12))

/* MON66 ISIZE: ROUTINE VOID,INTEGER (INTEGER) : MON66 (dev). 66B InBufferSpace (device,
 * number of bytes). */
DEF(MON66, 54u, OUT_WORD, VAL(0), RES)

/* MON71 DESCF: ROUTINE VOID,VOID (INTEGER) : MON71 (dev). 71B DisableEscape (device). */
DEF(MON71, 57u, OUT_NONE, VAL(0))

/* MON72 EESCF: ROUTINE VOID,VOID (INTEGER) : MON72 (dev). 72B EnableEscape (device). */
DEF(MON72, 58u, OUT_NONE, VAL(0))

/* MN104 HOLD:  ROUTINE VOID,VOID (INTEGER,INTEGER) : MN104 (ntu,tu). 104B SuspendProgram
 * (time units, unit type). */
DEF(MN104, 68u, OUT_NONE, VAL(0), VAL(4))

/* MN113 CLOCK: ROUTINE VOID,VOID (INTEGER ARRAY WRITE) : MN113 (cal). 113B GetCurrentTime
 * (the seven-word array). */
DEF(MN113, 75u, OUT_NONE, ARR(0))

/* MN117 RFILE: ROUTINE VOID,VOID (INTEGER,INTEGER,INTEGER ARRAY,INTEGER,INTEGER) : MN117
 * (dev,zero,dadr,bl,words). 117B ReadFromFile (file, wait flag, buffer, block, count). */
DEF(MN117, 79u, OUT_NONE, VAL(0), VAL(4), ARR(8), VAL(20), VAL(24))

/* MN120 WFILE: the same parameters. 120B WriteToFile (file, return flag, buffer, block,
 * count). */
DEF(MN120, 80u, OUT_NONE, VAL(0), VAL(4), ARR(8), VAL(20), VAL(24))
