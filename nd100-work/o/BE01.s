# module BE01: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lr0:			# R0
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 0
	lda i Lp1
	aaa 1
	sta i Lp1
	jpl i Lp2
Lp0:	.word _5ENTR
Lp1:	.word Lv1
Lp2:	.word _5LEAV
Lr1:			# R1
Ll1:
	copy ad1 sl dx
	jpl i Lp3
	.word 1
	lda ,b -122
	sta i Lp4
	jpl i Lp5
Lp3:	.word _5ENTR
Lp4:	.word Lv1
Lp5:	.word _5LEAV
Lr2:			# R3
Ll2:
	copy ad1 sl dx
	jpl i Lp6
	.word 4
	lda ,b -122
	mpy Lp7
	sta ,b -119
	lda ,b -121
	mpy Lp8
	add ,b -119
	add ,b -120
	sta i Lp9
	jpl i Lp10
Lp6:	.word _5ENTR
Lp7:	.word 100
Lp8:	.word 10
Lp9:	.word Lv1
Lp10:	.word _5LEAV
Lr3:			# SUB
Ll3:
	copy ad1 sl dx
	jpl i Lp11
	.word 3
	lda ,b -122
	sub ,b -121
	jpl i Lp12
Lp11:	.word _5ENTR
Lp12:	.word _5LEAV
Lr4:			# TWICE
Ll4:
	copy ad1 sl dx
	jpl i Lp13
	.word 1
	sta ,b -122
	sha 1
	jpl i Lp14
Lp13:	.word _5ENTR
Lp14:	.word _5LEAV
Lr5:			# ADDTO
Ll5:
	copy ad1 sl dx
	jpl i Lp15
	.word 3
	sta ,b -121
	add ,b -122
	sta ,b -120
	jpl i Lp16
Lp15:	.word _5ENTR
Lp16:	.word _5LEAV
Lr6:			# FACT
Ll8:
	copy ad1 sl dx
	jpl i Lp17
	.word 2
	lda ,b -122
	sat 1
	skp dt gre sa
	jmp Ll7
	saa 1
	jpl i Lp19
Ll7:
Ll6:
	lda ,b -122
	aaa -1
	ldx ,b -126
	sta ,x 6
	jpl Ll8
	jpl i Lp20
	mpy ,b -122
	jpl i Lp19
Lp17:	.word _5ENTR
Lp19:	.word _5LEAV
Lp20:	.word _5ERET
Lr7:			# LOC
Ll9:
	copy ad1 sl dx
	jpl i Lp21
	.word 5
	lda ,b -122
	sta ,b -120
	aaa 1
	sta ,b -119
	saa 3
	sta ,b -118
	add ,b -119
	jpl i Lp22
Lp21:	.word _5ENTR
Lp22:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp23
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	jpl i Lp24
	jpl i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp25
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp29
	jpl i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	lda i Lp27
	sta ,x 7
	saa 3
	sta ,x 8
	jpl i Lp31
	jpl i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp25
	saa 10
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	jpl i Lp33
	jpl i Lp25
	sta i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 10
	sta ,x 7
	jpl i Lp33
	jpl i Lp25
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp28
	jpl i Lp25
	lda i Lp27
	jpl i Lp37
	jpl i Lp25
	sta i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp25
	saa 6
	ldx ,b -126
	sta ,x 6
	jmp Lk8
Lp23:	.word _5INIT
Lp24:	.word Lr0
Lp25:	.word _5ERET
Lp26:	.word Lt0
Lp27:	.word Lv1
Lp28:	.word _5UTI4
Lp29:	.word Lr1
Lp30:	.word Lt1
Lp31:	.word Lr2
Lp32:	.word Lt2
Lp33:	.word Lr3
Lp34:	.word Lv2
Lp35:	.word Lt3
Lp36:	.word Lt4
Lp37:	.word Lr4
Lp38:	.word Lt5
Lk8:
	saa 5
	jpl i Lp39
	jpl i Lp25
	sta i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp25
	saa 6
	ldx ,b -126
	sta ,x 6
	jpl i Lp43
	jpl i Lp25
	sta i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp44
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp25
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp43
	jpl i Lp25
	ldx ,b -126
	sta ,x 6
	copy sx da
	aaa 7
	sta ,b -126
	saa 4
	jpl i Lp37
	jpl i Lp25
	sta ,b -122
	lda ,b -126
	aaa -7
	sta ,b -126
	lda ,b -122
	ldx ,b -126
	sta ,x 7
	jpl i Lp33
	jpl i Lp25
	sta i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp47
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp25
	saa 9
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	jpl i Lp33
	jpl i Lp25
	ldx ,b -126
	sta ,x 6
	copy sx da
	aaa 7
	sta ,b -126
	saa 5
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	jpl i Lp33
	jpl i Lp25
	sta ,b -122
	lda ,b -126
	aaa -7
	sta ,b -126
	lda ,b -122
	ldx ,b -126
	sta ,x 7
	jpl i Lp33
	jpl i Lp25
	sta ,b -122
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	jpl i Lp33
	jpl i Lp25
	mpy Lp48
	add ,b -122
	sta i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp55
	jpl i Lp53
	lda i Lp50
	aaa 1
	jpl i Lp37
	jpl i Lp53
	sta ,b -122
	jmp Lk9
Lp39:	.word Lr5
Lp40:	.word _5ERET
Lp41:	.word Lt6
Lp42:	.word _5UTI4
Lp43:	.word Lr6
Lp44:	.word Lt7
Lp47:	.word Lt8
Lp48:	.word 3
Lp49:	.word Lt9
Lp50:	.word Lv1
Lk9:
	lda i Lp51
	aaa 1
	ldx ,b -126
	sta ,x 6
	lda ,b -122
	jpl i Lp39
	jpl i Lp40
	sta i Lp51
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp54
	stf ,x 7
	lda i Lp51
	.word 0154760
	std ,x 10
	jpl i Lp42
	jpl i Lp40
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp56
	jpl i Lp40
	sta i Lp50
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp57
	stf ,x 7
	lda i Lp50
	.word 0154760
	std ,x 10
	jpl i Lp42
	jpl i Lp40
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp56
	jpl i Lp40
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp43
	jpl i Lp40
	sta ,b -122
	lda i Lp51
	sub ,b -122
	sta i Lp50
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp59
	stf ,x 7
	lda i Lp50
	.word 0154760
	std ,x 10
	jpl i Lp42
	jpl i Lp40
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp43
	jpl i Lp40
	sta ,b -122
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp43
	jpl i Lp40
	sta ,b -121
	lda ,b -122
	sub ,b -121
	sta i Lp50
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp60
	stf ,x 7
	lda i Lp50
	.word 0154760
	std ,x 10
	jpl i Lp42
	jpl i Lp40
	jpl i Lp61
Lp51:	.word Lv2
Lp53:	.word _5ERET
Lp54:	.word Lt10
Lp55:	.word _5UTI4
Lp56:	.word Lr7
Lp57:	.word Lt11
Lp59:	.word Lt12
Lp60:	.word Lt13
Lp61:	.word _5QUIT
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
