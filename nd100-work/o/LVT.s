# module LVT: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# BAD
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	sat 1
	skp dt lst sa
	jmp Ll1
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -122
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word _5ERET
Lp3:	.word _5LEAV
Lr1:			# HANDLED
Ll9:
	copy ad1 sl dx
	jpl i Lp4
	.word 13
	copy sb da
	aaa -114
	sta ,b -120
	aaa 3
	sta ,b -118
	jmp Ll3
Ll4:
	copy sl dx
	stx ,b -116
	sta ,b -123
	saa 1
	sta ,b -117
	jmp i ,b -116
Ll3:
	stz ,b -117
	lda ,b -122
	sax 0
	sta ,x i ,b -120
	stz ,b -119
	lda ,b -122
	aaa 1
	sta ,b -115
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll8
Ll7:
	lda ,b -119
	sax 0
	sta ,x i ,b -118
	copy sa dx
	copy ad1 sx da
	sta ,b -119
	ldt ,b -115
	skp dx eql st
	jmp Ll7
Ll8:
Ll5:
Ll6:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl Ll4
	sax 1
	sta ,x i ,b -118
	sax 0
	lda ,x i ,b -120
	sax 0
	add ,x i ,b -118
	sax 1
	add ,x i ,b -118
	jpl i Lp8
Lp4:	.word _5ENTR
Lp7:	.word Lr0
Lp8:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp9
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp10
	jpl i Lp11
	sta i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp12
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp11
	jpl i Lp15
Lp9:	.word _5INIT
Lp10:	.word Lr1
Lp11:	.word _5ERET
Lp12:	.word Lv1
Lp13:	.word Lt0
Lp14:	.word _5UTI4
Lp15:	.word _5QUIT
Lt0:
	.word 0x4937
