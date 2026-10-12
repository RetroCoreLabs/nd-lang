# module DB2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
	.space 1
Lv4:			# P
	.space 1
Lv5:			# Q
	.space 1
Lv6:			# R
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
	saa 3
	sta i Lp1
	saa 5
	sta i Lp2
	saa 1
	sta i Lp3
	stz i Lp4
	and i Lp4
	sta i Lp5
	jaz Ll1
	saa 1
	sta i Lp7
	jmp Ll0
Ll1:
	saa 2
	sta i Lp7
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
	lda i Lp3
	ora i Lp4
	sta i Lp5
	jaz Ll3
	saa 3
	sta i Lp7
	jmp Ll2
Ll3:
	saa 4
	sta i Lp7
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp3
	bset bcm 0 da
	sta i Lp5
	jaz Ll5
	saa 5
	sta i Lp7
	jmp Ll4
Ll5:
	saa 6
	sta i Lp7
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp3
	jaz Ll7
	lda i Lp4
	jaz Ll7
	saa 7
	sta i Lp7
	jmp Ll6
Ll7:
	saa 8
	sta i Lp7
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp3
	jaf Ll20
	lda i Lp4
	jaz Ll9
Ll20:
	saa 9
	sta i Lp7
	jmp Ll8
Ll9:
	saa 10
	sta i Lp7
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv2
Lp3:	.word Lv4
Lp4:	.word Lv5
Lp5:	.word Lv6
Lp7:	.word Lv3
Lp9:	.word Lt0
Lp10:	.word _5UTI4
Lp11:	.word _5ERET
Lp14:	.word Lt1
Lp17:	.word Lt2
Lp20:	.word Lt3
Lp24:	.word Lt4
Lk0:
	jpl i Lp10
	jpl i Lp11
	lda i Lp1
	ldt i Lp2
	skp da lst st
	jmp Ll11
	copy st da
	sat 9
	skp da lst st
	jmp Ll11
	saa 11
	sta i Lp7
	jmp Ll10
Ll11:
	saa 12
	sta i Lp7
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp1
	ldt i Lp2
	skp dt gre sa
	jmp Ll21
	copy st da
	sat 5
	skp da eql st
	jmp Ll13
Ll21:
	saa 13
	sta i Lp7
	jmp Ll12
Ll13:
	saa 14
	sta i Lp7
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp1
	ldt i Lp2
	skp da gre st
	jmp Ll15
	saa 15
	sta i Lp7
	jmp Ll14
Ll15:
	saa 16
	sta i Lp7
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp3
	ldt i Lp4
	skp da eql st
	jmp Ll17
	saa 17
	sta i Lp7
	jmp Ll16
Ll17:
	saa 18
	sta i Lp7
Ll16:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp39
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	lda i Lp3
	ldt i Lp4
	skp da ueq st
	jmp Ll19
	saa 19
	sta i Lp7
	jmp Ll18
Ll19:
	saa 20
	sta i Lp7
Ll18:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp11
	jpl i Lp43
Lp29:	.word Lt5
Lp33:	.word Lt6
Lp36:	.word Lt7
Lp39:	.word Lt8
Lp42:	.word Lt9
Lp43:	.word _5QUIT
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
Lt5:
	.word 0x4934
Lt6:
	.word 0x4934
Lt7:
	.word 0x4934
Lt8:
	.word 0x4934
Lt9:
	.word 0x4934
