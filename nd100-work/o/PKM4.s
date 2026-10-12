# module PKM4: ND-100 code for nd100-as, written by plancc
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
	saa 1
	ldx Lp1
	ldt ,x 0
	.word 0174376
	stt ,x 0
	saa 5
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
	stz i Lp2
	lda ,x 0
	.word 0175375
	jmp Ll1
	saa 1
	sta i Lp2
Ll1:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
	ldx Lp1
	lda ,x 0
	.word 0175075
	jmp Ll3
	saa 2
	sta i Lp2
Ll3:
Ll2:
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
	jpl i Lp16
	jpl i Lp17
	ldx Lp1
	lda ,x 0
	sha 1
	sha zin shr 13
	sat 5
	skp da eql st
	jmp Ll5
	saa 3
	sta i Lp2
Ll5:
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
	ldx Lp1
	lda ,x 0
	sha 4
	sha shr 12
	jap Ll7
	saa 4
	sta i Lp2
Ll7:
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
	ldx Lp1
	lda ,x 0
	.word 0175375
	jmp Ll9
	lda ,x 0
	.word 0175275
	jmp Ll9
	saa 5
	sta i Lp2
	jmp Ll8
Ll9:
	saa 6
	sta i Lp2
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv2
Lp2:	.word Lv1
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp8:	.word Lt1
Lp10:	.word Lt2
Lp12:	.word Lt3
Lp15:	.word Lt4
Lk0:
	jpl i Lp5
	jpl i Lp6
	jpl i Lp18
Lp16:	.word _5UTI4
Lp17:	.word _5ERET
Lp18:	.word _5QUIT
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
