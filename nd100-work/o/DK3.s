# module DK3: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# T4
	.space 2
Lv2:			# K4
	.space 2
Lv3:			# M4
	.space 2
Lv4:			# N4
	.space 2
Lv5:			# OK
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
	ldd Lp1
	std i Lp2
	copy sd dt
	copy sa dl
	ldd Lp3
	rand st dd
	rand sl da
	std i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	ldd i Lp4
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd Lp8
	copy sd dt
	copy sa dl
	ldd i Lp2
	rand st dd
	rand sl da
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd Lp11
	copy sd dt
	copy sa dl
	ldd i Lp2
	rora st dd
	rora sl da
	std i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	ldd i Lp12
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd Lp14
	copy sd dt
	copy sa dl
	ldd i Lp2
	rand st dd
	rand sl da
	skp da ueq
	skp dd eql
	jmp Ll1
	stz i Lp16
	jmp Ll0
Ll1:
	saa 1
	sta i Lp16
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	ldd Lp19
	copy sd dt
	copy sa dl
	ldd i Lp4
	rora st dd
	rora sl da
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	jpl i Lp21
Lp0:	.word _5INIT
Lp1:	.word 0
	.word 16640
Lp2:	.word Lv1
Lp3:	.word 0
	.word 255
Lp4:	.word Lv2
Lp5:	.word Lt0
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word 0
	.word 16384
Lp9:	.word Lv3
Lp10:	.word Lt1
Lp11:	.word 0
	.word 255
Lp12:	.word Lv4
Lp13:	.word Lt2
Lp14:	.word 0
	.word 16384
Lp16:	.word Lv5
Lp18:	.word Lt3
Lp19:	.word 0
	.word 16384
Lp20:	.word Lt4
Lp21:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
