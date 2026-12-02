# ND-500 code for PLANC module MG321L - made by the new PLANC compiler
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
p_PAT:
        ents $32:w
planc_late1_b0_t:
        w stz b.24
L6:
        w1 := $2
        w1 * b.24
        w1 + b.20
        w1 =: b.28
        w sha r1,$16
        w1 + b.28
        w1 + $1
        w2 := b.24
        w1 =: d_BUF(r2)
        w loopi b.24,$15,L6:b
L7:
L4:
L5:
        w stz d_MR
        w stz d_MEC
        ret
planc_sync2_t:
p_WC:
        ents $48:w
planc_late2_b0_t:
        go L8:b
L9:
        entd
        l =: b.40
        w1 =: b.12
        w set1 d_MR
        w1 =: d_MEC
        clrk
        jumpg b.40
L8:
        w move b.20,b.32
        w move b.24,b.36
        r := $d_D
        w move b.28,r.0
        w1 := $0
        w1 laddr d_BUF(r1)
        w1 =: r.4
        w move $209,b.44
        call 0xf80000d1,$3,b.32,b.36,d_D
        if -k go M0:b
        call L9,$0
M0:
        ret
planc_sync3_t:
p_SHOW:
        ents $28:w
planc_late3_b0_t:
        w comp2 d_MR,$1
        if >< go L11:b
        r := b.8
        w set1 r.20
        by bmove vd_0,r.24,$12
        by bmove vd_1,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        go L10:b
L11:
        r := b.8
        w set1 r.20
        by bmove vd_2,r.24,$12
        by bmove vd_3,r.36,$12
        call ndlib_UTBY,$0
        if k ret
L10:
        r := b.8
        w set1 r.20
        by bmove vd_4,r.24,$12
        by bmove vd_5,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_6,r.24,$12
        w move d_MEC,r.36
        call ndlib_UTI4,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_7,r.24,$12
        by bmove vd_8,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        w stz b.20
L14:
        w1 := b.20
        w move d_BUF(r1),b.24
        r := b.8
        w set1 r.20
        by bmove vd_9,r.24,$12
        by bmove vd_10,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_11,r.24,$12
        w2 := b.24
        w sha r2,$-16
        w2 and $65535
        w2 =: r.36
        call ndlib_UTI4,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_12,r.24,$12
        by bmove vd_13,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_14,r.24,$12
        w2 := b.24
        w2 and $65535
        w2 =: r.36
        call ndlib_UTI4,$0
        if k ret
        w comp2 b.20,$7
        if >< go L17:b
        r := b.8
        w set1 r.20
        by bmove vd_15,r.24,$12
        by bmove vd_16,r.36,$12
        call ndlib_UTBY,$0
        if k ret
L17:
L16:
        w loopi b.20,$15,L14:h
planc_jmp0_t:
L15:
L12:
L13:
        r := b.8
        w set1 r.20
        by bmove vd_17,r.24,$12
        by bmove vd_18,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        ret
planc_sync4_t:
p_RD:
        ents $20:w
planc_late4_b0_t:
        call p_FILL,$0
        if k ret
        r := b.8
        w set1 r.20
        w stz r.24
        w move $48,r.28
        call p_WC,$0
        if k ret
        call p_SHOW,$0
        if k ret
        ret
planc_sync5_t:
        .globl planc_start
planc_start:
p_MAIN:
        init d_STACK,$20:w,$1604:h
planc_late5_b3_t:
        w1 := $0
        by move $13,d_CRLF(r1)
        w2 := $1
        by move $10,d_CRLF(r2)
        r := b.8
        w move $4608,r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w stz r.24
        w move $48,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_19,r.24,$12
        by bmove vd_20,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        call p_FILL,$0
        if k ret
        r := b.8
        w set1 r.20
        w stz r.24
        w stz r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_21,r.24,$12
        by bmove vd_22,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        call p_FILL,$0
        if k ret
        r := b.8
        w set1 r.20
        w stz r.24
        w move $50,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_23,r.24,$12
        by bmove vd_24,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        call p_FILL,$0
        if k ret
        r := b.8
        w set1 r.20
        w stz r.24
        w move $9,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_25,r.24,$12
        by bmove vd_26,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w move $9216,r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w stz r.24
        w move $9,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_27,r.24,$12
        by bmove vd_28,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_29,r.24,$12
        by bmove vd_30,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        call p_FILL,$0
        if k ret
        r := b.8
        w set1 r.20
        w move $2,r.24
        w move $48,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_31,r.24,$12
        by bmove vd_32,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        call p_FILL,$0
        if k ret
        r := b.8
        w set1 r.20
        w stz r.24
        w move $-1,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_33,r.24,$12
        by bmove vd_34,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w move $13824,r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w stz r.24
        w move $-1,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_35,r.24,$12
        by bmove vd_36,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_37,r.24,$12
        by bmove vd_38,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        call p_FILL,$0
        if k ret
        r := b.8
        w set1 r.20
        w move $-1,r.24
        w move $48,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_39,r.24,$12
        by bmove vd_40,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w move $18432,r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w move $3,r.24
        w move $48,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_41,r.24,$12
        by bmove vd_42,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w stz r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w stz r.24
        w move $48,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_43,r.24,$12
        by bmove vd_44,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_45,r.24,$12
        by bmove vd_46,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_47,r.24,$12
        by bmove vd_48,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_49,r.24,$12
        by bmove vd_50,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call 0xf8000000,$0
planc_sync6_t:
        .data
planc_sync1_d:
planc_sync2_d:
planc_sync3_d:
s_1:
        .byte 65, 50
s_0:
        .byte 32, 82
        .align 2
vd_0:   .long s_1, 0, 1
vd_1:   .long s_0, 0, 1
s_3:
        .byte 65, 50
s_2:
        .byte 32, 78
        .align 2
vd_2:   .long s_3, 0, 1
vd_3:   .long s_2, 0, 1
s_5:
        .byte 65, 49
s_4:
        .byte 32
        .align 2
vd_4:   .long s_5, 0, 1
vd_5:   .long s_4, 0, 0
s_6:
        .byte 79, 49, 50
        .align 2
vd_6:   .long s_6, 0, 2
s_7:
        .byte 65, 50
        .align 2
vd_7:   .long s_7, 0, 1
vd_8:   .long d_CRLF, 0, 1
s_9:
        .byte 65, 49
s_8:
        .byte 32
        .align 2
vd_9:   .long s_9, 0, 1
vd_10:   .long s_8, 0, 0
s_10:
        .byte 79, 54
        .align 2
vd_11:   .long s_10, 0, 1
s_12:
        .byte 65, 49
s_11:
        .byte 32
        .align 2
vd_12:   .long s_12, 0, 1
vd_13:   .long s_11, 0, 0
s_13:
        .byte 79, 54
        .align 2
vd_14:   .long s_13, 0, 1
s_14:
        .byte 65, 50
        .align 2
vd_15:   .long s_14, 0, 1
vd_16:   .long d_CRLF, 0, 1
s_15:
        .byte 65, 50
        .align 2
vd_17:   .long s_15, 0, 1
vd_18:   .long d_CRLF, 0, 1
planc_sync4_d:
planc_sync5_d:
s_17:
        .byte 65, 49
s_16:
        .byte 65
        .align 2
vd_19:   .long s_17, 0, 1
vd_20:   .long s_16, 0, 0
s_19:
        .byte 65, 49
s_18:
        .byte 66
        .align 2
vd_21:   .long s_19, 0, 1
vd_22:   .long s_18, 0, 0
s_21:
        .byte 65, 49
s_20:
        .byte 67
        .align 2
vd_23:   .long s_21, 0, 1
vd_24:   .long s_20, 0, 0
s_23:
        .byte 65, 49
s_22:
        .byte 68
        .align 2
vd_25:   .long s_23, 0, 1
vd_26:   .long s_22, 0, 0
s_25:
        .byte 65, 49
s_24:
        .byte 69
        .align 2
vd_27:   .long s_25, 0, 1
vd_28:   .long s_24, 0, 0
s_27:
        .byte 65, 49
s_26:
        .byte 70
        .align 2
vd_29:   .long s_27, 0, 1
vd_30:   .long s_26, 0, 0
s_29:
        .byte 65, 49
s_28:
        .byte 71
        .align 2
vd_31:   .long s_29, 0, 1
vd_32:   .long s_28, 0, 0
s_31:
        .byte 65, 49
s_30:
        .byte 72
        .align 2
vd_33:   .long s_31, 0, 1
vd_34:   .long s_30, 0, 0
s_33:
        .byte 65, 49
s_32:
        .byte 73
        .align 2
vd_35:   .long s_33, 0, 1
vd_36:   .long s_32, 0, 0
s_35:
        .byte 65, 49
s_34:
        .byte 74
        .align 2
vd_37:   .long s_35, 0, 1
vd_38:   .long s_34, 0, 0
s_37:
        .byte 65, 49
s_36:
        .byte 75
        .align 2
vd_39:   .long s_37, 0, 1
vd_40:   .long s_36, 0, 0
s_39:
        .byte 65, 49
s_38:
        .byte 76
        .align 2
vd_41:   .long s_39, 0, 1
vd_42:   .long s_38, 0, 0
s_41:
        .byte 65, 49
s_40:
        .byte 77
        .align 2
vd_43:   .long s_41, 0, 1
vd_44:   .long s_40, 0, 0
s_43:
        .byte 65, 49
s_42:
        .byte 78
        .align 2
vd_45:   .long s_43, 0, 1
vd_46:   .long s_42, 0, 0
s_45:
        .byte 65, 51
s_44:
        .byte 69, 78, 68
        .align 2
vd_47:   .long s_45, 0, 1
vd_48:   .long s_44, 0, 2
s_46:
        .byte 65, 50
        .align 2
vd_49:   .long s_46, 0, 1
vd_50:   .long d_CRLF, 0, 1
planc_sync6_d:
        .text
planc_text_end:
        .data
planc_data_end:
