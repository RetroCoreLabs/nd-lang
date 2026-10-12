# module LD: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A4
	.space 2
Lv2:			# C4
	.space 2
Lv3:			# W
	.space 1
Lv4:			# V
	.space 1
Lv5:			# U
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
	lda Lp1
	sta i Lp2
	.word 0154760
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	.word 0154760
	copy sd dt
	copy sa dl
	ldd i Lp3
	radd st dd
	radd adc sl da
	std i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	ldd i Lp7
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	.word 0154760
	copy sd dt
	copy sa dl
	ldd i Lp3
	radd st dd
	radd adc sl da
	std i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	ldd i Lp7
	std ,x 10
	jpl i Lp20
	jpl i Lp21
	lda Lp10
	sta i Lp11
	swap cld sa dd
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp20
	jpl i Lp21
	lda i Lp11
	swap cld sa dd
	copy sd dt
	copy sa dl
	ldd i Lp3
	radd st dd
	radd adc sl da
	std i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	ldd i Lp7
	std ,x 10
	jpl i Lp20
	jpl i Lp21
	ldd Lp14
	std i Lp3
	copy sd da
	sta i Lp15
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp15
	.word 0154760
	std ,x 10
	jpl i Lp20
	jpl i Lp21
	lda i Lp2
	.word 0154760
	copy sd dt
	copy sa dl
	ldd i Lp3
	skp dl gre sa
	jmp Ll2
	skp da ueq sl
	skp dt mlst sd
	jmp Ll1
Ll2:
	saa 1
	sta i Lp15
	jmp Ll0
Ll1:
	saa 2
	sta i Lp15
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 65236
Lp2:	.word Lv3
Lp3:	.word Lv1
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word Lv2
Lp8:	.word Lt1
Lp9:	.word Lt2
Lp10:	.word 60000
Lp11:	.word Lv5
Lp12:	.word Lt3
Lp13:	.word Lt4
Lp14:	.word 1
	.word 4464
Lp15:	.word Lv4
Lp16:	.word Lt5
Lk0:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp15
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp11
	swap cld sa dd
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	mpy i Lp2
	.word 0154760
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jpl i Lp24
Lp19:	.word Lt6
Lp20:	.word _5UTI4
Lp21:	.word _5ERET
Lp22:	.word Lt7
Lp23:	.word Lt8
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
Lt5:
	.word 0x4938
Lt6:
	.word 0x4934
Lt7:
	.word 0x4938
Lt8:
	.word 0x4931
	.word 0x3000
