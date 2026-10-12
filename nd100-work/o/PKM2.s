# module PKM2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# M
	.space 1
Lv3:			# VA
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 5
	ldx Lp1
	sad shr 3
	lda ,x 0
	sha rot 1
	sad 3
	sha rot 12
	sta ,x 0
	saa -3
	sad shr 4
	lda ,x 0
	sha rot 4
	sad 4
	sha rot 8
	sta ,x 0
	saa 9
	sad shr 4
	lda ,x 0
	sha rot 9
	sad 4
	sha rot 3
	sta ,x 0
	saa 6
	sad shr 3
	lda ,x 0
	sha rot 13
	sad 3
	sta ,x 0
	lda ,x 0
	sha 1
	sha zin shr 13
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp3
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	ldx Lp1
	lda ,x 0
	sha 4
	sha shr 12
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	ldx Lp1
	lda ,x 0
	sha 9
	sha zin shr 12
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	ldx Lp1
	lda ,x 0
	sha 13
	sha zin shr 13
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	ldx Lp1
	lda ,x 0
	sha 1
	sha zin shr 13
	aaa 1
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	ldx Lp1
	lda ,x 0
	sha 9
	sha zin shr 12
	add i Lp2
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv3
Lp2:	.word Lv1
Lp3:	.word Lt0
Lp4:	.word _5UTI4
Lp5:	.word _5ERET
Lp6:	.word Lt1
Lp7:	.word Lt2
Lp8:	.word Lt3
Lp9:	.word Lt4
Lk0:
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
	jpl i Lp4
	jpl i Lp5
	ldx Lp1
	lda ,x 0
	sha 1
	sha zin shr 13
	aaa 1
	sad shr 3
	lda ,x 0
	sha rot 1
	sad 3
	sha rot 12
	sta ,x 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	ldx Lp1
	lda ,x 0
	sha 1
	sha zin shr 13
	swap cld sa dd
	ldx ,b -126
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	ldx Lp1
	lda ,x 0
	sha 1
	sha zin shr 13
	sad shr 3
	lda ,x 0
	sha rot 13
	sad 3
	sta ,x 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	ldx Lp1
	lda ,x 0
	sha 13
	sha zin shr 13
	swap cld sa dd
	ldx ,b -126
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	jpl i Lp16
Lp10:	.word Lv2
Lp11:	.word Lt5
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp14:	.word Lt6
Lp15:	.word Lt7
Lp16:	.word _5QUIT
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
Lt7:
	.word 0x4934
