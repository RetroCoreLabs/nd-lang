# module DB1: ND-100 code for nd100-as, written by plancc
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
	copy sa dt
	lda i Lp1
	skp da lst st
	jmp Ll10
	saa 1
	jmp Ll11
Ll10:
	saa 0
Ll11:
	sta i Lp5
	lda i Lp1
	skp da eql st
	jmp Ll12
	saa 1
	jmp Ll13
Ll12:
	saa 0
Ll13:
	sta i Lp8
	saa 1
	sta i Lp9
	stz i Lp9
	lda i Lp5
	sta i Lp9
	lda i Lp5
	jaz Ll1
	saa 1
	sta i Lp11
	jmp Ll0
Ll1:
	saa 2
	sta i Lp11
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	lda i Lp8
	jaz Ll3
	saa 3
	sta i Lp11
	jmp Ll2
Ll3:
	saa 4
	sta i Lp11
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	lda i Lp8
	jaf Ll5
	saa 5
	sta i Lp11
Ll5:
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	lda i Lp1
	ldt i Lp2
	skp da gre st
	jmp Ll14
	saa 1
	jmp Ll15
Ll14:
	saa 0
Ll15:
	sta i Lp5
	jaz Ll7
	saa 6
	sta i Lp11
Ll7:
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp30
	lda i Lp1
	jaz Ll16
	saa 1
	jmp Ll17
Ll16:
	saa 0
Ll17:
	sta i Lp8
	jaz Ll9
	saa 7
	sta i Lp11
Ll9:
Ll8:
	saa 1
	ldx ,b -126
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv2
Lp5:	.word Lv4
Lp8:	.word Lv5
Lp9:	.word Lv6
Lp11:	.word Lv3
Lp13:	.word Lt0
Lp14:	.word _5UTI4
Lp15:	.word _5ERET
Lp18:	.word Lt1
Lp20:	.word Lt2
Lp24:	.word Lt3
Lk0:
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	jpl i Lp31
Lp28:	.word Lt4
Lp29:	.word _5UTI4
Lp30:	.word _5ERET
Lp31:	.word _5QUIT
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
