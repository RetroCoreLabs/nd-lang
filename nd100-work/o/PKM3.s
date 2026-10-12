# module PKM3: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# F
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
	sta i Lp1
	saa 1
	ldx Lp2
	ldt ,x 0
	.word 0174376
	stt ,x 0
	ldt ,x 0
	.word 0174076
	stt ,x 0
	sta i Lp3
	blda 0 da
	ldt ,x 0
	.word 0176276
	stt ,x 0
	lda i Lp1
	sat 3
	skp dt lst sa
	jmp Ll0
	saa 1
	jmp Ll1
Ll0:
	saa 0
Ll1:
	blda 0 da
	ldt ,x 0
	.word 0176376
	stt ,x 0
	lda ,x 0
	sha zin shr 15
	sta i Lp3
	lda ,x 0
	sha 8
	sha zin shr 15
	sta i Lp3
	lda ,x 0
	sha zin shr 15
	bset bcm 0 da
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda i Lp3
	sta ,x 10
	jpl i Lp7
	jpl i Lp8
	ldx Lp2
	lda ,x 0
	sha zin shr 15
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp3
	sta ,x 10
	jpl i Lp7
	jpl i Lp8
	ldx Lp2
	lda ,x 0
	sha 8
	sha zin shr 15
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp3
	sta ,x 10
	jpl i Lp7
	jpl i Lp8
	jpl i Lp11
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv3
Lp3:	.word Lv2
Lp6:	.word Lt0
Lp7:	.word _5UTBO
Lp8:	.word _5ERET
Lp9:	.word Lt1
Lp10:	.word Lt2
Lp11:	.word _5QUIT
Lt0:
	.word 0x4232
Lt1:
	.word 0x4232
Lt2:
	.word 0x4232
