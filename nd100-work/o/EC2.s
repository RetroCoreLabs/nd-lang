# module EC2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# F
Ll4:
	copy ad1 sl dx
	jpl i Lp0
	.word 10
	copy sb da
	aaa -116
	sta ,b -120
	stz ,b -118
	stz ,b -117
	lda ,b -117
	ldt ,b -122
	skp dt gre sa
	jmp Ll3
Ll2:
	lda ,b -117
	sta ,b -119
	sax 1
	stz ,x i ,b -120
	lda ,b -117
	add ,b -118
	sta ,b -118
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -122
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	lda ,b -122
	sta ,b -119
	sax 2
	stz ,x i ,b -120
	lda ,b -122
	add ,b -118
	sta ,b -118
	add ,b -119
	jpl i Lp2
Lp0:	.word _5ENTR
Lp2:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp3
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp4
	jpl i Lp5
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
	jpl i Lp5
	jpl i Lp9
Lp3:	.word _5INIT
Lp4:	.word Lr0
Lp5:	.word _5ERET
Lp6:	.word Lv1
Lp7:	.word Lt0
Lp8:	.word _5UTI4
Lp9:	.word _5QUIT
Lt0:
	.word 0x4937
