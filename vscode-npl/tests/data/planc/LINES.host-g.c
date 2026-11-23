/* C code for PLANC module LINES - made by the new PLANC compiler.
 * Link with the runtime library libplanc. */
#include "planc_rt.h"

static int planc_placed;
static void planc_place_all(void);

/* ---- module LINES ---- */
static uint32_t D0;           /* where the data of the module lies */
/* -g: the data of module LINES as a debugger shows it (DATA in every routine) */
struct __attribute__((packed, scalar_storage_order("big-endian"))) planc_dbg_d0
{
    int32_t STACK[301];
    int32_t N;
    int32_t TOTAL;
};
static const uint8_t S0_0[4] = {
    32, 98, 105, 103
};
static const uint8_t S0_1[1] = {
    65
};
static const uint8_t S0_2[2] = {
    73, 54
};
static __attribute__((unused)) void p0_TWICE(uint32_t pb);
static __attribute__((unused)) void p0_SHOW(uint32_t pb);
static __attribute__((unused)) void p0_MAIN(uint32_t pb);

static void planc_place_all(void)
{
    if (planc_placed)
        return;
    planc_placed = 1;
    D0 = planc_place(1224u);
    planc_load(D0 + 1213u, S0_0, 4u);
    planc_load(D0 + 1212u, S0_1, 1u);
    planc_load(D0 + 1220u, S0_2, 2u);
}

/* ROUTINE TWICE (line 6) */
static void p0_TWICE(uint32_t pb)
{
    uint32_t B = 0, R = 0, ret = 0;
    uint32_t t[2];
    (void)t;
    uint32_t rg[8] = { 0 };
    (void)rg;
    (void)B;
    (void)R;
    (void)ret;
    struct planc_dbg_d0 *DATA = 0;
    (void)DATA;
    B = planc_ents(pb, 24u, 0);
    planc_st4(B + 20u, planc_w1);
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 6 "LINES.PLNC"
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 6 "LINES.PLNC"
    t[0] = planc_ld4(B + 0x14u);
#line 6 "LINES.PLNC"
    t[1] = planc_z4(t[0] * 0x2u);
#line 6 "LINES.PLNC"
    rg[4] = t[1];
#line 6 "LINES.PLNC"
    planc_w1 = t[1];
#line 6 "LINES.PLNC"
    planc_k = 0;
#line 6 "LINES.PLNC"
    return;
#line 72 "LINES.host-g.c"
    planc_k = 0;
    return;
}

/* ROUTINE SHOW (line 10) */
static void p0_SHOW(uint32_t pb)
{
    uint32_t B = 0, R = 0, ret = 0;
    uint32_t rg[8] = { 0 };
    (void)rg;
    (void)B;
    (void)R;
    (void)ret;
    struct planc_dbg_d0 *DATA = 0;
    (void)DATA;
    B = planc_ents(pb, 24u, 0);
    planc_st4(B + 20u, planc_w1);
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 10 "LINES.PLNC"
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 10 "LINES.PLNC"
    if (planc_s4(planc_ld4(B + 0x14u)) <= planc_s4(0xau))    goto J1;
#line 11 "LINES.PLNC"
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 11 "LINES.PLNC"
    R = planc_ld4(B + 8u);
#line 11 "LINES.PLNC"
    planc_st4(R + 20u, 0x1u);
#line 11 "LINES.PLNC"
    planc_st4(R + 24u, (D0 + 0x4bcu));
#line 11 "LINES.PLNC"
    planc_st4(R + 24u + 4u, 0u);
#line 11 "LINES.PLNC"
    planc_st4(R + 24u + 8u, 0x0u);
#line 11 "LINES.PLNC"
    planc_st4(R + 36u, (D0 + 0x4bdu));
#line 11 "LINES.PLNC"
    planc_st4(R + 36u + 4u, 0u);
#line 11 "LINES.PLNC"
    planc_st4(R + 36u + 8u, 0x3u);
#line 11 "LINES.PLNC"
    planc_utby(B);
#line 11 "LINES.PLNC"
    if (planc_k)
#line 11 "LINES.PLNC"
        return;
#line 12 "LINES.PLNC"
J1:;
#line 13 "LINES.PLNC"
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 13 "LINES.PLNC"
    R = planc_ld4(B + 8u);
#line 13 "LINES.PLNC"
    planc_st4(R + 20u, 0x1u);
#line 13 "LINES.PLNC"
    planc_st4(R + 24u, (D0 + 0x4c4u));
#line 13 "LINES.PLNC"
    planc_st4(R + 24u + 4u, 0u);
#line 13 "LINES.PLNC"
    planc_st4(R + 24u + 8u, 0x1u);
#line 13 "LINES.PLNC"
    planc_st4(R + 36u, planc_ld4(B + 0x14u));
#line 13 "LINES.PLNC"
    planc_uti4(B);
#line 13 "LINES.PLNC"
    if (planc_k)
#line 13 "LINES.PLNC"
        return;
#line 141 "LINES.host-g.c"
    planc_k = 0;
    return;
}

/* PROGRAM MAIN (line 18) */
static void p0_MAIN(uint32_t pb)
{
    uint32_t B = 0, R = 0, ret = 0;
    uint32_t t[4];
    (void)t;
    uint32_t rg[8] = { 0 };
    (void)rg;
    (void)B;
    (void)R;
    (void)ret;
    struct planc_dbg_d0 *DATA = 0;
    (void)DATA;
    planc_place_all();
    (void)pb;
#line 17 "LINES.PLNC"
    B = planc_init((D0 + 0x0u), 20u, 1204u);
#line 163 "LINES.host-g.c"
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 18 "LINES.PLNC"
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 18 "LINES.PLNC"
    planc_st4((D0 + 0x4b8u), 0x0u);
#line 20 "LINES.PLNC"
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 20 "LINES.PLNC"
    planc_st4((D0 + 0x4b4u), 0x1u);
#line 20 "LINES.PLNC"
J2:;
#line 21 "LINES.PLNC"
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 21 "LINES.PLNC"
    rg[4] = planc_ld4(D0 + 0x4b4u);
#line 21 "LINES.PLNC"
    planc_w1 = planc_ld4(D0 + 0x4b4u);
#line 21 "LINES.PLNC"
    p0_TWICE(B);
#line 21 "LINES.PLNC"
    /* IF K RET in the main program: a stack underflow, not trapped */
#line 21 "LINES.PLNC"
    t[0] = planc_w1;
#line 21 "LINES.PLNC"
    rg[4] = t[0];
#line 21 "LINES.PLNC"
    t[1] = planc_ld4(D0 + 0x4b8u);
#line 21 "LINES.PLNC"
    t[2] = planc_z4(t[1] + t[0]);
#line 21 "LINES.PLNC"
    rg[4] = t[2];
#line 21 "LINES.PLNC"
    planc_st4((D0 + 0x4b8u), t[2]);
#line 20 "LINES.PLNC"
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 20 "LINES.PLNC"
    planc_st4((D0 + 0x4b4u), planc_ld4((D0 + 0x4b4u)) + 1u);
#line 20 "LINES.PLNC"
    if (planc_s4(planc_ld4((D0 + 0x4b4u))) <= planc_s4(0x5u))    goto J2;
#line 23 "LINES.PLNC"
    DATA = (struct planc_dbg_d0 *)(planc_mem + D0);
#line 23 "LINES.PLNC"
    rg[4] = planc_ld4(D0 + 0x4b8u);
#line 23 "LINES.PLNC"
    planc_w1 = planc_ld4(D0 + 0x4b8u);
#line 23 "LINES.PLNC"
    p0_SHOW(B);
#line 23 "LINES.PLNC"
    /* IF K RET in the main program: a stack underflow, not trapped */
#line 23 "LINES.PLNC"
    t[3] = planc_w1;
#line 215 "LINES.host-g.c"
    planc_leave();
}

int main(void)
{
    planc_start();
    p0_MAIN(0u);
    return 0;
}
