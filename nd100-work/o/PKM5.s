# module PKM5: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# VA
	.space 1
Lv3:			# VB
	.space 1
Lv4:			# PP
	.space 1
Lr0:			# GETA
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	lda i ,b -122
	sha 1
	sha zin shr 13
	sta ,b -120
	lda i ,b -122
	sha 4
	sha shr 12
	add ,b -120
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# SETA
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 2
	lda ,b -121
	sad shr 3
	lda i ,b -122
	sha rot 1
	sad 3
	sha rot 12
	sta i ,b -122
	saa 1
	ldt i ,b -122
	.word 0174276
	stt i ,b -122
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# LREC
Ll4:
	copy ad1 sl dx
	jpl i Lp4
	.word 5
	lda ,b -122
	sad shr 3
	lda ,b -120
	sha rot 1
	sad 3
	sha rot 12
	sta ,b -120
	saa 1
	ldt ,b -120
	.word 0174376
	stt ,b -120
	saa -2
	sad shr 4
	lda ,b -120
	sha rot 4
	sad 4
	sha rot 8
	sta ,b -120
	lda ,b -120
	sha 1
	sha zin shr 13
	sta ,b -118
	lda ,b -120
	sha 4
	sha shr 12
	add ,b -118
	sta ,b -119
	lda ,b -120
	.word 0175375
	jmp Ll3
	lda ,b -119
	aaa 10
	sta ,b -119
Ll3:
Ll2:
	lda ,b -119
	jpl i Lp6
Lp4:	.word _5ENTR
Lp6:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp7
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	lda Lp8
	sta i Lp9
	saa 2
	ldx i Lp9
	sad shr 3
	lda ,x 0
	sha rot 1
	sad 3
	sha rot 12
	sta ,x 0
	saa 1
	ldt ,x 0
	.word 0174276
	stt ,x 0
	saa -4
	sad shr 4
	lda ,x 0
	sha rot 4
	sad 4
	sha rot 8
	sta ,x 0
	lda ,x 0
	sha 1
	sha zin shr 13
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
	jpl i Lp12
	jpl i Lp13
	ldx i Lp9
	lda ,x 0
	sha 4
	sha shr 12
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
	jpl i Lp25
	jpl i Lp26
	ldx i Lp9
	lda ,x 0
	.word 0175275
	jmp Ll6
	saa 7
	sta i Lp10
Ll6:
Ll5:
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
	jpl i Lp25
	jpl i Lp26
	lda Lp8
	ldx ,b -126
	sta ,x 6
	jpl i Lp17
	jpl i Lp26
	sta i Lp10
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
	jpl i Lp25
	jpl i Lp26
	lda Lp19
	ldx ,b -126
	sta ,x 6
	saa 6
	sta ,x 7
	jpl i Lp20
	jpl i Lp26
	ldx Lp19
	lda ,x 0
	sha 1
	sha zin shr 13
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp25
	jpl i Lp26
	ldx Lp19
	lda ,x 0
	jmp Lk3
Lp7:	.word _5INIT
Lp8:	.word Lv2
Lp9:	.word Lv4
Lp10:	.word Lv1
Lp11:	.word Lt0
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp14:	.word Lt1
Lp16:	.word Lt2
Lp17:	.word Lr0
Lp18:	.word Lt3
Lp19:	.word Lv3
Lp20:	.word Lr1
Lp21:	.word Lt4
Lk3:
	.word 0175275
	jmp Ll8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	ldd Lp24
	std ,x 10
	jpl i Lp12
	jpl i Lp13
Ll8:
Ll7:
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp27
	jpl i Lp13
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	jpl i Lp29
Lp23:	.word Lt5
Lp24:	.word 0
	.word 8
Lp25:	.word _5UTI4
Lp26:	.word _5ERET
Lp27:	.word Lr2
Lp28:	.word Lt6
Lp29:	.word _5QUIT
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
Lt5:
	.word 0x4934
Lt6:
	.word 0x4934
