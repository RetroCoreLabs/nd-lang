# ND-500 code for PLANC module MG321K - made by the new PLANC compiler
        .data
d_STACK:
planc_sto0_d:
        .space 1604
planc_eno0_d:
d_BUF:
planc_sto1_d:
        .space 64
planc_eno1_d:
d_SAV:
planc_sto2_d:
        .space 64
planc_eno2_d:
d_MR:
planc_sto3_d:
        .space 4
planc_eno3_d:
d_MEC:
planc_sto4_d:
        .space 4
planc_eno4_d:
d_D:
planc_sto5_d:
        .space 8
planc_eno5_d:
d_CRLF:
planc_sto6_d:
        .space 2
planc_eno6_d:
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
p_KEEP:
        ents $24:w
planc_late2_b0_t:
        w stz b.20
L10:
        w2 := b.20
        w1 := d_BUF(r2)
        w1 =: d_SAV(r2)
        w loopi b.20,$15,L10:b
L11:
L8:
L9:
        ret
planc_sync3_t:
p_BACK:
        ents $24:w
planc_late3_b0_t:
        w stz b.20
L14:
        w2 := b.20
        w1 := d_SAV(r2)
        w1 =: d_BUF(r2)
        w loopi b.20,$15,L14:b
L15:
L12:
L13:
        w stz d_MR
        w stz d_MEC
        ret
planc_sync4_t:
p_WC:
        ents $48:w
planc_late4_b0_t:
        go L16:b
L17:
        entd
        l =: b.40
        w1 =: b.12
        w set1 d_MR
        w1 =: d_MEC
        clrk
        jumpg b.40
L16:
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
        call L17,$0
M0:
        ret
planc_sync5_t:
p_WA:
        ents $56:w
planc_late5_b0_t:
        go L18:b
L19:
        entd
        l =: b.36
        w1 =: b.12
        w set1 d_MR
        w1 =: d_MEC
        clrk
        jumpg b.36
L18:
        w move b.20,b.28
        w move b.24,b.32
        w move $209,b.40
        by bmove vd_0,b.44,$12
        call 0xf80000d1,$3,b.28,b.32,d_BUF
        if -k go M1:b
        call L19,$0
M1:
        ret
planc_sync6_t:
p_SHOW:
        ents $28:w
planc_late6_b0_t:
        w comp2 d_MR,$1
        if >< go L21:b
        r := b.8
        w set1 r.20
        by bmove vd_1,r.24,$12
        by bmove vd_2,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        go L20:b
L21:
        r := b.8
        w set1 r.20
        by bmove vd_3,r.24,$12
        by bmove vd_4,r.36,$12
        call ndlib_UTBY,$0
        if k ret
L20:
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
L24:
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
        if >< go L27:b
        r := b.8
        w set1 r.20
        by bmove vd_16,r.24,$12
        by bmove vd_17,r.36,$12
        call ndlib_UTBY,$0
        if k ret
L27:
L26:
        w loopi b.20,$15,L24:h
planc_jmp0_t:
L25:
L22:
L23:
        r := b.8
        w set1 r.20
        by bmove vd_18,r.24,$12
        by bmove vd_19,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        ret
planc_sync7_t:
p_RD:
        ents $20:w
planc_late7_b0_t:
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
planc_sync8_t:
        .globl planc_start
planc_start:
p_MAIN:
        init d_STACK,$20:w,$1604:h
planc_late8_b3_t:
        w1 := $0
        by move $13,d_CRLF(r1)
        w2 := $1
        by move $10,d_CRLF(r2)
        r := b.8
        w set1 r.20
        by bmove vd_20,r.24,$12
        by bmove vd_21,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        call p_KEEP,$0
        if k ret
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
        by bmove vd_22,r.24,$12
        by bmove vd_23,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_24,r.24,$12
        by bmove vd_25,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        r := b.8
        w move $9216,r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w stz r.24
        w move $10,r.28
        call p_WC,$0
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
        call p_RD,$0
        if k ret
        r := b.8
        w move $13824,r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w set1 r.24
        w move $48,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_30,r.24,$12
        by bmove vd_31,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_32,r.24,$12
        by bmove vd_33,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        r := b.8
        w move $18432,r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w move $2,r.24
        w move $48,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_34,r.24,$12
        by bmove vd_35,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_36,r.24,$12
        by bmove vd_37,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        r := b.8
        w move $27648,r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w stz r.24
        call p_WA,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_38,r.24,$12
        by bmove vd_39,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_40,r.24,$12
        by bmove vd_41,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        r := b.8
        w move $28672,r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w stz r.24
        w stz r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_42,r.24,$12
        by bmove vd_43,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_44,r.24,$12
        by bmove vd_45,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        r := b.8
        w move $29184,r.20
        call p_PAT,$0
        if k ret
        r := b.8
        w move $2,r.20
        w stz r.24
        w move $50,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_46,r.24,$12
        by bmove vd_47,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_48,r.24,$12
        by bmove vd_49,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        call p_BACK,$0
        if k ret
        r := b.8
        w move $2,r.20
        w stz r.24
        w move $48,r.28
        call p_WC,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_50,r.24,$12
        by bmove vd_51,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_SHOW,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_52,r.24,$12
        by bmove vd_53,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call p_RD,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_54,r.24,$12
        by bmove vd_55,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        r := b.8
        w set1 r.20
        by bmove vd_56,r.24,$12
        by bmove vd_57,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call 0xf8000000,$0
planc_sync9_t:
        .data
planc_sync1_d:
planc_sync2_d:
planc_sync3_d:
planc_sync4_d:
planc_sync5_d:
        .align 2
vd_0:   .long d_BUF, 0, 15
planc_sync6_d:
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
planc_sync7_d:
planc_sync8_d:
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
        .byte 65, 49
s_24:
        .byte 69
        .align 2
vd_28:   .long s_25, 0, 1
vd_29:   .long s_24, 0, 0
s_27:
        .byte 65, 49
s_26:
        .byte 70
        .align 2
vd_30:   .long s_27, 0, 1
vd_31:   .long s_26, 0, 0
s_29:
        .byte 65, 49
s_28:
        .byte 71
        .align 2
vd_32:   .long s_29, 0, 1
vd_33:   .long s_28, 0, 0
s_31:
        .byte 65, 49
s_30:
        .byte 72
        .align 2
vd_34:   .long s_31, 0, 1
vd_35:   .long s_30, 0, 0
s_33:
        .byte 65, 49
s_32:
        .byte 73
        .align 2
vd_36:   .long s_33, 0, 1
vd_37:   .long s_32, 0, 0
s_35:
        .byte 65, 49
s_34:
        .byte 74
        .align 2
vd_38:   .long s_35, 0, 1
vd_39:   .long s_34, 0, 0
s_37:
        .byte 65, 49
s_36:
        .byte 75
        .align 2
vd_40:   .long s_37, 0, 1
vd_41:   .long s_36, 0, 0
s_39:
        .byte 65, 49
s_38:
        .byte 76
        .align 2
vd_42:   .long s_39, 0, 1
vd_43:   .long s_38, 0, 0
s_41:
        .byte 65, 49
s_40:
        .byte 77
        .align 2
vd_44:   .long s_41, 0, 1
vd_45:   .long s_40, 0, 0
s_43:
        .byte 65, 49
s_42:
        .byte 78
        .align 2
vd_46:   .long s_43, 0, 1
vd_47:   .long s_42, 0, 0
s_45:
        .byte 65, 49
s_44:
        .byte 79
        .align 2
vd_48:   .long s_45, 0, 1
vd_49:   .long s_44, 0, 0
s_47:
        .byte 65, 49
s_46:
        .byte 80
        .align 2
vd_50:   .long s_47, 0, 1
vd_51:   .long s_46, 0, 0
s_49:
        .byte 65, 49
s_48:
        .byte 81
        .align 2
vd_52:   .long s_49, 0, 1
vd_53:   .long s_48, 0, 0
s_51:
        .byte 65, 51
s_50:
        .byte 69, 78, 68
        .align 2
vd_54:   .long s_51, 0, 1
vd_55:   .long s_50, 0, 2
s_52:
        .byte 65, 50
        .align 2
vd_56:   .long s_52, 0, 1
vd_57:   .long d_CRLF, 0, 1
planc_sync9_d:
        .text
planc_text_end:
        .data
planc_data_end:
