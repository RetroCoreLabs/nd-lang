# module BE03: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# GH
	.space 1
Lv3:			# GB
	.space 1
Lr0:			# A1
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	sta ,b -122
	sta ,b -121
	aaa 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# A2
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 2
	sta ,b -122
	sta ,b -121
	aaa 1
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# A3
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 2
	sta ,b -122
	saa 1
	sta ,b -121
	add ,b -122
	jpl i Lp5
Lp4:	.word _5ENTR
Lp5:	.word _5LEAV
Lr3:			# A4
Ll3:
	copy ad1 sl dx
	jpl i Lp6
	.word 3
	lda ,b -122
	add ,b -121
	jpl i Lp7
Lp6:	.word _5ENTR
Lp7:	.word _5LEAV
Lr4:			# A5
Ll4:
	copy ad1 sl dx
	jpl i Lp8
	.word 2
	sta ,b -121
	add ,b -122
	sta i Lp9
	jpl i Lp10
Lp8:	.word _5ENTR
Lp9:	.word Lv1
Lp10:	.word _5LEAV
Lr5:			# A6
Ll5:
	copy ad1 sl dx
	jpl i Lp11
	.word 2
	lda ,b -122
	jpl i Lp12
Lp11:	.word _5ENTR
Lp12:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp13
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 5
	sta i Lp14
	lda Lp15
	sta i Lp16
	lda i Lp14
	jpl i Lp17
	jpl i Lp18
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp18
	lda Lp22
	jpl i Lp23
	jpl i Lp18
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	lda i Lp16
	jpl i Lp25
	jpl i Lp37
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	lda i Lp14
	ldx ,b -126
	sta ,x 6
	lda i Lp16
	sta ,x 7
	jpl i Lp27
	jpl i Lp37
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	lda i Lp14
	ldx ,b -126
	sta ,x 6
	lda i Lp16
	jpl i Lp29
	jpl i Lp37
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	lda Lp31
	ldx ,b -126
	sta ,x 6
	jpl i Lp32
	jpl i Lp37
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp37
	saa 100
	ldx ,b -126
	sta ,x 6
	lda Lp34
	sta ,x 7
	jpl i Lp27
	jpl i Lp37
	sta i Lp19
	saa 1
	ldx ,b -126
	jmp Lk6
Lp13:	.word _5INIT
Lp14:	.word Lv3
Lp15:	.word 300
Lp16:	.word Lv2
Lp17:	.word Lr0
Lp18:	.word _5ERET
Lp19:	.word Lv1
Lp20:	.word Lt0
Lp21:	.word _5UTI4
Lp22:	.word 1000
Lp23:	.word Lr1
Lp24:	.word Lt1
Lp25:	.word Lr2
Lp26:	.word Lt2
Lp27:	.word Lr3
Lp28:	.word Lt3
Lp29:	.word Lr4
Lp30:	.word Lt4
Lp31:	.word 300
Lp32:	.word Lr5
Lp33:	.word Lt5
Lp34:	.word 32767
Lk6:
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp18
	jpl i Lp38
Lp35:	.word Lt6
Lp36:	.word _5UTI4
Lp37:	.word _5ERET
Lp38:	.word _5QUIT
Lt0:
	.word 0x4938
Lt1:
	.word 0x4938
Lt2:
	.word 0x4938
Lt3:
	.word 0x4938
Lt4:
	.word 0x4938
Lt5:
	.word 0x4938
Lt6:
	.word 0x4938
