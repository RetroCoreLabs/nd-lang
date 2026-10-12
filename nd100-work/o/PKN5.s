# module PKN5: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# E
	.space 1
Lv3:			# VC
	.space 6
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
	lda Lp1
	sta i Lp2
	saa 1
	ldx Lp3
	copy sx dt
	sax 0
	sbyt
	lda i Lp2
	ldx Lp3
	copy sx dt
	sax 1
	sbyt
	lda Lp4
	ldx Lp3
	sad shr 12
	lda ,x 1
	sad 12
	sha rot 4
	sta ,x 1
	saa 1
	ldt ,x 1
	.word 0174236
	stt ,x 1
	saa -4
	sad shr 3
	lda ,x 1
	sha rot 13
	sad 3
	sta ,x 1
	saa -5
	copy sx dt
	sax 4
	sbyt
	lda i Lp2
	ldx Lp3
	copy sx dt
	sax 5
	sbyt
	saa 2
	ldx Lp3
	sad shr 2
	lda ,x 3
	sad 2
	sha rot 14
	sta ,x 3
	lda i Lp2
	sta ,x 4
	saa -7
	copy sx dt
	sax 10
	sbyt
	ldx Lp3
	lda ,x 0
	sha zin shr 8
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx Lp3
	lda ,x 0
	sha 8
	sha zin shr 8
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
	jpl i Lp6
	jpl i Lp7
	ldx Lp3
	lda ,x 1
	sha zin shr 4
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
	jpl i Lp6
	jpl i Lp7
	ldx Lp3
	lda ,x 1
	sha 13
	sha shr 13
	sta i Lp2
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
	jpl i Lp12
	jpl i Lp13
	ldx Lp3
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 200
Lp2:	.word Lv1
Lp3:	.word Lv3
Lp4:	.word 4000
Lp5:	.word Lt0
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word Lt1
Lp9:	.word Lt2
Lp10:	.word Lt3
Lk0:
	lda ,x 2
	sha shr 8
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx Lp3
	lda ,x 2
	sha 8
	sha zin shr 8
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx Lp3
	lda ,x 3
	sha zin shr 14
	sta i Lp15
	sat 2
	skp da eql st
	jmp Ll1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	ldd Lp18
	std ,x 10
	jpl i Lp6
	jpl i Lp7
Ll1:
Ll0:
	ldx Lp3
	lda ,x 3
	sha zin shr 14
	sat 2
	skp da eql st
	jmp Ll3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	ldd Lp21
	std ,x 10
	jpl i Lp6
	jpl i Lp7
Ll3:
Ll2:
	ldx Lp3
	lda ,x 4
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx Lp3
	lda ,x 5
	sha shr 8
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	jpl i Lp24
Lp11:	.word Lt4
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp14:	.word Lt5
Lp15:	.word Lv2
Lp17:	.word Lt6
Lp18:	.word 0
	.word 33
Lp20:	.word Lt7
Lp21:	.word 0
	.word 34
Lp22:	.word Lt8
Lp23:	.word Lt9
Lp24:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
Lt3:
	.word 0x4936
Lt4:
	.word 0x4936
Lt5:
	.word 0x4936
Lt6:
	.word 0x4936
Lt7:
	.word 0x4936
Lt8:
	.word 0x4936
Lt9:
	.word 0x4936
