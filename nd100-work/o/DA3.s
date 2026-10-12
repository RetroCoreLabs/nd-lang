# module DA3: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# IA
	.word 0x000a
	.word 0x0014
	.word 0x001e
	.word 0x0028
	.word 0x0032
Lv3:			# S
	.word 0x6162
	.word 0x6364
	.word 0x6566
	.word 0x6768
	.word 0x696a
Lr0:			# LO
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	lda ,b -121
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# HI
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 4
	lda ,b -120
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# EL
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 5
	ldx ,b -119
	lda ,x i ,b -122
	jpl i Lp5
Lp4:	.word _5ENTR
Lp5:	.word _5LEAV
Lr3:			# PUT
Ll3:
	copy ad1 sl dx
	jpl i Lp6
	.word 5
	lda ,b -118
	ldx ,b -119
	sta ,x i ,b -122
	jpl i Lp7
Lp6:	.word _5ENTR
Lp7:	.word _5LEAV
Lr4:			# AT
Ll4:
	copy ad1 sl dx
	jpl i Lp8
	.word 5
	ldx ,b -119
	ldt ,b -122
	lbyt
	jpl i Lp9
Lp8:	.word _5ENTR
Lp9:	.word _5LEAV
Lr5:			# PUTB
Ll5:
	copy ad1 sl dx
	jpl i Lp10
	.word 4
	saa 90
	ldx ,b -119
	ldt ,b -122
	sbyt
	jpl i Lp11
Lp10:	.word _5ENTR
Lp11:	.word _5LEAV
Lr6:			# BLEN
Ll6:
	copy ad1 sl dx
	jpl i Lp12
	.word 4
	lda ,b -120
	sub ,b -121
	aaa 1
	jpl i Lp13
Lp12:	.word _5ENTR
Lp13:	.word _5LEAV
Lr7:			# SHOW
Ll7:
	copy ad1 sl dx
	jpl i Lp14
	.word 3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	ldf ,b -122
	stf ,x 10
	jpl i Lp16
	jpl i Lp17
	jpl i Lp18
Lp14:	.word _5ENTR
Lp15:	.word Lt0
Lp16:	.word _5UTBY
Lp17:	.word _5ERET
Lp18:	.word _5LEAV
Lt0:
	.word 0x4134
Lr8:			# PASS
Ll8:
	copy ad1 sl dx
	jpl i Lp19
	.word 4
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	saa 2
	sta ,x 9
	jpl i Lp20
	jpl i Lp21
	jpl i Lp22
Lp19:	.word _5ENTR
Lp20:	.word Lr2
Lp21:	.word _5ERET
Lp22:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp23
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 5
	copy sa dd
	saa 1
	ldt Lp24
	ldx ,b -126
	stf ,x 6
	jpl i Lp25
	jpl i Lp26
	sta i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp26
	saa 5
	copy sa dd
	saa 1
	ldt Lp24
	ldx ,b -126
	stf ,x 6
	jpl i Lp30
	jpl i Lp26
	sta i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp26
	saa 5
	copy sa dd
	saa 1
	ldt Lp24
	ldx ,b -126
	stf ,x 6
	saa 3
	sta ,x 9
	jpl i Lp32
	jpl i Lp26
	sta i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp26
	saa 5
	copy sa dd
	saa 1
	ldt Lp24
	ldx ,b -126
	stf ,x 6
	saa 2
	sta ,x 9
	saa 77
	sta ,x 10
	jpl i Lp34
	jpl i Lp26
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	sax 2
	lda ,x i Lp24
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp29
	jpl i Lp26
	saa 9
	swap cld sa dd
	ldt Lp36
	ldx ,b -126
	stf ,x 6
	saa 2
	sta ,x 9
	jpl i Lp37
	jpl i Lp26
	sta i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp45
	jpl i Lp40
	saa 9
	swap cld sa dd
	ldt Lp36
	ldx ,b -126
	stf ,x 6
	jmp Lk9
Lp23:	.word _5INIT
Lp24:	.word Lv2-1
Lp25:	.word Lr0
Lp26:	.word _5ERET
Lp27:	.word Lv1
Lp28:	.word Lt1
Lp29:	.word _5UTI4
Lp30:	.word Lr1
Lp31:	.word Lt2
Lp32:	.word Lr2
Lp33:	.word Lt3
Lp34:	.word Lr3
Lp35:	.word Lt4
Lp36:	.word Lv3
Lp37:	.word Lr4
Lp38:	.word Lt5
Lk9:
	saa 3
	sta ,x 9
	jpl i Lp39
	jpl i Lp26
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp36
	stf ,x 10
	jpl i Lp42
	jpl i Lp26
	saa 9
	swap cld sa dd
	ldt Lp36
	ldx ,b -126
	stf ,x 6
	jpl i Lp43
	jpl i Lp26
	sta i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp44
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp26
	saa 4
	swap cld sa dd
	ldt Lp46
	ldx ,b -126
	stf ,x 6
	jpl i Lp43
	jpl i Lp26
	sta i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp47
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp26
	saa 9
	swap cld sa dd
	ldt Lp36
	ldx ,b -126
	stf ,x 6
	jpl i Lp48
	jpl i Lp26
	saa 3
	swap cld sa dd
	ldt Lp49
	ldx ,b -126
	stf ,x 6
	jpl i Lp48
	jpl i Lp26
	saa 5
	copy sa dd
	saa 1
	ldt Lp24
	ldx ,b -126
	stf ,x 6
	jpl i Lp50
	jpl i Lp26
	sta i Lp27
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp51
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp29
	jpl i Lp26
	jpl i Lp52
Lp39:	.word Lr5
Lp40:	.word _5ERET
Lp41:	.word Lt6
Lp42:	.word _5UTBY
Lp43:	.word Lr6
Lp44:	.word Lt7
Lp45:	.word _5UTI4
Lp46:	.word Lt8
Lp47:	.word Lt9
Lp48:	.word Lr7
Lp49:	.word Lt10
Lp50:	.word Lr8
Lp51:	.word Lt11
Lp52:	.word _5QUIT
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
	.word 0x4131
	.word 0x3000
Lt7:
	.word 0x4936
Lt8:
	.word 0x6865
	.word 0x6c6c
	.word 0x6f00
Lt9:
	.word 0x4936
Lt10:
	.word 0x7778
	.word 0x797a
Lt11:
	.word 0x4936
