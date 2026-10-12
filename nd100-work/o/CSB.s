# module CSB: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# CR
Ll6:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	stz ,b -120
	lda ,b -122
	sat 15
	skp dt mgre sa
	jmp Ll1
	skp da mgre
	jmp Ll1
	copy sa dx
	ldx ,x i Lp2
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
	saa 4
	sta ,b -120
Ll0:
	jpl i Lp4
Lp0:	.word _5ENTR
Lp2:	.word Lb0
Lp4:	.word _5LEAV
Lb0:
	.word Ll2
	.word Ll1
	.word Ll3
	.word Ll3
	.word Ll3
	.word Ll1
	.word Ll1
	.word Ll4
	.word Ll1
	.word Ll4
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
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
	ldx ,b -126
	stz ,x 6
	jpl i Lp6
	jpl i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp6
	jpl i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp6
	jpl i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 8
	ldx ,b -126
	sta ,x 6
	jpl i Lp6
	jpl i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 15
	ldx ,b -126
	sta ,x 6
	jpl i Lp6
	jpl i Lp7
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	jpl i Lp15
Lp5:	.word _5INIT
Lp6:	.word Lr0
Lp7:	.word _5ERET
Lp8:	.word Lv1
Lp9:	.word Lt1
Lp10:	.word _5UTI4
Lp11:	.word Lt2
Lp12:	.word Lt3
Lp13:	.word Lt4
Lp14:	.word Lt5
Lp15:	.word _5QUIT
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
Lt5:
	.word 0x4937
