# module N100E: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# K
	.space 1
Lr0:			# ONE
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	aaa 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# TWO
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 3
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp3
	jpl i Lp4
	sta ,b -120
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp3
	jpl i Lp4
	add ,b -120
	jpl i Lp5
Lp2:	.word _5ENTR
Lp3:	.word Lr0
Lp4:	.word _5ERET
Lp5:	.word _5LEAV
Lr2:			# INV
Ll2:
	copy ad1 sl dx
	jpl i Lp6
	.word 2
	sta ,b -121
	mpy Lp7
	add ,b -122
	jpl i Lp8
Lp6:	.word _5ENTR
Lp7:	.word 10
Lp8:	.word _5LEAV
Lr3:			# SHOW
Ll3:
	copy ad1 sl dx
	jpl i Lp9
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp11
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	jpl i Lp14
Lp9:	.word _5ENTR
Lp10:	.word Lt0
Lp11:	.word Lv1
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp14:	.word _5LEAV
Lt0:
	.word 0x4936
Lr4:			# PICK
Ll6:
	copy ad1 sl dx
	jpl i Lp15
	.word 3
	lda ,b -122
	ldt ,b -121
	skp dt lst sa
	jmp Ll5
	jpl i Lp17
	jmp Ll4
Ll5:
	lda ,b -121
	jpl i Lp17
Ll4:
Lp15:	.word _5ENTR
Lp17:	.word _5LEAV
Lr5:			# THREE
Ll7:
	copy ad1 sl dx
	jpl i Lp19
	.word 4
	lda ,b -122
	mpy Lp20
	sta ,b -119
	lda ,b -121
	mpy Lp21
	add ,b -119
	add ,b -120
	sta i Lp22
	jpl i Lp23
Lp19:	.word _5ENTR
Lp20:	.word 100
Lp21:	.word 10
Lp22:	.word Lv1
Lp23:	.word _5LEAV
Lr6:			# DOWN
Ll10:
	copy ad1 sl dx
	jpl i Lp24
	.word 3
	lda ,b -122
	jaf Ll9
	saa 0
	jpl i Lp26
Ll9:
Ll8:
	lda ,b -122
	sta ,b -120
	add i Lp27
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	jmp Lk6
Lp24:	.word _5ENTR
Lp26:	.word _5LEAV
Lp27:	.word Lv1
Lp28:	.word Lv2
Lk6:
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda i Lp27
	add ,b -120
	sta i Lp28
	lda ,b -122
	aaa -1
	ldx ,b -126
	sta ,x 6
	jpl i Lp29
	jpl i Lp30
	add ,b -120
	jpl i Lp26
Lp29:	.word Ll10
Lp30:	.word _5ERET
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp32
	.word 4
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp33
	stz ,b -122
	saa 3
	sta ,b -121
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp34
	jpl i Lp35
	sta i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp36
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp35
	lda i Lp36
	aaa 1
	ldx ,b -126
	sta ,x 6
	lda i Lp33
	jpl i Lp39
	jpl i Lp35
	sta i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	lda i Lp40
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp35
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	jpl i Lp39
	jpl i Lp35
	sta i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp40
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp35
	lda ,b -121
	aaa 1
	sta ,b -120
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	jpl i Lp39
	jpl i Lp35
	sta i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	lda i Lp40
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp35
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp44
	jpl i Lp35
	sta ,b -120
	lda i Lp33
	aaa 1
	sta ,b -119
	lda ,b -120
	sub ,b -119
	sta i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp45
	stf ,x 7
	lda i Lp40
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp35
	lda i Lp33
	aaa 1
	sta ,b -120
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp44
	jpl i Lp35
	sta ,b -119
	lda ,b -120
	sub ,b -119
	jmp Lk8
Lp32:	.word _5INIT
Lp33:	.word Lv1
Lp34:	.word Lr1
Lp35:	.word _5ERET
Lp36:	.word Lv2
Lp37:	.word Lt1
Lp38:	.word _5UTI4
Lp39:	.word Lr2
Lp40:	.word Lv3
Lp41:	.word Lt2
Lp42:	.word Lt3
Lp43:	.word Lt4
Lp44:	.word Lr0
Lp45:	.word Lt5
Lk8:
	sta i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp46
	stf ,x 7
	lda i Lp40
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp35
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp44
	jpl i Lp35
	sta ,b -120
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp44
	jpl i Lp35
	mpy ,b -120
	sta i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp50
	stf ,x 7
	lda i Lp40
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp35
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp44
	jpl i Lp35
	sta ,b -120
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp44
	jpl i Lp35
	sta ,b -119
	lda ,b -120
	.word 0154760
	ldt ,b -119
	rdiv st
	sta i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp51
	stf ,x 7
	lda i Lp40
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp35
	lda i Lp33
	aaa 1
	sta ,b -120
	lda i Lp36
	aaa -2
	sta ,b -119
	lda ,b -120
	sub ,b -119
	sta i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp52
	stf ,x 7
	lda i Lp40
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp35
	lda i Lp36
	aaa 1
	sta ,b -120
	lda ,b -121
	aaa -1
	sta ,b -119
	lda ,b -120
	.word 0154760
	ldt ,b -119
	rdiv st
	sta i Lp40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp53
	stf ,x 7
	lda i Lp40
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp35
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp44
	jpl i Lp35
	ldt ,b -121
	skp dt lst sa
	jmp Ll12
	saa 1
	sta i Lp40
Ll12:
Ll11:
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp44
	jpl i Lp48
	copy sa dt
	lda ,b -121
	jmp Lk9
Lp46:	.word Lt6
Lp48:	.word _5ERET
Lp50:	.word Lt7
Lp51:	.word Lt8
Lp52:	.word Lt9
Lp53:	.word Lt10
Lk9:
	skp dt lst sa
	jmp Ll14
	saa 2
	sta i Lp56
Ll14:
Ll13:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp57
	stf ,x 7
	lda i Lp56
	.word 0154760
	std ,x 10
	jpl i Lp58
	jpl i Lp48
	saa 1
	ldx ,b -126
	sta ,x 6
	copy sx da
	aaa 7
	sta ,b -126
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp60
	jpl i Lp48
	sta ,b -120
	lda ,b -126
	aaa -7
	sta ,b -126
	lda ,b -120
	ldx ,b -126
	sta ,x 7
	lda ,b -121
	sta ,x 8
	jpl i Lp61
	jpl i Lp48
	jpl i Lp62
	jpl i Lp48
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp60
	jpl i Lp48
	ldx ,b -126
	sta ,x 6
	copy sx da
	aaa 7
	sta ,b -126
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp60
	jpl i Lp48
	sta ,b -120
	lda ,b -126
	aaa -7
	sta ,b -126
	lda ,b -120
	ldx ,b -126
	sta ,x 7
	copy sx da
	aaa 8
	sta ,b -126
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp60
	jpl i Lp48
	sta ,b -120
	lda ,b -126
	aaa -8
	sta ,b -126
	lda ,b -120
	ldx ,b -126
	sta ,x 8
	jpl i Lp61
	jpl i Lp48
	jpl i Lp62
	jpl i Lp48
	saa 1
	ldx ,b -126
	sta ,x 6
	copy sx da
	aaa 7
	sta ,b -126
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp60
	jpl i Lp48
	sta ,b -120
	lda ,b -126
	aaa -7
	sta ,b -126
	lda ,b -120
	aaa 1
	ldx ,b -126
	sta ,x 7
	saa 2
	sta ,x 8
	jpl i Lp61
	jpl i Lp48
	jpl i Lp62
	jpl i Lp48
	ldx ,b -126
	stz ,x 6
	lda ,b -122
	sta ,x 7
	stz ,x 8
	jpl i Lp61
	jpl i Lp48
	jpl i Lp62
	jpl i Lp48
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	jpl i Lp63
	jpl i Lp48
	sta i Lp56
	saa 1
	ldx ,b -126
	jmp Lk10
Lp56:	.word Lv3
Lp57:	.word Lt11
Lp58:	.word _5UTI4
Lp60:	.word Lr0
Lp61:	.word Lr5
Lp62:	.word Lr3
Lp63:	.word Lr4
Lk10:
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	lda i Lp56
	.word 0154760
	std ,x 10
	jpl i Lp58
	jpl i Lp66
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp67
	jpl i Lp66
	sta i Lp56
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp68
	stf ,x 7
	lda i Lp56
	.word 0154760
	std ,x 10
	jpl i Lp58
	jpl i Lp66
	jpl i Lp69
Lp64:	.word Lt12
Lp66:	.word _5ERET
Lp67:	.word Lr6
Lp68:	.word Lt13
Lp69:	.word _5QUIT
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
