# ND-500 code for PLANC module LINES - made by the new PLANC compiler
	.stabs	"LINES.PLNC",0144,0,0,0
        .data
d_STACK:
planc_sto0_d:
        .space 1204
planc_eno0_d:
d_N:
planc_sto1_d:
        .space 4
planc_eno1_d:
d_TOTAL:
planc_sto2_d:
        .space 4
planc_eno2_d:
planc_sync0_d:
        .text
planc_sync0_t:
p_TWICE:
	.stabs	"TWICE",044,0,0,p_TWICE
        ents $24:w
planc_late0_b0_t:
        w1 =: b.20
	.stabd	0104,0,06
        w1 * $2
        ret
planc_sync1_t:
p_SHOW:
	.stabs	"SHOW",044,0,0,p_SHOW
        ents $24:w
planc_late1_b0_t:
        w1 =: b.20
	.stabd	0104,0,012
        w1 comp $10
        if <= go L1:b
	.stabd	0104,0,013
        r := b.8
        w set1 r.20
        by bmove vd_0,r.24,$12
        by bmove vd_1,r.36,$12
        call ndlib_UTBY,$0
        if k ret
	.stabd	0104,0,014
L1:
L0:
	.stabd	0104,0,015
        r := b.8
        w set1 r.20
        by bmove vd_2,r.24,$12
        w move b.20,r.36
        call ndlib_UTI4,$0
        if k ret
        ret
planc_sync2_t:
        .globl planc_start
planc_start:
p_MAIN:
	.stabs	"MAIN",044,0,0,p_MAIN
	.stabd	0104,0,021
        init d_STACK,$20:w,$1204:h
planc_late2_b3_t:
	.stabd	0104,0,022
        w stz d_TOTAL
	.stabd	0104,0,024
        w set1 d_N
L4:
	.stabd	0104,0,025
        w1 := d_N
        call p_TWICE,$0
        if k ret
        w1 + d_TOTAL
        w1 =: d_TOTAL
	.stabd	0104,0,024
        w loopi d_N,$5,L4:b
	.stabd	0104,0,026
L5:
L2:
L3:
	.stabd	0104,0,027
        w1 := d_TOTAL
        call p_SHOW,$0
        if k ret
        call 0xf8000000,$0
planc_sync3_t:
        .data
planc_sync1_d:
s_1:
        .byte 65
s_0:
        .byte 32, 98, 105, 103
        .align 2
vd_0:   .long s_1, 0, 0
vd_1:   .long s_0, 0, 3
s_2:
        .byte 73, 54
        .align 2
vd_2:   .long s_2, 0, 1
planc_sync2_d:
planc_sync3_d:
        .data
	.stabs	"STACK:4 bytes(0:300)",046,0,0,d_STACK
	.stabs	"N:4 bytes",046,0,0,d_N
	.stabs	"TOTAL:4 bytes",046,0,0,d_TOTAL
        .text
planc_text_end:
        .data
planc_data_end:
