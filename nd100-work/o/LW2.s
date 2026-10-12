# module LW2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A4
	.space 2
Lv2:			# B4
	.space 2
Lv3:			# C4
	.space 2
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
	ldd Lp3
	std i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp2
	rand st dd
	rand sl da
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd Lp9
	rora st dd
	rora sl da
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd i Lp4
	rexo st dd
	rexo sl da
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd Lp12
	rand st dd
	rand sl da
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	ldd i Lp2
	copy sd dt
	copy sa dl
	ldd i Lp4
	rora st dd
	rora sl da
	copy sd dt
	copy sa dl
	ldd Lp14
	rora st dd
	rora sl da
	std i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	ldd i Lp5
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	jpl i Lp16
Lp0:	.word _5INIT
Lp1:	.word 1
	.word 4464
Lp2:	.word Lv1
Lp3:	.word 0
	.word 255
Lp4:	.word Lv2
Lp5:	.word Lv3
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5ERET
Lp9:	.word 0
	.word 3
Lp10:	.word Lt1
Lp11:	.word Lt2
Lp12:	.word 15
	.word 16960
Lp13:	.word Lt3
Lp14:	.word 0
	.word 1
Lp15:	.word Lt4
Lp16:	.word _5QUIT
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
