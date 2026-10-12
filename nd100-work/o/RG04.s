# module RG04: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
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
	lda Lp2
	sta i Lp3
	add i Lp1
	skp lst sa
	jmp Ll1
	saa 1
	sta i Lp5
Ll1:
Ll0:
	lda i Lp1
	aaa -7
	jaf Ll3
	saa 2
	sta i Lp5
Ll3:
Ll2:
	lda i Lp3
	sub i Lp1
	jap Ll5
	saa 3
	sta i Lp5
Ll5:
Ll4:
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
Ll6:
	lda i Lp1
	aaa -1
	sta i Lp1
	jaz Ll7
	jmp Ll6
Ll7:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
Ll8:
	lda i Lp1
	aaa 1
	sta i Lp1
	skp gre sa
	jmp Ll9
	jmp Ll8
Ll9:
Ll10:
	lda i Lp1
	jan Ll11
	aaa -1
	sta i Lp1
	jmp Ll10
Ll11:
Ll12:
	lda i Lp1
	jap Ll13
	aaa 1
	sta i Lp1
	jmp Ll12
Ll13:
Ll14:
	lda i Lp1
	jaf Ll15
	aaa 1
	sta i Lp1
	jmp Ll14
Ll15:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	jpl i Lp18
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 300
Lp3:	.word Lv2
Lp5:	.word Lv3
Lp8:	.word Lt0
Lp9:	.word _5UTI4
Lp10:	.word _5ERET
Lp12:	.word Lt1
Lp17:	.word Lt2
Lp18:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
Lt2:
	.word 0x4934
