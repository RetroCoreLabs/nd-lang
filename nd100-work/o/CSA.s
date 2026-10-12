# module CSA: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# PICK
Ll4:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	lda ,b -122
	sta ,b -120
	ldt Lp1
	skp dt mgre sa
	jmp Ll1
	skp da mgre
	jmp Ll1
	copy sa dx
	ldx ,x i Lp3
	jmp ,x 0
Ll2:
	saa 20
	sta ,b -119
	jmp Ll0
Ll3:
	saa 50
	sta ,b -119
	jmp Ll0
Ll1:
	saa 99
	sta ,b -119
Ll0:
	jpl i Lp5
Lp0:	.word _5ENTR
Lp1:	.word 255
Lp3:	.word Lb0
Lp5:	.word _5LEAV
Lb0:
	.word Ll1
	.word Ll1
	.word Ll2
	.word Ll1
	.word Ll1
	.word Ll3
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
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
	jpl i Lp6
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 2
	ldx ,b -126
	sta ,x 6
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
	saa 5
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl i Lp8
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl i Lp8
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl i Lp8
	sta i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp11
	jpl i Lp8
	jpl i Lp15
Lp6:	.word _5INIT
Lp7:	.word Lr0
Lp8:	.word _5ERET
Lp9:	.word Lv1
Lp10:	.word Lt1
Lp11:	.word _5UTI4
Lp12:	.word Lt2
Lp13:	.word Lt3
Lp14:	.word Lt4
Lp15:	.word _5QUIT
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
