# ND-500 code for PLANC module MG327W - made by the new PLANC compiler from G327W.PLNC; the 327B
# MONITOR_CALL changed by hand into a direct call 0xf80000d7 and W1 stored in d_WONE after it
# (both returns), MON lane low 2026-12-23
        .data
d_STACK:
planc_sto0_d:
        .space 1604
planc_eno0_d:
d_MR:
planc_sto1_d:
        .space 4
planc_eno1_d:
d_MEC:
planc_sto2_d:
        .space 4
planc_eno2_d:
d_BS:
planc_sto3_d:
        .space 4
planc_eno3_d:
d_FNO:
planc_sto4_d:
        .space 4
planc_eno4_d:
d_WONE:
planc_sto5_d:
        .space 4
planc_eno5_d:
d_CRLF:
planc_sto6_d:
        .space 2
planc_eno6_d:
planc_sync0_d:
        .text
planc_sync0_t:
p_OP:
        ents $64:w
planc_late0_b0_t:
        go L0:b
L1:
        entd
        l =: b.32
        w1 =: b.12
        w set1 d_MR
        w1 =: d_MEC
        clrk
        jumpg b.32
L0:
        w stz b.24
        w move b.20,b.28
        w stz d_MR
        w move $40,b.36
        by bmove vd_0,b.40,$12
        by bmove vd_1,b.52,$12
        call ndlib_MON_P,$9,b.36,b.24,b.28,ind(b.40),ind(b.44),ind(b.48),ind(b.52),ind(b.56),ind(b.60)
        if -k go M0:b
        call L1,$0
M0:
        w move b.24,d_FNO
        ret
planc_sync1_t:
p_CL:
        ents $32:w
planc_late1_b0_t:
        w move b.20,b.24
        w move $35,b.28
        call ndlib_MON_P,$2,b.28,b.24
        if k ret
        ret
planc_sync2_t:
p_FS:
        ents $40:w
planc_late2_b0_t:
        go L2:b
L3:
        entd
        l =: b.32
        w1 =: b.12
        w set1 d_MR
        w1 =: d_MEC
        w1 =: d_WONE
        clrk
        jumpg b.32
L2:
        w move $2,b.24
        w move b.20,b.28
        w move $-7,d_BS
        w stz d_MR
        w stz d_MEC
        call 0xf80000d7,$3,b.24,b.28,d_BS
        if -k go M1:b
        call L3,$0
M1:
        w1 =: d_WONE
        ret
planc_sync3_t:
p_REP:
        ents $24:w
planc_late3_b0_t:
        r := b.8
        w set1 r.20
        by bmove vd_2,r.24,$12
        w move b.20,r.36
        call ndlib_UTI4,$0
        if k ret
        w comp2 d_MR,$1
        if >< go L5:b
        r := b.8
        w set1 r.20
        by bmove vd_3,r.24,$12
        by bmove vd_4,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        go L4:b
L5:
        r := b.8
        w set1 r.20
        by bmove vd_5,r.24,$12
        by bmove vd_6,r.36,$12
        call ndlib_UTBY,$0
        if k ret
L4:
        r := b.8
        w set1 r.20
        by bmove vd_7,r.24,$12
        by bmove vd_8,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_9,r.24,$12
        w move d_MEC,r.36
        call ndlib_UTI4,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_10,r.24,$12
        by bmove vd_11,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_12,r.24,$12
        w move d_BS,r.36
        call ndlib_UTI4,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_13,r.24,$12
        by bmove vd_14,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_15,r.24,$12
        w move d_WONE,r.36
        call ndlib_UTI4,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_16,r.24,$12
        by bmove vd_17,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        ret
planc_sync4_t:
        .globl planc_start
planc_start:
p_MAIN:
        init d_STACK,$20:w,$1604:h
planc_late4_b3_t:
        w1 := $0
        by move $13,d_CRLF(r1)
        w2 := $1
        by move $10,d_CRLF(r2)
        r := b.8
        w set1 r.20
        call p_OP,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_18,r.24,$12
        by bmove vd_19,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_20,r.24,$12
        w move d_FNO,r.36
        call ndlib_UTI4,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_21,r.24,$12
        by bmove vd_22,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w move d_FNO,r.20
        call p_FS,$0
        if k ret
        r := b.8
        w set1 r.20
        call p_REP,$0
        if k ret
        r := b.8
        w move d_FNO,r.20
        call p_CL,$0
        if k ret
        r := b.8
        w move $2,r.20
        call p_OP,$0
        if k ret
        r := b.8
        w move d_FNO,r.20
        call p_FS,$0
        if k ret
        r := b.8
        w move $2,r.20
        call p_REP,$0
        if k ret
        r := b.8
        w move d_FNO,r.20
        call p_CL,$0
        if k ret
        r := b.8
        w set1 r.20
        call p_FS,$0
        if k ret
        r := b.8
        w move $3,r.20
        call p_REP,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_23,r.24,$12
        by bmove vd_24,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_25,r.24,$12
        by bmove vd_26,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call 0xf8000000,$0
planc_sync5_t:
        .data
s_0:
        .byte 71, 53, 48, 51, 68, 39
s_1:
        .byte 68, 65, 84, 65, 39
        .align 2
vd_0:   .long s_0, 0, 5
vd_1:   .long s_1, 0, 4
planc_sync1_d:
planc_sync2_d:
planc_sync3_d:
s_2:
        .byte 73, 50
        .align 2
vd_2:   .long s_2, 0, 1
s_4:
        .byte 65, 50
s_3:
        .byte 32, 82
        .align 2
vd_3:   .long s_4, 0, 1
vd_4:   .long s_3, 0, 1
s_6:
        .byte 65, 50
s_5:
        .byte 32, 78
        .align 2
vd_5:   .long s_6, 0, 1
vd_6:   .long s_5, 0, 1
s_8:
        .byte 65, 49
s_7:
        .byte 32
        .align 2
vd_7:   .long s_8, 0, 1
vd_8:   .long s_7, 0, 0
s_9:
        .byte 79, 54
        .align 2
vd_9:   .long s_9, 0, 1
s_11:
        .byte 65, 49
s_10:
        .byte 32
        .align 2
vd_10:   .long s_11, 0, 1
vd_11:   .long s_10, 0, 0
s_12:
        .byte 79, 49, 50
        .align 2
vd_12:   .long s_12, 0, 2
s_14:
        .byte 65, 49
s_13:
        .byte 32
        .align 2
vd_13:   .long s_14, 0, 1
vd_14:   .long s_13, 0, 0
s_15:
        .byte 79, 49, 50
        .align 2
vd_15:   .long s_15, 0, 2
s_16:
        .byte 65, 50
        .align 2
vd_16:   .long s_16, 0, 1
vd_17:   .long d_CRLF, 0, 1
planc_sync4_d:
s_18:
        .byte 65, 50
s_17:
        .byte 70, 32
        .align 2
vd_18:   .long s_18, 0, 1
vd_19:   .long s_17, 0, 1
s_19:
        .byte 79, 54
        .align 2
vd_20:   .long s_19, 0, 1
s_20:
        .byte 65, 50
        .align 2
vd_21:   .long s_20, 0, 1
vd_22:   .long d_CRLF, 0, 1
s_22:
        .byte 65, 51
s_21:
        .byte 69, 78, 68
        .align 2
vd_23:   .long s_22, 0, 1
vd_24:   .long s_21, 0, 2
s_23:
        .byte 65, 50
        .align 2
vd_25:   .long s_23, 0, 1
vd_26:   .long d_CRLF, 0, 1
planc_sync5_d:
        .text
planc_text_end:
        .data
planc_data_end:
