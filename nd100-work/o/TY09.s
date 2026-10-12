# module TY09: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# I
	.space 1
Lv2:			# H
	.space 1
Lv3:			# B
	.space 1
Lv4:			# L
	.space 2
Lv5:			# R
	.space 1
Lr0:			# SETW
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	saa 1
	sta ,b -122
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# SETH
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 1
	saa 1
	sta ,b -122
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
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
	stz i Lp5
	stz i Lp6
	stz i Lp7
	ldd Lp8
	std i Lp9
	jpl i Lp10
	jpl i Lp11
	ldx ,b -126
	lda ,x 6
	.word 0154760
	std i Lp9
	jpl i Lp12
Lp4:	.word _5INIT
Lp5:	.word Lv1
Lp6:	.word Lv2
Lp7:	.word Lv3
Lp8:	.word 0
	.word 0
Lp9:	.word Lv4
Lp10:	.word Lr0
Lp11:	.word _5ERET
Lp12:	.word _5QUIT
