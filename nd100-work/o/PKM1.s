# module PKM1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# VA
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
	saa 6
	sta i Lp1
	saa 5
	ldx Lp2
	sad shr 3
	lda ,x 0
	sha rot 1
	sad 3
	sha rot 12
	sta ,x 0
	lda i Lp1
	sad shr 4
	lda ,x 0
	sha rot 9
	sad 4
	sha rot 3
	sta ,x 0
	saa -3
	sad shr 4
	lda ,x 0
	sha rot 4
	sad 4
	sha rot 8
	sta ,x 0
	lda i Lp1
	sad shr 3
	lda ,x 0
	sha rot 13
	sad 3
	sta ,x 0
	saa 3
	sad shr 3
	lda ,x 0
	sha rot 13
	sad 3
	sta ,x 0
	lda ,x 0
	sha rot 1
	sha 3
	sha rot 12
	sta ,x 0
	lda i Lp1
	aaa 1
	sad shr 3
	lda ,x 0
	sha rot 1
	sad 3
	sha rot 12
	sta ,x 0
	lda ,x 0
	sha 1
	sha zin shr 13
	sta i Lp1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp3
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	ldx Lp2
	lda ,x 0
	sha 4
	sha shr 12
	sta i Lp1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	ldx Lp2
	lda ,x 0
	sha 9
	sha zin shr 12
	sta i Lp1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	ldx Lp2
	lda ,x 0
	sha 13
	sha zin shr 13
	sta i Lp1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	jpl i Lp9
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv2
Lp3:	.word Lt0
Lp4:	.word _5UTI4
Lp5:	.word _5ERET
Lp6:	.word Lt1
Lp7:	.word Lt2
Lp8:	.word Lt3
Lp9:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
Lt2:
	.word 0x4934
Lt3:
	.word 0x4934
