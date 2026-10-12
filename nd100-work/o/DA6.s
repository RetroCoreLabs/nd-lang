# module DA6: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# M1
	.space 1
Lv2:			# B1
	.space 3
Lv3:			# M2
	.space 1
Lv4:			# B2
	.space 2
Lv5:			# M3
	.space 1
Lv6:			# B3
	.space 1
Lv7:			# M4
	.space 1
Lv8:			# N1
	.space 5
Lv9:			# M6
	.space 1
Lv10:			# B5
	.word 0x6162
	.word 0x6364
	.word 0x6500
Lv11:			# M7
	.space 1
Lv12:			# B6
	.word 0x0078
	.word 0x797a
Lv13:			# M8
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
	saa 1
	sta i Lp1
	saa 2
	sta i Lp2
	saa 3
	sta i Lp3
	saa 4
	sta i Lp4
	saa 6
	sta i Lp5
	saa 7
	sta i Lp6
	saa 8
	sta i Lp7
	saa 97
	sax 1
	ldt Lp8
	sbyt
	saa 98
	sax 4
	ldt Lp8
	sbyt
	saa 99
	sax 2
	ldt Lp9
	sbyt
	saa 100
	sax 5
	ldt Lp9
	sbyt
	saa 101
	sax 3
	ldt Lp10
	sbyt
	saa 9
	sax -2
	sta ,x i Lp11
	saa 10
	sax 2
	sta ,x i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	saa 4
	copy sa dd
	saa 1
	ldt Lp8
	stf ,x 10
	jpl i Lp13
	jpl i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	saa 5
	copy sa dd
	saa 2
	ldt Lp9
	stf ,x 10
	jpl i Lp13
	jpl i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	saa 3
	copy sa dd
	saa 3
	ldt Lp10
	stf ,x 10
	jpl i Lp13
	jpl i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	saa 3
	copy sa dd
	saa 1
	ldt Lp18
	stf ,x 10
	jpl i Lp13
	jpl i Lp14
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp1
	add i Lp2
	add i Lp3
	add i Lp4
	add i Lp5
	add i Lp6
	add i Lp7
	.word 0154760
	std ,x 10
	jpl i Lp20
	jpl i Lp14
	jpl i Lp21
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv3
Lp3:	.word Lv5
Lp4:	.word Lv7
Lp5:	.word Lv9
Lp6:	.word Lv11
Lp7:	.word Lv13
Lp8:	.word Lv2
Lp9:	.word Lv4-1
Lp10:	.word Lv6-1
Lp11:	.word Lv8+2
Lp12:	.word Lt0
Lp13:	.word _5UTBY
Lp14:	.word _5ERET
Lp15:	.word Lt1
Lp16:	.word Lt2
Lp17:	.word Lt3
Lp18:	.word Lv12
Lp19:	.word Lt4
Lp20:	.word _5UTI4
Lp21:	.word _5QUIT
Lt0:
	.word 0x4134
Lt1:
	.word 0x4134
Lt2:
	.word 0x4131
Lt3:
	.word 0x4133
Lt4:
	.word 0x4934
