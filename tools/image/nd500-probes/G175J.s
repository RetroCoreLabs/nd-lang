# G175J.s: G321J.s with every call 0xf80000d1 (321B) made call 0xf800007d (175B UserDef5) - a direct CALLG to segment 31
# ND-500 code for PLANC module MG321H - made by the new PLANC compiler
        .data
d_STACK:
planc_sto0_d:
        .space 1604
planc_eno0_d:
d_BUF:
planc_sto1_d:
        .space 64
planc_eno1_d:
d_MR:
planc_sto2_d:
        .space 4
planc_eno2_d:
d_MEC:
planc_sto3_d:
        .space 4
planc_eno3_d:
d_D:
planc_sto4_d:
        .space 8
planc_eno4_d:
d_CRLF:
planc_sto5_d:
        .space 2
planc_eno5_d:
planc_sync0_d:
        .text
planc_sync0_t:
p_FILL:
        ents $24:w
planc_late0_b0_t:
        w stz b.20
L2:
        w1 := b.20
        w move $1515870810,d_BUF(r1)
        w loopi b.20,$15,L2:b
L3:
L0:
L1:
        w stz d_MR
        w stz d_MEC
        ret
planc_sync1_t:
p_CA:
        ents $48:w
planc_late1_b0_t:
        go L4:b
L5:
        entd
        l =: b.28
        w1 =: b.12
        w set1 d_MR
        w1 =: d_MEC
        clrk
        jumpg b.28
L4:
        call p_FILL,$0
        if -k go M0:b
        call L5,$0
M0:
        w set1 b.20
        w stz b.24
        w move $209,b.32
        by bmove vd_0,b.36,$12
        call 0xf800007d,$3,b.20,b.24,d_BUF
        if -k go M1:b
        call L5,$0
M1:
        ret
planc_sync2_t:
p_CB:
        ents $44:w
planc_late2_b0_t:
        go L6:b
L7:
        entd
        l =: b.36
        w1 =: b.12
        w set1 d_MR
        w1 =: d_MEC
        clrk
        jumpg b.36
L6:
        call p_FILL,$0
        if -k go M2:b
        call L7,$0
M2:
        w set1 b.28
        w move b.20,b.32
        r := $d_D
        w move b.24,r.0
        w2 := $0
        w2 laddr d_BUF(r2)
        w2 =: r.4
        w move $209,b.40
        call 0xf800007d,$3,b.28,b.32,d_D
        if -k go M3:b
        call L7,$0
M3:
        ret
planc_sync3_t:
p_SHOW:
        ents $28:w
planc_late3_b0_t:
        w comp2 d_MR,$1
        if >< go L9:b
        r := b.8
        w set1 r.20
        by bmove vd_1,r.24,$12
        by bmove vd_2,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        go L8:b
L9:
        r := b.8
        w set1 r.20
        by bmove vd_3,r.24,$12
        by bmove vd_4,r.36,$12
        call ndlib_UTBY,$0
        if k ret
L8:
        r := b.8
        w set1 r.20
        by bmove vd_5,r.24,$12
        by bmove vd_6,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_7,r.24,$12
        w move d_MEC,r.36
        call ndlib_UTI4,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_8,r.24,$12
        by bmove vd_9,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        w stz b.20
L12:
        w1 := b.20
        w move d_BUF(r1),b.24
        r := b.8
        w set1 r.20
        by bmove vd_10,r.24,$12
        by bmove vd_11,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_12,r.24,$12
        w2 := b.24
        w sha r2,$-16
        w2 and $65535
        w2 =: r.36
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
        w2 := b.24
        w2 and $65535
        w2 =: r.36
        call ndlib_UTI4,$0
        if k ret
        w comp2 b.20,$7
        if >< go L15:b
        r := b.8
        w set1 r.20
        by bmove vd_16,r.24,$12
        by bmove vd_17,r.36,$12
        call ndlib_UTBY,$0
        if k ret
L15:
L14:
        w loopi b.20,$15,L12:h
planc_jmp0_t:
L13:
L10:
L11:
        r := b.8
        w set1 r.20
        by bmove vd_18,r.24,$12
        by bmove vd_19,r.36,$12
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
        call p_CA,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_20,r.24,$12
        by bmove vd_21,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w stz r.20
        w move $48,r.24
        call p_CB,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_22,r.24,$12
        by bmove vd_23,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w stz r.20
        w move $10,r.24
        call p_CB,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_24,r.24,$12
        by bmove vd_25,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        w move $48,r.24
        call p_CB,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_26,r.24,$12
        by bmove vd_27,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_28,r.24,$12
        by bmove vd_29,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_30,r.24,$12
        by bmove vd_31,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call 0xf8000000,$0
planc_sync5_t:
        .data
planc_sync1_d:
        .align 2
vd_0:   .long d_BUF, 0, 15
planc_sync2_d:
planc_sync3_d:
s_1:
        .byte 65, 50
s_0:
        .byte 32, 82
        .align 2
vd_1:   .long s_1, 0, 1
vd_2:   .long s_0, 0, 1
s_3:
        .byte 65, 50
s_2:
        .byte 32, 78
        .align 2
vd_3:   .long s_3, 0, 1
vd_4:   .long s_2, 0, 1
s_5:
        .byte 65, 49
s_4:
        .byte 32
        .align 2
vd_5:   .long s_5, 0, 1
vd_6:   .long s_4, 0, 0
s_6:
        .byte 79, 49, 50
        .align 2
vd_7:   .long s_6, 0, 2
s_7:
        .byte 65, 50
        .align 2
vd_8:   .long s_7, 0, 1
vd_9:   .long d_CRLF, 0, 1
s_9:
        .byte 65, 49
s_8:
        .byte 32
        .align 2
vd_10:   .long s_9, 0, 1
vd_11:   .long s_8, 0, 0
s_10:
        .byte 79, 54
        .align 2
vd_12:   .long s_10, 0, 1
s_12:
        .byte 65, 49
s_11:
        .byte 32
        .align 2
vd_13:   .long s_12, 0, 1
vd_14:   .long s_11, 0, 0
s_13:
        .byte 79, 54
        .align 2
vd_15:   .long s_13, 0, 1
s_14:
        .byte 65, 50
        .align 2
vd_16:   .long s_14, 0, 1
vd_17:   .long d_CRLF, 0, 1
s_15:
        .byte 65, 50
        .align 2
vd_18:   .long s_15, 0, 1
vd_19:   .long d_CRLF, 0, 1
planc_sync4_d:
s_17:
        .byte 65, 49
s_16:
        .byte 65
        .align 2
vd_20:   .long s_17, 0, 1
vd_21:   .long s_16, 0, 0
s_19:
        .byte 65, 49
s_18:
        .byte 66
        .align 2
vd_22:   .long s_19, 0, 1
vd_23:   .long s_18, 0, 0
s_21:
        .byte 65, 49
s_20:
        .byte 67
        .align 2
vd_24:   .long s_21, 0, 1
vd_25:   .long s_20, 0, 0
s_23:
        .byte 65, 49
s_22:
        .byte 68
        .align 2
vd_26:   .long s_23, 0, 1
vd_27:   .long s_22, 0, 0
s_25:
        .byte 65, 51
s_24:
        .byte 69, 78, 68
        .align 2
vd_28:   .long s_25, 0, 1
vd_29:   .long s_24, 0, 2
s_26:
        .byte 65, 50
        .align 2
vd_30:   .long s_26, 0, 1
vd_31:   .long d_CRLF, 0, 1
planc_sync5_d:
        .text
planc_text_end:
        .data
planc_data_end:
