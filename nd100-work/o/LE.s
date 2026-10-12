# module LE: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G4
	.space 2
Lv2:			# H4
	.space 2
Lv3:			# LA
	.space 6
Lv4:			# I
	.space 1
Lr0:			# ADD4
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 8
	ldd ,b -122
	copy sd dt
	copy sa dl
	ldd ,b -120
	radd st dd
	radd adc sl da
	std ,b -116
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# TWICE
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 2
	std ,b -122
	copy sd dt
	copy sa dl
	ldd ,b -122
	radd st dd
	radd adc sl da
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# WR
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 4
	ldd Lp5
	std ,b -122
	ldd ,b -120
	rinc dd
	radd adc da
	std ,b -120
	jpl i Lp6
Lp4:	.word _5ENTR
Lp5:	.word 1
	.word 12241
Lp6:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp7
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	ldd Lp8
	std i Lp9
	ldx ,b -126
	std ,x 6
	ldd Lp10
	std ,x 8
	jpl i Lp11
	jpl i Lp12
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	ldd i Lp13
	jpl i Lp16
	jpl i Lp12
	std i Lp9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	ldd i Lp13
	ldx ,b -126
	std ,x 8
	jpl i Lp18
	jpl i Lp12
	ldx ,b -126
	ldd ,x 6
	std i Lp9
	ldd ,x 8
	std i Lp13
	saa 1
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	ldd i Lp9
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	ldd i Lp9
	sax 2
	std ,x i Lp21
	saa 2
	sta i Lp22
	sha 1
	sta ,b -122
	ldd i Lp13
	ldx ,b -122
	std ,x i Lp21
	lda i Lp22
	sha 1
	sta ,b -122
	sax 2
	ldd ,x i Lp21
	copy sd dt
	copy sa dl
	ldx ,b -122
	ldd ,x i Lp21
	radd st dd
	radd adc sl da
	sax 6
	std ,x i Lp21
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	sax 6
	ldd ,x i Lp21
	ldx ,b -126
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	jpl i Lp24
Lp7:	.word _5INIT
Lp8:	.word 1
	.word 34464
Lp9:	.word Lv1
Lp10:	.word 0
	.word 5
Lp11:	.word Lr0
Lp12:	.word _5ERET
Lp13:	.word Lv2
Lp14:	.word Lt0
Lp15:	.word _5UTI4
Lp16:	.word Lr1
Lp17:	.word Lt1
Lp18:	.word Lr2
Lp19:	.word Lt2
Lp20:	.word Lt3
Lp21:	.word Lv3-2
Lp22:	.word Lv4
Lp23:	.word Lt4
Lp24:	.word _5QUIT
Lt0:
	.word 0x4931
	.word 0x3000
Lt1:
	.word 0x4931
	.word 0x3000
Lt2:
	.word 0x4931
	.word 0x3000
Lt3:
	.word 0x4931
	.word 0x3000
Lt4:
	.word 0x4931
	.word 0x3000
