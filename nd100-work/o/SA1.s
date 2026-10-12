# module SA1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# N
	.space 1
Lv2:			# LO
	.space 1
Lv3:			# R
	.space 1
Lv4:			# BS
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.word 0x696a
	.word 0x6b6c
	.word 0x6d6e
	.word 0x6f70
Lv5:			# B1
	.word 0x0075
	.word 0x7677
	.word 0x7879
	.word 0x7a00
Lv6:			# IA
	.space 10
Lr0:			# LEN
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	lda ,b -120
	sub ,b -121
	aaa 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# LOWEST
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 4
	lda ,b -121
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# BOTH
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 7
	lda ,b -120
	mpy Lp5
	add ,b -117
	jpl i Lp6
Lp4:	.word _5ENTR
Lp5:	.word 100
Lp6:	.word _5LEAV
Lr3:			# SUMA
Ll3:
	copy ad1 sl dx
	jpl i Lp7
	.word 4
	ldx ,b -121
	lda ,x i ,b -122
	add ,b -120
	jpl i Lp8
Lp7:	.word _5ENTR
Lp8:	.word _5LEAV
Lr4:			# INNER
Ll4:
	copy ad1 sl dx
	jpl i Lp9
	.word 8
	lda ,b -119
	swap cld sa dd
	ldt ,b -122
	stf ,b -117
	ldf ,b -117
	ldx ,b -126
	stf ,x 6
	jpl i Lp10
	jpl i Lp11
	jpl i Lp12
Lp9:	.word _5ENTR
Lp10:	.word Lr0
Lp11:	.word _5ERET
Lp12:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp13
	.word 4
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 7
	sta i Lp14
	saa 2
	sta i Lp15
	saa 40
	sax 2
	sta ,x i Lp16
	saa 10
	swap cld sa dd
	ldt Lp17
	stf ,b -122
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp18
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda i Lp14
	aaa -1
	swap cld sa dd
	ldt Lp17
	stf ,b -122
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp18
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda i Lp14
	swap cld sa dd
	ldt Lp17
	stf ,b -122
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp18
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda i Lp14
	aaa -1
	copy sa dd
	lda i Lp15
	ldt Lp17
	stf ,b -122
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp18
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda i Lp14
	aaa -1
	copy sa dd
	lda i Lp15
	ldt Lp17
	stf ,b -122
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp26
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp20
	jmp Lk5
Lp13:	.word _5INIT
Lp14:	.word Lv1
Lp15:	.word Lv2
Lp16:	.word Lv6
Lp17:	.word Lv4
Lp18:	.word Lr0
Lp19:	.word _5ERET
Lp20:	.word Lv3
Lp21:	.word Lt0
Lp22:	.word _5UTI4
Lp23:	.word Lt1
Lp24:	.word Lt2
Lp25:	.word Lt3
Lp26:	.word Lr1
Lp27:	.word Lt4
Lk5:
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda i Lp15
	aaa 1
	sta ,b -119
	saa 15
	copy sa dd
	lda ,b -119
	ldt Lp17
	stf ,b -122
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp18
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda Lp32
	copy sa dd
	saa 2
	ldt Lp17
	stf ,b -122
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp18
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	lda i Lp14
	aaa -1
	swap cld sa dd
	ldt Lp17
	stf ,b -122
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	lda i Lp15
	swap cld sa dd
	ldt Lp17
	stf ,b -122
	ldf ,b -122
	stf ,x 9
	jpl i Lp34
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	saa 4
	copy sa dd
	saa 2
	ldt Lp16
	stf ,b -122
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp36
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	saa 15
	swap cld sa dd
	ldt Lp17
	ldx ,b -126
	stf ,x 6
	saa 3
	sta ,x 9
	jpl i Lp38
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp39
	stf ,x 7
	lda i Lp40
	.word 0154760
	std ,x 10
	jmp Lk6
Lp31:	.word Lt5
Lp32:	.word 300
Lp33:	.word Lt6
Lp34:	.word Lr2
Lp35:	.word Lt7
Lp36:	.word Lr3
Lp37:	.word Lt8
Lp38:	.word Lr4
Lp39:	.word Lt9
Lp40:	.word Lv3
Lk6:
	jpl i Lp41
	jpl i Lp42
	lda i Lp43
	aaa -2
	copy sa dd
	saa 1
	ldt Lp44
	stf ,b -122
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp45
	jpl i Lp42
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
	jpl i Lp41
	jpl i Lp42
	jpl i Lp47
Lp41:	.word _5UTI4
Lp42:	.word _5ERET
Lp43:	.word Lv1
Lp44:	.word Lv5
Lp45:	.word Lr0
Lp46:	.word Lt10
Lp47:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
Lt5:
	.word 0x4937
Lt6:
	.word 0x4937
Lt7:
	.word 0x4937
Lt8:
	.word 0x4937
Lt9:
	.word 0x4937
Lt10:
	.word 0x4937
