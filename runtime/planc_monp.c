/*
 * planc_monp.c - #MON_P, the routine PLANC-500 calls for MONITOR_CALL: layer 1 of the two
 * layers described at the top of planc_mon_ndmon.c (moved out of that file unchanged).
 *
 * It turns the operands the compiler passes into the operands the monitor wants and hands
 * them to layer 2 through planc_mon_bind.h: planc_mon_ndmon.c for a program that carries
 * ndmonlib in its own process, planc_mon_snx.c for a .snx program, which reaches the
 * monitor through the one door of sintranx (docs/snx-format.md). Nothing here knows which.
 *
 * NO HOST TYPE TOUCHES PLANC DATA: every read and write goes through planc_ld1/2/4 and
 * planc_st1/2/4 (planc_rt.h), which work on single bytes, most significant first.
 */
#include "planc_mon_bind.h"
#include "planc_mon_ndmon.h"
#include "planc_rt.h"

#include <stdint.h>
#include <string.h>

static uint32_t cur_number; /* the monitor call being worked on             */
static int cur_known;       /* cur_number is set                            */

static void monp_refuse(const char *why)
{
    planc_mon_bind_refuse(cur_known, cur_number, why);
}

/* ---- monitor calls of the library routines -------------------------------------------
 *
 * Made through layer 2 the same way for every kind of program (moved here from
 * planc_mon_ndmon.c). */

/* One byte from a logical device through monitor call 1B InByte, for the library routines
 * of the host runtime (the screen library reads keys with it). -1 when the call came back
 * with an error. Two cells of PLANC memory hold the operands, as a MONITOR_CALL would. */
int planc_mon_inbyte(uint32_t device)
{
    static uint32_t cells; /* two words, placed on the first call          */
    uint32_t addr[2];
    if (!cells)
    {
        cells = planc_place(8u);
    }
    planc_st4(cells, device);
    planc_st4(cells + 4u, 0u);
    addr[0] = cells;
    addr[1] = cells + 4u;
    planc_k = 0;
    planc_mon_bind_call(1u, 2u, addr);
    if (planc_k)
    {
        return -1;
    }
    return (int)(planc_ld4(cells + 4u) & 0xFFu);
}

/* One byte to a logical device through monitor call 2B OutByte, for #OUTBYT of the host
 * runtime when the device is not 1 (planc_io.c, planc_outbt). 0 when it went out, -1 when
 * the call came back with an error. The operands lie in two cells of PLANC memory, as for
 * planc_mon_inbyte. */
int planc_mon_outbyte(uint32_t device, uint32_t byte)
{
    static uint32_t cells; /* two words, placed on the first call          */
    uint32_t addr[2];
    if (!cells)
    {
        cells = planc_place(8u);
    }
    planc_st4(cells, device);
    planc_st4(cells + 4u, byte & 0xFFu);
    addr[0] = cells;
    addr[1] = cells + 4u;
    planc_k = 0;
    planc_mon_bind_call(2u, 2u, addr);
    return planc_k ? -1 : 0;
}

/* A monitor call made the way the PLANC library routines make it: CALL 37'0B+n with the
 * operand addresses the routine itself prepared, no #MON_P in between (the file routines
 * #OPFI, #CLFI, #FILO, #BLACK, #UTFI, #INFI of planc_filelib.c). K is cleared first, as
 * the monitor leaves it clear on success. */
void planc_mon_direct(uint32_t number, uint32_t count, const uint32_t *addr)
{
    planc_k = 0;
    planc_mon_bind_call(number, count, addr);
}

void planc_mon_leave(void)
{
    planc_mon_bind_call(0u, 0u, NULL);
    planc_mon_bind_refuse(1, 0u, "the monitor came back from the call that ends the program");
}

/* ---- #MON_P --------------------------------------------------------------------------
 *
 * The frame (MP 04BD: ENTS 10CH), offsets from B:
 *      14H             the address of the call number (first operand of the CALL)
 *      18H ...         the other operand addresses, as the compiler passed them
 *      60H, 6CH, 78H, 84H, 90H, 9CH    six slots of 12 bytes, one for each parameter
 *                      of the monitor call; word 0 of a slot is the address the monitor
 *                      is handed
 *      0CH             the error code the inner routine hands back (0: none)
 *      10CH ...        copies of texts, taken from the stack behind the frame
 *
 * Three small routines fill one slot each from the operands:
 *      S (MP 049E)  a single value: one operand; slot.0 = that operand address
 *      T (MP 03C1)  a text: three operands (address for index 0, lowest index, highest
 *                   index); the bytes are copied, blanks at the end are cut, an
 *                   apostrophe (47B) is put behind; slot.4 = length with the apostrophe,
 *                   slot.8 = the address of the copy, slot.0 = the address of slot.4
 *      A (MP 0463)  an array: three operands; slot.4 = the number of elements, slot.8 =
 *                   the address of the lowest element, slot.0 = the address of slot.4
 * So a text or an array reaches the monitor as the address of two words: a count and
 * an address.
 */
#define MONP_DEMAND       0x10Cu /* MP 04BD                                      */
#define MONP_INNER_DEMAND 0x54u  /* MP 0963                                      */
#define MONP_HIGHEST      332u   /* MP 096C: W1 COMP 14CH                        */
/* 332 is 514B, the highest call number the two tables have a byte for (333 bytes each).
 * The INNER routine tests the number against it and gives error 76B above it; the
 * OUTER one reads its table first, without a test (see planc_mon_call). */

/* Which of the 28 shapes each call has: data segment 57CH of the domain of BE29, one
 * byte for each number 0 .. 332 (MP 04D0: BY3 := table(R4)).
 * THESE BYTES ARE ND'S, dumped from MON-CALL-LIB-A00 as the real linker loaded it
 * (review 5.1). They are data that was measured, not a table to keep up to date: do not
 * "correct" an entry because ndmonlib's handler reads its parameters another way - that
 * misfit is what not_settled and BUGS.md H1 are for. The comment at the end of each row
 * is the octal number of the row's first call (12 calls to a row). */
static const uint8_t monp_shape[MONP_HIGHEST + 1u] = {
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x00, 0x1B, /*   0B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x0A, 0x09, 0x0A, 0x09, 0x1B, 0x1B, 0x1B, /*  14B */
    0x1B, 0x1B, 0x00, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x03, 0x1B, 0x1B, 0x1B, /*  30B */
    0x04, 0x1B, 0x1B, 0x1B, 0x0C, 0x1B, 0x1B, 0x1B, 0x00, 0x1B, 0x1B, 0x1B, /*  44B */
    0x1B, 0x1B, 0x1B, 0x0A, 0x1B, 0x1B, 0x1B, 0x1B, 0x00, 0x1B, 0x1B, 0x1B, /*  60B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /*  74B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 110B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 124B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x04, 0x09, 0x1B, /* 140B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x0E, 0x0F, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 154B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 170B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x08, 0x11, 0x17, 0x17, 0x1A, /* 204B */
    0x0C, 0x08, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x04, 0x01, 0x00, /* 220B */
    0x04, 0x0C, 0x1B, 0x02, 0x05, 0x07, 0x1B, 0x08, 0x18, 0x1B, 0x1B, 0x1B, /* 234B */
    0x08, 0x14, 0x1B, 0x08, 0x1B, 0x1B, 0x0B, 0x06, 0x1B, 0x1B, 0x1B, 0x1B, /* 250B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x19, 0x13, 0x00, 0x1B, 0x1B, /* 264B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x0A, 0x1B, 0x1B, 0x1B, /* 300B */
    0x02, 0x1B, 0x1B, 0x00, 0x1B, 0x1B, 0x04, 0x1B, 0x1B, 0x1B, 0x1B, 0x0D, /* 314B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x16, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 330B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 344B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 360B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x10, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 374B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 410B */
    0x1B, 0x00, 0x04, 0x12, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 424B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 440B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, /* 454B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x15, /* 470B */
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B                    /* 504B */
};

/* How the inner routine calls the monitor: data segment 73CH, one byte for each number.
 * The high four bits choose one of 15 ways (MP 0995: W4 GETBF R3.0,34B,4); bit 3 says
 * that the monitor gives a result in W1, to be stored into a parameter (MP 0B9E). */
static const uint8_t monp_way[MONP_HIGHEST + 1u] = {
    0x00, 0x20, 0x20, 0x30, 0x40, 0x70, 0x70, 0x70, 0x70, 0x08, 0x10, 0x10, /*   0B */
    0x10, 0x70, 0x20, 0x20, 0x70, 0x30, 0x20, 0x30, 0x20, 0x70, 0x18, 0x28, /*  14B */
    0x08, 0x28, 0x10, 0x70, 0x70, 0x20, 0x30, 0x70, 0x40, 0x20, 0x70, 0x10, /*  30B */
    0x20, 0x40, 0x70, 0x70, 0x40, 0x70, 0x20, 0x20, 0x10, 0x20, 0x10, 0x10, /*  44B */
    0x70, 0x70, 0x20, 0xA0, 0x10, 0x10, 0x18, 0x18, 0x10, 0x10, 0x10, 0x20, /*  60B */
    0x20, 0x20, 0x20, 0x20, 0x10, 0x30, 0x40, 0x30, 0x20, 0x10, 0x20, 0x10, /*  74B */
    0x28, 0x50, 0x20, 0x10, 0x08, 0x10, 0x10, 0x50, 0x50, 0x28, 0x38, 0x20, /* 110B */
    0x30, 0x20, 0x20, 0x20, 0x20, 0x50, 0x70, 0x70, 0x00, 0x00, 0x10, 0x10, /* 124B */
    0x28, 0x48, 0x20, 0x40, 0x50, 0x70, 0x70, 0x60, 0x88, 0x18, 0xC0, 0x20, /* 140B */
    0x30, 0x50, 0x70, 0x40, 0x20, 0x48, 0x98, 0x70, 0x10, 0x70, 0x70, 0x70, /* 154B */
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, /* 170B */
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x30, 0xD0, 0xE0, 0xE0, 0xE0, /* 204B */
    0x40, 0x30, 0x70, 0x70, 0x70, 0x70, 0x70, 0x30, 0x30, 0x20, 0x20, 0x10, /* 220B */
    0x20, 0x40, 0x10, 0x40, 0x40, 0x30, 0x00, 0x30, 0xD0, 0x20, 0x10, 0x10, /* 234B */
    0x30, 0x70, 0x20, 0x30, 0x20, 0x70, 0x30, 0x50, 0x70, 0x70, 0x20, 0x40, /* 250B */
    0x70, 0x70, 0x70, 0x30, 0x40, 0x40, 0x40, 0xE0, 0x60, 0x10, 0x70, 0x70, /* 264B */
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x30, 0x30, 0x20, 0x20, 0xA8, /* 300B */
    0x40, 0x70, 0x10, 0x10, 0x70, 0x70, 0x18, 0x70, 0x70, 0x10, 0x70, 0xC0, /* 314B */
    0x20, 0x70, 0x28, 0xB0, 0x20, 0x70, 0x40, 0x70, 0x40, 0x70, 0x70, 0x40, /* 330B */
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, /* 344B */
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, /* 360B */
    0x70, 0x70, 0x70, 0x70, 0x00, 0x30, 0x10, 0x10, 0x20, 0x20, 0x40, 0x70, /* 374B */
    0x40, 0x10, 0x40, 0x20, 0x40, 0x40, 0x30, 0x30, 0x10, 0x10, 0x30, 0x60, /* 410B */
    0x20, 0x10, 0x20, 0x20, 0x20, 0x30, 0x70, 0x70, 0x70, 0x70, 0x10, 0x10, /* 424B */
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, /* 440B */
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, /* 454B */
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x10, 0x00, 0x10, 0x70, /* 470B */
    0x30, 0x10, 0x70, 0x10, 0x70, 0x70, 0x70, 0x70, 0x30                    /* 504B */
};

/* The 28 shapes (the jump table at data 6CCH, MP 04D8), written as the row of S, T and
 * A routines each one calls. Seven of them do something more; see shape_extra. */
static const char *const monp_rows[28] = {
    "T",      /*  0  MP 04DE */
    "TT",     /*  1  MP 04E8 */
    "TTTT",   /*  2  MP 04F9 */
    "STSS",   /*  3  MP 0518 */
    "TS",     /*  4  MP 0537 */
    "TTST",   /*  5  MP 0548 */
    "TTSSS",  /*  6  MP 0567 */
    "TTTS",   /*  7  MP 058D */
    "TSS",    /*  8  MP 05AC */
    "SA",     /*  9  MP 05C4 */
    "SSA",    /* 10  MP 05D5 */
    "TAT",    /* 11  MP 060C */
    "SSTT",   /* 12  MP 0624 */
    "SSAS",   /* 13  MP 05ED */
    "SASSS",  /* 14  MP 0643 */
    "SASS",   /* 15  MP 0702  then the count of the array is cut to parameter 3      */
    "SAS",    /* 16  MP 0669 */
    "ASSS",   /* 17  MP 0681  then T if parameter 4 is not 0                          */
    "AS",     /* 18  MP 06AF */
    "TTSSSS", /* 19  MP 06C0 */
    "",       /* 20  MP 0732  monitor call 251B with seven operands as they are       */
    "",       /* 21  MP 0755  monitor call 503B with fourteen operands as they are    */
    "SA",     /* 22  MP 06ED  then slot 1 hands on the address of the data itself     */
    "SSSSS",  /* 23  MP 0786  then T if parameter 5 is not 0                          */
    "SSSS",   /* 24  MP 07BB  then T if parameter 4 is not 0                          */
    "SSSAS",  /* 25  MP 07E9  then T if parameter 5 is not 0                          */
    "SSSSSA", /* 26  MP 081D */
    "SSSSSS"  /* 27  MP 0849  six single values: every call without a text or array   */
};

/* The frame being filled. */
typedef struct
{
    uint32_t b;   /* B of #MON_P                                  */
    uint32_t src; /* B.A8H: the next operand address to take      */
    uint32_t dst; /* B.ACH: the next slot to fill                 */
} monp;

/* MP 049E. */
static void take_single(monp *m)
{
    planc_st4(m->dst, planc_ld4(m->src));
    m->src += 4u;
    m->dst += 12u;
}

/* MP 0463. */
static void take_array(monp *m)
{
    uint32_t addr0 = planc_ld4(m->src);
    uint32_t low = planc_ld4(m->src + 4u);
    uint32_t high = planc_ld4(m->src + 8u);
    m->src += 12u;
    planc_st4(m->dst, m->dst + 4u);          /* W3 LADDR R.4; W3 =: R.0          */
    planc_st4(m->dst + 4u, high - low + 1u); /* MP 0484-048A                     */
    planc_st4(m->dst + 8u, addr0 + low);     /* MP 048C: BY2 LADDR IND(..)(R4)   */
    m->dst += 12u;
}

/* MP 0BC5: room on the stack behind the frame, as #DEMAND of the PLANC library takes it.
 * The size is put up to a whole word. No room: K is set and 0 comes back with W1 = the
 * stack pointer that was asked for. */
static int take_room(monp *m, uint32_t bytes, uint32_t *at)
{
    uint32_t want = ((bytes + 3u) & ~3u) + planc_ld4(m->b + 8u);
    if (planc_s4(want) >= planc_s4(planc_tos))
    { /* TOS =: W2; W1 COMP W2; IF >= GO  */
        planc_w1 = want;
        planc_k = 1; /* MP 0BD9: SETK                    */
        return 0;
    }
    *at = planc_ld4(m->b + 8u); /* W SWAP W1,B.10B                  */
    planc_st4(m->b + 8u, want);
    planc_k = 0; /* MP 0BC6: CLRK                    */
    return 1;
}

/* MP 03C1. Returns 0 when there was no room for the copy (K is set then). */
static int take_text(monp *m)
{
    uint32_t addr0 = planc_ld4(m->src);
    uint32_t low = planc_ld4(m->src + 4u);
    uint32_t high = planc_ld4(m->src + 8u);
    uint32_t copy;
    uint32_t n = 0;
    int32_t i;
    int32_t last;

    m->src += 12u;
    planc_st4(m->dst, m->dst + 4u); /* MP 03D9-03DC                     */
    /* MP 03DE-03F2: room for highest - lowest + 3 bytes */
    if (!take_room(m, high - low + 3u, &copy))
    {
        return 0; /* MP 03FA: back, K set             */
    }
    /* MP 040F-041F: every byte from the lowest index to the highest (W LOOPI, ND5
     * "loop with increment": the index goes up by one and the loop goes on while it is
     * not above the limit) */
    if (planc_s4(low) <= planc_s4(high))
    {
        i = planc_s4(low);
        for (;;)
        {
            planc_st1(copy + n, planc_ld1(addr0 + (uint32_t)i));
            n++;
            if (i == planc_s4(high))
            {
                break;
            }
            i++;
        }
    }
    /* MP 0423-0438: blanks at the end are cut (W LOOPD, ND5 7519: the index goes down
     * by one and the loop goes on while it is not below the limit 0) */
    last = (int32_t)n - 1;
    while (last >= 0 && planc_ld1(copy + (uint32_t)last) == 0x20u)
    {
        last--;
    }
    n = (uint32_t)(last + 1);
    planc_st1(copy + n, 0x27u);     /* MP 0443: BY2 := 47B              */
    planc_st4(m->dst + 4u, n + 1u); /* MP 0449-044D                     */
    planc_st4(m->dst + 8u, copy);   /* MP 044F-0455                     */
    m->dst += 12u;
    planc_k = 0; /* MP 045F: CLRK                    */
    return 1;
}

/* The value of the word a slot's operand address points at (R := B.slot; W2 := R.0). */
static uint32_t value_of_slot(const monp *m, unsigned slot)
{
    return planc_ld4(planc_ld4(m->b + 0x60u + (12u * slot)));
}

/* Way 12 of the inner routine (MP 0A80): the calls 327B FileSystemFunction, 152B GetRTName
 * and the ones that make no monitor call at all. Gives back `out`, the index of the
 * parameter after the ones passed. */
static uint32_t inner_way12(uint32_t number, const uint32_t a[6])
{
    uint32_t args[6];
    uint32_t out = 0;

    if (number == 215u)
    { /* 327B FileSystemFunction          */
        out = 3u;
        planc_w1 = planc_ld4(a[0]); /* the function number              */
        if (planc_w1 == 2u)
        { /* MP 0A93: parameters 1, 2, 4      */
            args[0] = a[0];
            args[1] = a[1];
            args[2] = a[3];
            planc_mon_bind_call(number, 3u, args);
        }
        else if (planc_w1 == 3u) /* MP 0AAA */
        {
            planc_mon_bind_call(number, 3u, a);
        }
        else /* MP 0ABA */
        {
            planc_mon_bind_call(number, 2u, a);
        }
    }
    else if (number == 106u)
    { /* 152B GetRTName, MP 0AC8          */
        cur_number = number;
        cur_known = 1;
        planc_mon_bind_check(number); /* a stub in ndmonlib today         */
        monp_refuse("the part of #MON_P that unpacks the name (MP 08AF) is not written "
               "in the host runtime");
    }
    else
    { /* MP 0AF0: no monitor call at all  */
        planc_k = 0;
        planc_w1 = number;
    }
    return out;
}

/* Way 13 of the inner routine (MP 0AF3). `changed` is B.3CH, the word for a value the
 * call changed. */
static void inner_way13(uint32_t number, const uint32_t a[6], uint32_t changed)
{
    uint32_t args[6];

    planc_w1 = planc_ld4(a[3]);
    if (planc_w1 != 0u)
    {
        planc_w1 = (planc_ld4(a[1]) & 0x7Fu) + 0x80u;
        planc_st4(changed, planc_w1);
        args[0] = a[0];
        args[1] = changed;
        args[2] = a[2];
        args[3] = a[4];
        planc_mon_bind_call(number, 4u, args);
    }
    else
    {
        planc_mon_bind_call(number, 3u, a);
    }
}

/* Way 14 of the inner routine (MP 0B27). */
static void inner_way14(uint32_t number, const uint32_t a[6], uint32_t changed)
{
    uint32_t args[6];

    if (number == 143u)
    { /* 217B GetAllFileIndexes           */
        cur_number = number;
        cur_known = 1;
        planc_mon_bind_check(number); /* a stub in ndmonlib today         */
        monp_refuse("the part of #MON_P that moves a bit between two parameters (MP "
               "0B42) is not written in the host runtime");
    }
    planc_w1 = number;
    if (planc_ld4(a[4]) != 0u)
    { /* MP 0B64 */
        planc_st4(changed, (planc_ld4(a[1]) & 0x7Fu) + 0x80u);
        args[0] = a[0];
        args[1] = changed;
        args[2] = a[2];
        args[3] = a[3];
        args[4] = a[5];
        planc_mon_bind_call(number, 5u, args);
    }
    else /* MP 0B89 */
    {
        planc_mon_bind_call(number, 4u, a);
    }
}

/* MP 0963: the inner routine. `a` holds the six addresses of the slots' words 0. It
 * makes the monitor call and gives back what it leaves in B.0CH of #MON_P: 0, or the
 * error code. */
static uint32_t monp_inner(const monp *m, uint32_t number, uint32_t number_addr,
                           const uint32_t a[6])
{
    uint32_t ib = planc_ld4(m->b + 8u); /* its frame: behind the copies     */
    uint32_t way = monp_way[number];
    uint32_t args[6];
    uint32_t out = 0;
    uint32_t result;
    uint32_t i;
    uint32_t changed = ib + 0x3Cu; /* B.3CH: a value it changed        */

    /* the CALL with seven operands and ENTS 54H (ND5 "ENTS") */
    planc_st4(ib, m->b);
    planc_st4(ib + 8u, ib + MONP_INNER_DEMAND);
    planc_st4(ib + 16u, 7u);
    planc_st4(ib + 20u, number_addr);
    for (i = 0; i < 6u; i++)
    {
        planc_st4(ib + 24u + (4u * i), a[i]);
    }

    planc_w1 = 0xF8000000u + number; /* MP 097B: the address called      */
    switch (way >> 4)
    {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:             /* MP 09A3 - 0A14       */
        out = way >> 4; /* that many parameters, in order   */
        planc_mon_bind_call(number, out, a);
        break;
    case 7: /* MP 0A2B: W MOVE 76B,B.44H        */
        /* 62 is 76B: the error code #MON_P gives ITSELF for a call its table marks as
         * not to be made (5B, 6B, 200B XMSG, ... - the rows "#MON_P gives error 76B
         * itself" of review section 4). ndmonlib is never asked, so planc_mon_bind_check is
         * skipped for these in planc_mon_call: the program gets K and 76B as on the
         * ND-500, not a stop. What 76B is called in the manual's list of errors was not
         * looked up. */
        return 62u; /* no monitor call is made          */
    case 8:         /* MP 0A34 */
        out = 0u;
        planc_mon_bind_call(number, 2u, a);
        break;
    case 9: /* MP 0A45 */
        out = 3u;
        planc_mon_bind_call(number, 2u, a);
        break;
    case 10: /* MP 0A57: parameters 1 and 3      */
        out = 1u;
        args[0] = a[0];
        args[1] = a[2];
        planc_mon_bind_call(number, 2u, args);
        break;
    case 11: /* MP 0A68: 2, 3, 1, 4, 5           */
        out = 5u;
        args[0] = a[1];
        args[1] = a[2];
        args[2] = a[0];
        args[3] = a[3];
        args[4] = a[4];
        planc_mon_bind_call(number, 5u, args);
        break;
    case 12: /* MP 0A80 */
        out = inner_way12(number, a);
        break;
    case 13: /* MP 0AF3 */
        inner_way13(number, a, changed);
        break;
    case 14: /* MP 0B27 */
        inner_way14(number, a, changed);
        break;
    default:
        /* 15: the jump table has 15 entries (data 88CH); the word behind them is no
         * address. No call in the table has this value. */
        cur_number = number;
        cur_known = 1;
        monp_refuse("#MON_P has no way of calling it (its table holds a value the real "
               "routine cannot take)");
    }
    result = planc_w1; /* W1 =: B.44H                      */
    if (planc_k)       /* IF K GO MP 0BBB                  */
    {
        return result; /* the error code                   */
    }
    if (way & 8u) /* MP 0B9A-0BB5: W1 into the        */
    {
        planc_st4(a[out], result); /* parameter after the ones passed  */
    }
    return 0u;
}

/* Shapes 20 and 21 (MP 0732, 0755): the operands go to the monitor as they are. MP 074A:
 * IF -K GO to the end; else W1 =: B.0CH. The end (MP 08A7) tests B.0CH, which this path
 * has only written after an error - the real routine reads a word of its frame it did
 * not set. So does this one: the word is read from the byte array. */
static void call_raw(const monp *m, uint32_t shape)
{
    uint32_t raw[14];
    uint32_t code;
    uint32_t i;
    uint32_t count = shape == 20u ? 7u : 14u;

    for (i = 0; i < count; i++)
    {
        raw[i] = planc_ld4(m->b + 0x18u + (4u * i));
    }
    planc_mon_bind_call(shape == 20u ? 169u : 323u, count, raw);
    if (planc_k)
    {
        planc_st4(m->b + 12u, planc_w1);
    }
    code = planc_ld4(m->b + 12u);
    if (code != 0u)
    { /* MP 08AB: W1 := B.0CH; RETK       */
        planc_w1 = code;
        planc_k = 1;
    }
    else
    {
        planc_k = 0; /* MP 08AE: RET clears K (ND5 8154) */
    }
    cur_known = 0;
}

/* Takes the operands of a call into the six slots as the shape's row says, then does the
 * extra step some shapes have. Gives 0 when a text could not be taken (K set). */
static int take_operands(monp *m, uint32_t shape)
{
    const char *row = monp_rows[shape];

    for (; *row; row++)
    {
        if (*row == 'S')
        {
            take_single(m);
        }
        else if (*row == 'A')
        {
            take_array(m);
        }
        else if (!take_text(m))
        {
            return 0;
        }
    }
    switch (shape)
    {
    case 15:
    { /* MP 071E-072D */
        uint32_t limit = value_of_slot(m, 2);
        if (planc_s4(limit) >= 0 && planc_s4(planc_ld4(m->b + 0x70u)) > planc_s4(limit))
        {
            planc_st4(m->b + 0x70u, limit);
        }
        break;
    }
    case 17: /* MP 069D */
    case 24: /* MP 07D7 */
        if (value_of_slot(m, 3) != 0u && !take_text(m))
        {
            return 0;
        }
        break;
    case 22: /* MP 06FB: W2 := B.74H; =: B.6CH   */
        planc_st4(m->b + 0x6Cu, planc_ld4(m->b + 0x74u));
        break;
    case 23: /* MP 07A9 */
    case 25: /* MP 080C */
        if (value_of_slot(m, 4) != 0u && !take_text(m))
        {
            return 0;
        }
        break;
    default:
        break;
    }
    return 1;
}

void planc_mon_call(uint32_t pb)
{
    monp m;
    uint32_t number_addr;
    uint32_t number;
    uint32_t shape;
    uint32_t a[6];
    uint32_t code;
    uint32_t i;

    /* MP 04BD: ENTS 10CH. The caller's code has put the count and the operand addresses
     * where this frame lies. */
    m.b = planc_ents(pb, MONP_DEMAND, 1);
    m.src = m.b + 0x18u; /* MP 04C3: BY1 LADDR B.18H         */
    m.dst = m.b + 0x60u; /* MP 04C8: BY2 LADDR B.60H         */
    number_addr = planc_ld4(m.b + 0x14u);
    number = planc_ld4(number_addr); /* MP 04CD: W4 := IND(B.14H)        */
    cur_number = number;
    cur_known = 1;

    if (number > MONP_HIGHEST)
    {
        /* The real routine reads its table without testing the number first: a byte of
         * whatever lies behind the table chooses where it jumps. That depends on how
         * the program was linked and was not worked out.
         * So here the host is NOT the ND-500, and says so: the program is stopped, where
         * the real one goes on in some way nobody has worked out (review 5.2, "two
         * things that look like faults"). */
        monp_refuse("the number is above 514B, the highest #MON_P has in its table");
    }
    if ((monp_way[number] >> 4) != 7u)
    {
        planc_mon_bind_check(number); /* before anything is changed       */
    }

    shape = monp_shape[number];
    if (shape == 20u || shape == 21u)
    {
        call_raw(&m, shape);
        return;
    }

    if (!take_operands(&m, shape))
    {
        return; /* IF K RET: K set, W1 as it is     */
    }

    /* MP 0875-0890: the inner routine gets the number and word 0 of all six slots. A
     * slot no S, T or A filled holds what lay in the frame before. */
    for (i = 0; i < 6u; i++)
    {
        a[i] = planc_ld4(m.b + 0x60u + (12u * i));
    }
    code = monp_inner(&m, number, number_addr, a);
    planc_st4(m.b + 12u, code); /* MP 0BBE-0BC2: W1 =: R.0CH        */

    /* MP 08A7: W TEST B.0CH; none: RET, which clears K (ND5 8154), with W1 = 0 from MP
     * 0BC0. An error code: W1 := B.0CH; RETK. A monitor call that set K with W1 = 0
     * comes back as if nothing had gone wrong - that is the real routine.
     * So after a call that went well W1 is 0, whatever it held before - not "as it
     * was", which is what the runtime's own code for call 2B left before this file
     * replaced it (trace of BE29: W1 := B.14B before RET; review 5.3). Compiled code
     * then has IF K RET (emit_c.c after_call). */
    planc_w1 = code;
    planc_k = code != 0u;
    cur_known = 0;
}
