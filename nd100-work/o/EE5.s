# module EE5: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# LINEB
	.space 10
Lv2:			# J
	.space 1
Lv3:			# K
	.space 1
Lr0:			# SHOW
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 8
	saa 4
	sta ,b -119
	saa 8
	sta ,b -118
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	lda ,b -118
	copy sa dd
	lda ,b -119
	ldt ,b -122
	stf ,b -117
	ldf ,b -117
	stf ,x 10
	jpl i Lp2
	jpl i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	saa 7
	copy sa dd
	lda ,b -119
	ldt ,b -122
	stf ,b -117
	ldf ,b -117
	stf ,x 10
	jpl i Lp2
	jpl i Lp3
	jpl i Lp5
Lp0:	.word _5ENTR
Lp1:	.word Lt0
Lp2:	.word _5UTBY
Lp3:	.word _5ERET
Lp4:	.word Lt1
Lp5:	.word _5LEAV
Lt0:
	.word 0x4131
Lt1:
	.word 0x4131
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp6
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 10
	sta i Lp7
	saa 14
	sta i Lp8
	saa 19
	swap cld sa dd
	ldt Lp9
	ldx ,b -126
	stf ,x 6
	saa 19
	swap cld sa dd
	ldt Lp10
	stf ,x 9
	ldd Lp11
	jpl i Lp12
	jpl i Lp13
	saa 19
	swap cld sa dd
	ldt Lp10
	ldx ,b -126
	stf ,x 6
	jpl i Lp14
	jpl i Lp13
	jpl i Lp15
Lp6:	.word _5INIT
Lp7:	.word Lv2
Lp8:	.word Lv3
Lp9:	.word Lt2
Lp10:	.word Lv1
Lp11:	.word 1
	.word 1
Lp12:	.word _5MOVE
Lp13:	.word _5ERET
Lp14:	.word Lr0
Lp15:	.word _5QUIT
Lt2:
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.word 0x696a
	.word 0x6b6c
	.word 0x6d6e
	.word 0x6f70
	.word 0x7172
	.word 0x7374
