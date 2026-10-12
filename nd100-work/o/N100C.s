# module N100C: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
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
Ll0:
	lda i Lp1
	aaa 1
	sta i Lp1
	sat 10
	skp da lst st
	jmp Ll1
	lda i Lp3
	aaa 2
	sta i Lp3
	jmp Ll0
Ll1:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
Ll2:
	lda i Lp1
	skp lst sa
	jmp Ll3
	aaa -1
	sta i Lp1
	jmp Ll2
Ll3:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
Ll4:
	lda i Lp1
	aaa 1
	sta i Lp1
	sat 5
	skp da lst st
	jmp Ll5
	lda i Lp3
	aaa 1
	sta i Lp3
	sat 20
	skp da lst st
	jmp Ll5
	jmp Ll4
Ll5:
	saa 99
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
Ll6:
	lda i Lp1
	aaa 3
	sta i Lp1
	sat 30
	skp dt lst sa
	jmp Ll9
	jmp Ll7
Ll9:
Ll8:
	jmp Ll6
Ll7:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jpl i Lp16
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp3:	.word Lv2
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word Lt1
Lp9:	.word Lt2
Lp11:	.word Lt3
Lp12:	.word Lt4
Lp15:	.word Lt5
Lp16:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
Lt3:
	.word 0x4936
Lt4:
	.word 0x4936
Lt5:
	.word 0x4936
