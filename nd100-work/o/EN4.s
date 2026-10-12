# module EN4: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 2
Lr0:			# TWICE
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	ldd ,b -122
	copy sd dt
	copy sa dl
	ldd ,b -122
	radd st dd
	radd adc sl da
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp2
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	ldd Lp3
	ldx ,b -126
	std ,x 6
	jpl i Lp4
	jpl i Lp5
	std i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	ldd i Lp6
	std ,x 10
	jpl i Lp8
	jpl i Lp5
	jpl i Lp9
Lp2:	.word _5INIT
Lp3:	.word 1
	.word 4464
Lp4:	.word Lr0
Lp5:	.word _5ERET
Lp6:	.word Lv1
Lp7:	.word Lt0
Lp8:	.word _5UTI4
Lp9:	.word _5QUIT
Lt0:
	.word 0x4931
	.word 0x3100
