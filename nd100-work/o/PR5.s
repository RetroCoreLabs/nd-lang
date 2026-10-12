# module PR5: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# K
	.space 1
Lr0:			# DOWN
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	lda ,b -122
	skp lst sa
	jmp Ll1
	saa 1
	sta i Lp2
Ll1:
Ll0:
	lda ,b -122
	sta ,b -120
	add i Lp2
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	jmp Lk0
Lp0:	.word _5ENTR
Lp2:	.word Lv1
Lp3:	.word Lv2
Lk0:
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	lda i Lp2
	add ,b -120
	sta i Lp3
	jpl i Lp4
Lp4:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp5
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	sta i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp8
	jpl i Lp9
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp10
	jpl i Lp9
	jpl i Lp11
Lp5:	.word _5INIT
Lp6:	.word Lv1
Lp7:	.word Lt0
Lp8:	.word Lr0
Lp9:	.word _5ERET
Lp10:	.word _5UTI4
Lp11:	.word _5QUIT
Lt0:
	.word 0x4936
