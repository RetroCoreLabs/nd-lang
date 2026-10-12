# module N100J: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# W
	.space 1
Lv2:			# K
	.space 1
Lv3:			# U1
	.space 1
Lv4:			# U2
	.space 1
Lv5:			# V1
	.space 1
Lv6:			# V2
	.space 1
Lv7:			# C1
	.space 1
Lv8:			# B1
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	lda Lp1
	sta i Lp2
	saa 100
	sta i Lp3
	lda Lp4
	sta i Lp5
	saa 100
	sta i Lp6
	stz i Lp7
	lda i Lp2
	ldt i Lp3
	skp dt mlst sa
	jmp Ll1
	saa 1
	sta i Lp7
Ll1:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp5
	ldt i Lp6
	skp dt mlst sa
	jmp Ll3
	saa 2
	sta i Lp7
Ll3:
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp5
	sat 100
	skp dt mlst sa
	jmp Ll5
	saa 3
	sta i Lp7
Ll5:
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp5
	ldt Lp16
	skp da mlst st
	jmp Ll7
	saa 4
	sta i Lp7
Ll7:
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	saa -5
	sta i Lp19
	ldt i Lp2
	skp da mlst st
	jmp Ll9
	saa 5
	sta i Lp7
Ll9:
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp19
	ldt i Lp5
	skp da mlst st
	jmp Ll11
	saa 6
	sta i Lp7
Ll11:
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 200
Lp2:	.word Lv3
Lp3:	.word Lv4
Lp4:	.word 60000
Lp5:	.word Lv5
Lp6:	.word Lv6
Lp7:	.word Lv2
Lp9:	.word Lt0
Lp10:	.word _5UTI4
Lp11:	.word _5ERET
Lp13:	.word Lt1
Lp15:	.word Lt2
Lp16:	.word 40000
Lp18:	.word Lt3
Lp19:	.word Lv1
Lp21:	.word Lt4
Lp23:	.word Lt5
Lk0:
	jpl i Lp10
	jpl i Lp11
	saa 2
	sta i Lp26
	sat 1
	skp dt mlst sa
	jmp Ll13
	saa 7
	sta i Lp7
Ll13:
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda Lp29
	sta i Lp30
	ldt i Lp2
	skp da mgre st
	jmp Ll15
	saa 8
	sta i Lp7
Ll15:
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp5
	swap cld sa dd
	std ,b -122
	lda i Lp6
	swap cld sa dd
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp33
	jpl i Lp11
	copy sd da
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp5
	swap cld sa dd
	sat 7
	rdiv st
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp2
	swap cld sa dd
	ldt i Lp3
	rdiv st
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp5
	add i Lp2
	sta i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	jpl i Lp38
Lp26:	.word Lv7
Lp28:	.word Lt6
Lp29:	.word 200
Lp30:	.word Lv8
Lp32:	.word Lt7
Lp33:	.word _5IDV
Lp34:	.word Lt8
Lp35:	.word Lt9
Lp36:	.word Lt10
Lp37:	.word Lt11
Lp38:	.word _5QUIT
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
Lt10:
	.word 0x4936
Lt11:
	.word 0x4936
