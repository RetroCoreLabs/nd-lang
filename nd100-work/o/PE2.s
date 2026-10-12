# module PE2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lr0:			# R1
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	lda ,b -122
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	jmp Lk0
Lp0:	.word _5ENTR
Lk0:
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	sat 62
	skp da eql st
	jmp i Lp1
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	sta ,b -120
	aaa 1
	jmp Lk1
Lp1:	.word Ll1
Lk1:
	sta ,b -120
	aaa 1
	sta ,b -120
Ll1:
Ll0:
	jpl i Lp2
Lp2:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp3
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	copy sa dx
	stz ,x 6
	jpl i Lp5
	jpl i Lp6
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp7
	jpl i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 5
	ldx ,b -126
	sta ,x 6
	jpl i Lp5
	jpl i Lp6
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp7
	jpl i Lp6
	jpl i Lp9
Lp3:	.word _5INIT
Lp4:	.word Lt0
Lp5:	.word Lr0
Lp6:	.word _5ERET
Lp7:	.word _5UTI4
Lp8:	.word Lt1
Lp9:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
