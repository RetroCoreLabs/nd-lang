# module PKO1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# F
	.space 1
Lv3:			# G
	.space 1
Lv4:			# VC
	.space 2
Lv5:			# VD
	.space 2
Lv6:			# PP
	.space 1
Lr0:			# SETC
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -121
	ldx ,b -122
	sad shr 12
	lda ,x 1
	sad 12
	sha rot 4
	sta ,x 1
	lda ,b -121
	ldt ,b -122
	sax 1
	sbyt
	lda ,b -121
	ldt ,b -122
	sax 0
	sbyt
	saa 1
	ldx ,b -122
	ldt ,x 1
	.word 0174236
	stt ,x 1
	lda i ,b -122
	sha 8
	sha zin shr 8
	sta i Lp1
	lda ,x 1
	sha zin shr 4
	sta i Lp1
	jpl i Lp2
Lp0:	.word _5ENTR
Lp1:	.word Lv1
Lp2:	.word _5LEAV
Lr1:			# LREC
Ll1:
	copy ad1 sl dx
	jpl i Lp3
	.word 4
	lda ,b -122
	sad shr 12
	lda ,b -119
	sad 12
	sha rot 4
	sta ,b -119
	lda ,b -119
	sha zin shr 4
	aaa 1
	jpl i Lp4
Lp3:	.word _5ENTR
Lp4:	.word _5LEAV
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
	saa 1
	sta i Lp6
	ldx Lp7
	blda 0 da
	ldt ,x 1
	.word 0176236
	stt ,x 1
	lda i Lp6
	sta i Lp8
	ldx Lp9
	ldt ,x 1
	.word 0174006
	stt ,x 1
	saa 1
	ldx Lp7
	ldt ,x 1
	.word 0174226
	stt ,x 1
	lda ,x 1
	sha 13
	sha zin shr 15
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp22
	saa -1
	ldx Lp7
	blda 0 da
	ldt ,x 1
	.word 0176216
	stt ,x 1
	lda ,x 1
	sha 14
	sha shr 15
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp22
	ldx Lp7
	lda ,x 0
	sha 8
	sha rot 8
	sta ,x 0
	ldt ,x 1
	.word 0174036
	stt ,x 1
	lda ,x 1
	sha 12
	sha rot 4
	sta ,x 1
	lda Lp9
	sta i Lp15
	saa 7
	ldx i Lp15
	copy sx dt
	sax 1
	sbyt
	ldx i Lp15
	lda ,x 0
	sha 8
	sha zin shr 8
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp22
	lda Lp9
	ldx ,b -126
	sta ,x 6
	saa 9
	sta ,x 7
	jpl i Lp17
	jpl i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp22
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp19
	jpl i Lp22
	sta i Lp10
	saa 1
	jmp Lk2
Lp5:	.word _5INIT
Lp6:	.word Lv2
Lp7:	.word Lv4
Lp8:	.word Lv3
Lp9:	.word Lv5
Lp10:	.word Lv1
Lp11:	.word Lt0
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp14:	.word Lt1
Lp15:	.word Lv6
Lp16:	.word Lt2
Lp17:	.word Lr0
Lp18:	.word Lt3
Lp19:	.word Lr1
Lk2:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	jpl i Lp23
Lp20:	.word Lt4
Lp21:	.word _5UTI4
Lp22:	.word _5ERET
Lp23:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
Lt2:
	.word 0x4934
Lt3:
	.word 0x4934
Lt4:
	.word 0x4934
