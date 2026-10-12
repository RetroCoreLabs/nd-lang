# module DR6: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# P1
	.space 1
Lv3:			# Q1
	.space 1
Lv4:			# P2
	.space 2
Lv5:			# Q2
	.space 2
Lv6:			# P4
	.space 4
Lv7:			# Q4
	.space 4
Lv8:			# P5
	.space 5
Lv9:			# Q5
	.space 5
Lv10:			# P9
	.space 22
Lv11:			# Q9
	.space 22
Lv12:			# PP
	.space 1
Lr0:			# CP
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 6
	ldx ,b -122
	ldf ,x 0
	stf ,b -120
	lda ,x 3
	sta ,b -117
	ldx ,b -121
	ldf ,b -120
	stf ,x 0
	lda ,b -117
	sta ,x 3
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# MK2
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 4
	lda ,b -122
	sta ,b -120
	lda ,b -122
	aaa 1
	sta ,b -119
	copy sb da
	aaa -120
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp4
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	ldx Lp5
	sta ,x 0
	saa 2
	ldx Lp6
	sta ,x 1
	saa 4
	ldx Lp7
	sta ,x 3
	saa 5
	ldx Lp8
	sta ,x 4
	saa 9
	ldx Lp9
	sta ,x 21
	lda i Lp5
	sta i Lp10
	ldd i Lp6
	std i Lp11
	sax 3
Ll2:
	lda ,x i Lp7
	sta ,x i Lp12
	aax -2
	jpc Ll2
	sax 4
Ll3:
	lda ,x i Lp8
	sta ,x i Lp13
	aax -2
	jpc Ll3
	sax 21
Ll4:
	lda ,x i Lp9
	sta ,x i Lp14
	aax -2
	jpc Ll4
	ldx Lp10
	lda ,x 0
	ldx Lp11
	add ,x 1
	ldx Lp12
	add ,x 3
	ldx Lp13
	add ,x 4
	ldx Lp14
	add ,x 21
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
	jpl i Lp24
	jpl i Lp25
	lda Lp7
	sta i Lp19
	saa 7
	ldx Lp7
	sta ,x 0
	lda i Lp19
	sta ,b -122
	sax 3
Ll5:
	lda ,x i ,b -122
	sta ,x i Lp12
	aax -2
	jpc Ll5
	lda i Lp19
	sta ,b -122
	sax 3
Ll6:
	lda ,x i Lp12
	sta ,x i ,b -122
	aax -2
	jpc Ll6
	lda Lp7
	ldx ,b -126
	sta ,x 6
	lda Lp12
	sta ,x 7
	jpl i Lp20
	jpl i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	ldx Lp12
	lda ,x 0
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	saa 8
	ldx ,b -126
	sta ,x 6
	jpl i Lp22
	jpl i Lp25
	copy sa dx
	ldd ,x 0
	std i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	ldx Lp11
	lda ,x 1
	.word 0154760
	ldx ,b -126
	std ,x 10
	jmp Lk2
Lp4:	.word _5INIT
Lp5:	.word Lv2
Lp6:	.word Lv4
Lp7:	.word Lv6
Lp8:	.word Lv8
Lp9:	.word Lv10
Lp10:	.word Lv3
Lp11:	.word Lv5
Lp12:	.word Lv7
Lp13:	.word Lv9
Lp14:	.word Lv11
Lp15:	.word Lv1
Lp16:	.word Lt0
Lp17:	.word _5UTI4
Lp18:	.word _5ERET
Lp19:	.word Lv12
Lp20:	.word Lr0
Lp21:	.word Lt1
Lp22:	.word Lr1
Lp23:	.word Lt2
Lk2:
	jpl i Lp17
	jpl i Lp18
	jpl i Lp26
Lp24:	.word _5UTI4
Lp25:	.word _5ERET
Lp26:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
