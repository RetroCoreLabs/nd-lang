# module N100A: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 7
	sta i Lp1
	lda Lp2
	sta i Lp3
	add i Lp1
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp3
	sub i Lp1
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	mpy i Lp3
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp3
	.word 0154760
	ldt i Lp1
	rdiv st
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	aaa 5
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp3
	aaa -5
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	mpy Lp13
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp3
	.word 0154760
	sat 9
	rdiv st
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 300
Lp3:	.word Lv2
Lp4:	.word Lv3
Lp5:	.word Lt0
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word Lt1
Lp9:	.word Lt2
Lp10:	.word Lt3
Lp11:	.word Lt4
Lp12:	.word Lt5
Lp13:	.word 9
Lp14:	.word Lt6
Lk0:
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda Lp18
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp3
	sha 1
	add i Lp1
	aaa -5
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	add i Lp3
	sta ,b -122
	lda i Lp3
	sub i Lp1
	mpy ,b -122
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	copy cm1 ad1 sa da
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda Lp23
	sub i Lp1
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	saa 100
	.word 0154760
	ldt i Lp1
	rdiv st
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	add Lp26
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp28
	aaa -9
	sta ,b -122
	lda i Lp29
	.word 0154760
	jmp Lk1
Lp15:	.word Lt7
Lp16:	.word _5UTI4
Lp17:	.word _5ERET
Lp18:	.word 64536
Lp19:	.word Lt8
Lp20:	.word Lt9
Lp21:	.word Lt10
Lp22:	.word Lt11
Lp23:	.word 1000
Lp24:	.word Lt12
Lp25:	.word Lt13
Lp26:	.word 1000
Lp27:	.word Lt14
Lp28:	.word Lv1
Lp29:	.word Lv2
Lk1:
	ldt ,b -122
	rdiv st
	sta i Lp30
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp30
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
	lda Lp34
	sta i Lp29
	.word 0154760
	ldt i Lp28
	rdiv st
	sta i Lp30
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp30
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp37
	stf ,x 10
	jpl i Lp38
	jpl i Lp17
	jpl i Lp39
Lp30:	.word Lv3
Lp31:	.word Lt15
Lp32:	.word _5UTI4
Lp33:	.word _5ERET
Lp34:	.word 65236
Lp35:	.word Lt16
Lp36:	.word Lt17
Lp37:	.word Lt18
Lp38:	.word _5UTBY
Lp39:	.word _5QUIT
Lt0:
	.word 0x4938
Lt1:
	.word 0x4938
Lt2:
	.word 0x4938
Lt3:
	.word 0x4938
Lt4:
	.word 0x4938
Lt5:
	.word 0x4938
Lt6:
	.word 0x4938
Lt7:
	.word 0x4938
Lt8:
	.word 0x4938
Lt9:
	.word 0x4938
Lt10:
	.word 0x4938
Lt11:
	.word 0x4938
Lt12:
	.word 0x4938
Lt13:
	.word 0x4938
Lt14:
	.word 0x4938
Lt15:
	.word 0x4938
Lt16:
	.word 0x4938
Lt17:
	.word 0x4135
Lt18:
	.word 0x444f
	.word 0x4e45
	.word 0x2e00
