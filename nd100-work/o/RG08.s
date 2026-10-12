# module RG08: ND-100 code for nd100-as, written by plancc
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
	lda Lp2
	sta i Lp3
	saa 1
	sta i Lp4
	ldt i Lp3
	skp da lst st
	jmp Ll1
	saa 2
	sta i Lp4
Ll1:
Ll0:
	aaa 1
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	lda i Lp1
	ldt i Lp3
	skp da lst st
	jmp Ll3
	saa 5
	sta i Lp4
	jmp Ll2
Ll3:
	saa 6
	sta i Lp6
Ll2:
	lda i Lp4
	aaa 1
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	saa 5
	sta i Lp1
Ll4:
	lda i Lp1
	aaa 1
	sta i Lp1
	sat 10
	skp da lst st
	jmp Ll5
	jmp Ll4
Ll5:
	aaa 2
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	saa 5
	sta i Lp1
Ll6:
	lda i Lp1
	sat 10
	skp da lst st
	jmp Ll7
	aaa 1
	sta i Lp1
	jmp Ll6
Ll7:
	aaa 2
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp8
	jpl i Lp9
	jpl i Lp17
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 300
Lp3:	.word Lv2
Lp4:	.word Lv4
Lp6:	.word Lv3
Lp7:	.word Lt0
Lp8:	.word _5UTI4
Lp9:	.word _5ERET
Lp12:	.word Lt1
Lp14:	.word Lt2
Lp16:	.word Lt3
Lp17:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
Lt2:
	.word 0x4934
Lt3:
	.word 0x4934
