# module MB1: ND-100 code for nd100-as, written by plancc
	.text
Lv3:			# STACK
	.space 301
	.globl _SHARED
_SHARED:
Lv4:			# SHARED
	.word 0x0005
Lv5:			# K
	.space 1
Lv6:			# I
	.space 1
	.globl _DBL
_DBL:
Lr2:			# DBL
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	sha 1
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
	.word Lv3
	.word 301
	.word 0
	.word 0
	saa 20
	sax 2
	sta ,x i Lp3
	saa 30
	sax 3
	sta ,x i Lp3
	saa 6
	sta i Lp4
	mpy Lp5
	ldx i Lp4
	sta ,x i Lp3
	saa 6
	copy sa dd
	saa 2
	ldt Lp3
	ldx ,b -126
	stf ,x 6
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
	jpl i Lp27
	jpl i Lp28
	sax 3
	lda ,x i Lp3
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
	jpl i Lp27
	jpl i Lp28
	jpl i Lp12
	jpl i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp27
	jpl i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp27
	jpl i Lp28
	lda i Lp17
	jaz Ll2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	saa 2
	swap cld sa dd
	ldt Lp20
	stf ,x 10
	jpl i Lp21
	jpl i Lp28
	jmp Ll1
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 10
	jpl i Lp21
	jpl i Lp28
Ll1:
	lda i Lp14
	ldx ,b -126
	sta ,x 6
	jpl i Lp25
	jpl i Lp28
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp8
	.word 0154760
	jmp Lk1
Lp2:	.word _5INIT
Lp3:	.word _TAB
Lp4:	.word Lv6
Lp5:	.word 10
Lp6:	.word _USEARR
Lp7:	.word _5ERET
Lp8:	.word Lv5
Lp9:	.word Lt0
Lp10:	.word _5UTI4
Lp11:	.word Lt1
Lp12:	.word _BUMP
Lp13:	.word Lt2
Lp14:	.word Lv4
Lp15:	.word Lt3
Lp16:	.word _LONGERN
Lp17:	.word _FLAG
Lp19:	.word Lt4
Lp20:	.word Lt5
Lp21:	.word _5UTBY
Lp23:	.word Lt6
Lp24:	.word Lt7
Lp25:	.word Lr2
Lp26:	.word Lt8
Lk1:
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	jpl i Lp29
Lp27:	.word _5UTI4
Lp28:	.word _5ERET
Lp29:	.word _5QUIT
Lt0:
	.word 0x4938
Lt1:
	.word 0x4938
Lt2:
	.word 0x4938
Lt3:
	.word 0x4938
Lt4:
	.word 0x4100
Lt5:
	.word 0x5945
	.word 0x5300
Lt6:
	.word 0x4100
Lt7:
	.word 0x4e4f
Lt8:
	.word 0x4938
