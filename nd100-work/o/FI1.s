# module FI1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# I
	.space 1
Lv3:			# ONE
	.space 1
Lv4:			# TWO
	.space 1
Lv5:			# FIVE
	.space 3
Lv6:			# BUF
	.word 0x4142
	.word 0x4344
	.word 0x4546
	.word 0x4748
	.word 0x494a
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 7
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 2
	sta i Lp1
	copy sa dx
	ldt Lp2
	lbyt
	sta ,b -122
	stz ,b -121
Ll0:
	ldx ,b -121
	sat 0
	skp dt gre sx
	jmp Ll1
	lda ,b -122
	ldt Lp4
	sbyt
	copy ad1 sx da
	sta ,b -121
	jmp Ll0
Ll1:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp4
	stf ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx i Lp1
	aax 1
	ldt Lp2
	lbyt
	sta ,b -121
	stz ,b -120
Ll2:
	ldx ,b -120
	sat 0
	skp dt gre sx
	jmp Ll3
	lda ,b -121
	ldt Lp4
	sbyt
	copy ad1 sx da
	sta ,b -120
	jmp Ll2
Ll3:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp4
	stf ,x 10
	jpl i Lp6
	jpl i Lp7
	sax 4
	ldt Lp2
	lbyt
	sta ,b -120
	stz ,b -119
Ll4:
	ldx ,b -119
	sat 0
	skp dt gre sx
	jmp Ll5
	lda ,b -120
	ldt Lp4
	sbyt
	copy ad1 sx da
	sta ,b -119
	jmp Ll4
Ll5:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp4
	stf ,x 10
	jpl i Lp6
	jpl i Lp7
	saa 75
	sta i Lp12
	stz ,b -119
Ll6:
	ldx ,b -119
	sat 0
	skp dt gre sx
	jmp Ll7
	lda i Lp12
	ldt Lp4
	sbyt
	copy ad1 sx da
	sta ,b -119
	jmp Ll6
Ll7:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp4
	stf ,x 10
	jpl i Lp6
	jpl i Lp7
	stz ,b -119
Ll8:
	ldx ,b -119
	sat 0
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv2
Lp2:	.word Lv6
Lp4:	.word Lv3
Lp5:	.word Lt0
Lp6:	.word _5UTBY
Lp7:	.word _5ERET
Lp9:	.word Lt1
Lp11:	.word Lt2
Lp12:	.word Lv1
Lp14:	.word Lt3
Lk0:
	skp dt gre sx
	jmp Ll9
	saa 72
	ldt Lp4
	sbyt
	copy ad1 sx da
	sta ,b -119
	jmp Ll8
Ll9:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp4
	stf ,x 10
	jpl i Lp6
	jpl i Lp7
	stz ,b -119
Ll10:
	ldx ,b -119
	sat 1
	skp dt gre sx
	jmp Ll11
	lda i Lp12
	ldt Lp20
	sbyt
	copy ad1 sx da
	sta ,b -119
	jmp Ll10
Ll11:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 10
	jpl i Lp6
	jpl i Lp7
	stz ,b -119
Ll12:
	ldx ,b -119
	sat 4
	skp dt gre sx
	jmp Ll13
	saa 72
	ldt Lp23
	sbyt
	copy ad1 sx da
	sta ,b -119
	jmp Ll12
Ll13:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp23
	stf ,x 10
	jpl i Lp6
	jpl i Lp7
	ldx i Lp1
	ldt Lp2
	lbyt
	sta ,b -119
	stz ,b -118
Ll14:
	ldx ,b -118
	sat 4
	skp dt gre sx
	jmp Ll15
	lda ,b -119
	ldt Lp23
	sbyt
	copy ad1 sx da
	sta ,b -118
	jmp Ll14
Ll15:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp23
	stf ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp12
	aaa 1
	sta ,b -118
	stz ,b -117
Ll16:
	ldx ,b -117
	sat 0
	skp dt gre sx
	jmp Ll17
	lda ,b -118
	ldt Lp4
	sbyt
	copy ad1 sx da
	sta ,b -117
	jmp Ll16
Ll17:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp29
	stf ,x 10
	jpl i Lp17
	jpl i Lp18
	jpl i Lp30
	jmp Lk1
Lp16:	.word Lt4
Lp17:	.word _5UTBY
Lp18:	.word _5ERET
Lp20:	.word Lv4
Lp21:	.word Lt5
Lp23:	.word Lv5
Lp24:	.word Lt6
Lp26:	.word Lt7
Lp28:	.word Lt8
Lp29:	.word Lv3
Lp30:	.word _5QUIT
Lk1:
Lt0:
	.word 0x4131
Lt1:
	.word 0x4131
Lt2:
	.word 0x4131
Lt3:
	.word 0x4131
Lt4:
	.word 0x4131
Lt5:
	.word 0x4132
Lt6:
	.word 0x4135
Lt7:
	.word 0x4135
Lt8:
	.word 0x4131
