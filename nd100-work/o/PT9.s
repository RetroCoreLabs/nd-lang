# module PT9: ND-100 code for nd100-as, written by plancc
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
	saa 1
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
	saa 9
	sta i Lp4
	lda i Lp2
	ldt i Lp3
	skp da lst st
	jmp i Lp5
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
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv3
Lp2:	.word Lv1
Lp3:	.word Lv2
Lp4:	.word Lv4
Lp5:	.word Ll1
Lk0:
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
	stz i Lp4
	saa 1
	sta i Lp4
	saa 2
	sta i Lp4
	saa 3
	sta i Lp4
	saa 4
	sta i Lp4
Ll1:
Ll0:
	lda i Lp2
	aaa 2
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	jpl i Lp9
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5ERET
Lp9:	.word _5QUIT
Lt0:
	.word 0x4934
