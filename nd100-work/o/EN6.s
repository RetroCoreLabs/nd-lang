# module EN6: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# LOWPART
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 7
	lda ,b -120
	.word 0154760
	copy sd dt
	copy sa dl
	ldd ,b -122
	radd st dd
	radd adc sl da
	std ,b -118
	ldd Lp1
	ldx ,b -126
	std ,x 6
	ldd ,b -118
	jpl i Lp2
	jpl i Lp3
	copy sd da
	sta ,b -116
	jpl i Lp4
Lp0:	.word _5ENTR
Lp1:	.word 0
	.word 1000
Lp2:	.word _5IMOD
Lp3:	.word _5ERET
Lp4:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp5
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	ldd Lp6
	ldx ,b -126
	std ,x 6
	saa 5
	sta ,x 8
	jpl i Lp7
	jpl i Lp8
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	jpl i Lp12
Lp5:	.word _5INIT
Lp6:	.word 1
	.word 4464
Lp7:	.word Lr0
Lp8:	.word _5ERET
Lp9:	.word Lv1
Lp10:	.word Lt0
Lp11:	.word _5UTI4
Lp12:	.word _5QUIT
Lt0:
	.word 0x4937
