# module PW2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# B1
	.space 155
Lv2:			# X
	.space 1
Lr0:			# SUB
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	lda ,b -120
	sta i Lp1
	jpl i Lp2
Lp0:	.word _5ENTR
Lp1:	.word Lv2
Lp2:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp3
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	lda Lp4
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	jpl i Lp6
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	lda Lp4
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	jpl i Lp6
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp19
	jpl i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp9
	jmp Lk1
Lp3:	.word _5INIT
Lp4:	.word 309
Lp5:	.word Lv1
Lp6:	.word Lr0
Lp7:	.word _5ERET
Lp8:	.word Lt0
Lp9:	.word Lv2
Lp10:	.word _5UTI4
Lp11:	.word Lt1
Lp12:	.word Lt2
Lp13:	.word Lt3
Lp14:	.word Lt4
Lp15:	.word Lt5
Lp16:	.word Lt6
Lp17:	.word Lt7
Lp18:	.word Lt8
Lk1:
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	lda Lp4
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	jpl i Lp6
	jpl i Lp7
	lda Lp4
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	jpl i Lp6
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp10
	jpl i Lp7
	lda Lp4
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	jpl i Lp6
	jpl i Lp7
	jpl i Lp28
Lp19:	.word _5UTI4
Lp20:	.word _5ERET
Lp22:	.word Lt9
Lp23:	.word Lt10
Lp24:	.word Lt11
Lp25:	.word Lt12
Lp26:	.word Lt13
Lp27:	.word Lt14
Lp28:	.word _5QUIT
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
Lt12:
	.word 0x4936
Lt13:
	.word 0x4936
Lt14:
	.word 0x4936
