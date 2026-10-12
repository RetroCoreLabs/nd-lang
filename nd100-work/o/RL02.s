# module RL02: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# K
	.space 1
Lr0:			# R1
Ll6:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	lda ,b -122
	sta ,b -120
	lda ,b -121
	sta ,b -119
	copy sa dt
	lda ,b -120
	skp da lst st
	jmp Ll1
	saa 1
	sta i Lp2
Ll1:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp3
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda ,b -121
	sta ,b -119
	ldt ,b -120
	skp da lst st
	jmp Ll3
	saa 2
	sta i Lp2
Ll3:
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp2
	.word 0154760
	ldt ,b -120
	rdiv st
	sta ,b -119
	lda i Lp2
	.word 0154760
	rdiv st
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp2
	.word 0154760
	ldt ,b -120
	rdiv st
	sta ,b -119
	saa 5
	sta ,b -120
	lda i Lp2
	.word 0154760
	ldt ,b -120
	rdiv st
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp2
	.word 0154760
	ldt ,b -120
	rdiv st
	sta i Lp8
	skp da lst st
	jmp Ll5
	saa 3
	sta i Lp2
Ll5:
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp16
	lda i Lp2
	.word 0154760
	ldt i Lp13
	rdiv st
	sta ,b -120
	lda i Lp2
	.word 0154760
	rdiv st
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	jmp Lk0
Lp0:	.word _5ENTR
Lp2:	.word Lv1
Lp3:	.word Lt0
Lp4:	.word _5UTI4
Lp5:	.word _5ERET
Lp7:	.word Lt1
Lp8:	.word Lv2
Lp9:	.word Lt2
Lp10:	.word Lt3
Lp12:	.word Lt4
Lp13:	.word Lv3
Lp14:	.word Lt5
Lk0:
	stf ,x 7
	lda i Lp8
	.word 0154760
	std ,x 10
	jpl i Lp4
	jpl i Lp5
	jpl i Lp17
Lp15:	.word _5UTI4
Lp16:	.word _5ERET
Lp17:	.word _5LEAV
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
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp18
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 100
	sta i Lp19
	saa 7
	sta i Lp20
	saa 40
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	jpl i Lp21
	jpl i Lp22
	jpl i Lp23
Lp18:	.word _5INIT
Lp19:	.word Lv1
Lp20:	.word Lv3
Lp21:	.word Lr0
Lp22:	.word _5ERET
Lp23:	.word _5QUIT
