# module LVR: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# INV
Ll4:
	copy ad1 sl dx
	jpl i Lp0
	.word 11
	sta ,b -124
	copy sb da
	aaa -116
	sta ,b -120
	aaa 3
	sta ,b -119
	lda ,b -124
	sta ,b -121
	lda ,b -122
	sax 0
	sta ,x i ,b -120
	stz ,b -118
Ll2:
	lda ,b -122
	add ,b -118
	ldx ,b -118
	sta ,x i ,b -120
	saa 97
	ldt ,b -119
	sbyt
	copy ad1 sx da
	sta ,b -118
	sat 2
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	sax 2
	lda ,x i ,b -120
	sax 1
	ldt ,b -119
	sta ,b -117
	lbyt
	add ,b -117
	add ,b -121
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp2
	.word 9
	.word Lv0
	.word 301
	.word 0
	.word 0
	copy sb da
	aaa -118
	sta ,b -122
	aaa 3
	sta ,b -121
	stz ,b -120
Ll7:
	lda ,b -120
	sha 2
	ldx ,b -120
	sta ,x i ,b -122
	saa 98
	ldt ,b -121
	sbyt
	copy ad1 sx da
	sta ,b -120
	sat 2
	skp dx eql st
	jmp Ll7
Ll8:
Ll5:
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp3
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 7
	ldx ,b -126
	sta ,x 6
	saa 5
	jpl i Lp4
	jpl i Lp5
	sta ,b -119
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -119
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp6
	jpl i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	sax 2
	lda ,x i ,b -122
	sax 2
	ldt ,b -121
	sta ,b -119
	lbyt
	add ,b -119
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp6
	jpl i Lp5
	jpl i Lp8
Lp2:	.word _5INIT
Lp3:	.word Lt0
Lp4:	.word Lr0
Lp5:	.word _5ERET
Lp6:	.word _5UTI4
Lp7:	.word Lt1
Lp8:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
