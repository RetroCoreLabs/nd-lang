# module PX1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
	.space 1
Lv4:			# D
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 7
	sta i Lp1
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	copy sa dt
	lda i Lp2
	skp da lst st
	jmp Ll1
	saa 1
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv4
Lp2:	.word Lv1
Lp3:	.word Lv2
Lk0:
	sta i Lp5
Ll1:
Ll0:
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	lda i Lp2
	aaa 1
	sta i Lp3
	jmp Lk1
Lp5:	.word Lv3
Lk1:
	lda i Lp6
	aaa 1
	sta i Lp7
	lda i Lp6
	aaa 1
	sta i Lp7
	lda i Lp6
	aaa 1
	sta i Lp7
	lda i Lp6
	aaa 1
	sta i Lp7
	lda i Lp6
	aaa 1
	sta i Lp7
	lda i Lp6
	aaa 1
	sta i Lp7
	lda i Lp6
	aaa 1
	sta i Lp7
	lda i Lp6
	aaa 1
	sta i Lp7
	lda i Lp6
	aaa 1
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	jpl i Lp11
Lp6:	.word Lv1
Lp7:	.word Lv2
Lp8:	.word Lt0
Lp9:	.word _5UTI4
Lp10:	.word _5ERET
Lp11:	.word _5QUIT
Lt0:
	.word 0x4934
