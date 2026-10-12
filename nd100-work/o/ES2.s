# module ES2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# PICK
Ll5:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	ldx ,b -122
	ldx ,x i Lp1
	jmp ,x 0
Ll2:
	saa 1
	sta ,b -120
	jmp Ll0
Ll3:
	saa 2
	sta ,b -120
	jmp Ll0
Ll4:
	saa 3
	sta ,b -120
	jmp Ll0
Ll1:
Ll0:
	jpl i Lp3
Lp0:	.word _5ENTR
Lp1:	.word Lb0
Lp3:	.word _5LEAV
Lb0:
	.word Ll2
	.word Ll3
	.word Ll4
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp4
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp5
	jpl i Lp6
	sta i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp6
	jpl i Lp10
Lp4:	.word _5INIT
Lp5:	.word Lr0
Lp6:	.word _5ERET
Lp7:	.word Lv1
Lp8:	.word Lt1
Lp9:	.word _5UTI4
Lp10:	.word _5QUIT
Lt1:
	.word 0x4934
