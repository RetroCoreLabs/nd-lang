# module LW1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# T4
	.space 2
Lv2:			# K4
	.space 2
Lv3:			# M4
	.space 2
Lv4:			# OK
	.space 1
Lv5:			# OK2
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
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd Lp8
	rand st dd
	rand sl da
	skp da ueq
	skp dd eql
	jmp Ll1
	stz i Lp10
	jmp Ll0
Ll1:
	saa 1
	sta i Lp10
Ll0:
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd Lp12
	rand st dd
	rand sl da
	skp da ueq
	skp dd eql
	jmp Ll3
	stz i Lp14
	jmp Ll2
Ll3:
	saa 1
	sta i Lp14
Ll2:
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
	jpl i Lp6
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp14
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	jpl i Lp18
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
Lp10:	.word Lv4
Lp12:	.word 0
	.word 2048
Lp14:	.word Lv5
Lp16:	.word Lt1
Lp17:	.word Lt2
Lp18:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
