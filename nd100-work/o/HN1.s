# module HN1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# CNT
	.space 1
Lr0:			# MAYFAIL
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	sat 5
	skp dt lst sa
	jmp Ll1
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -122
	aaa 1
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word _5ERET
Lp3:	.word _5LEAV
Lr1:			# GUARD
Ll5:
	copy ad1 sl dx
	jpl i Lp4
	.word 4
	stz ,b -120
	jmp Ll3
Ll4:
	copy sl dx
	stx ,b -119
	sta ,b -123
	lda i Lp6
	aaa 1
	sta i Lp6
	lda ,b -123
	sta i Lp7
	jmp i ,b -119
Ll3:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp8
	jpl Ll4
	sta ,b -120
	lda ,b -122
	aaa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp8
	jpl Ll4
	sta ,b -120
	jpl i Lp9
Lp4:	.word _5ENTR
Lp6:	.word Lv3
Lp7:	.word Lv2
Lp8:	.word Lr0
Lp9:	.word _5LEAV
Lr2:			# TWO
Ll10:
	copy ad1 sl dx
	jpl i Lp10
	.word 2
	jmp Ll6
Ll7:
	copy sl dx
	stx ,b -122
	sta ,b -123
	lda i Lp12
	aaa 10
	sta i Lp12
	jmp i ,b -122
Ll6:
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp13
	jpl Ll7
	sta i Lp14
	jmp Ll8
Ll9:
	copy sl dx
	stx ,b -121
	sta ,b -123
	lda i Lp12
	aaa 100
	sta i Lp12
	jmp i ,b -121
Ll8:
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp13
	jpl Ll9
	sta i Lp14
	jpl i Lp16
Lp10:	.word _5ENTR
Lp12:	.word Lv3
Lp13:	.word Lr0
Lp14:	.word Lv1
Lp16:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp17
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp18
	stz i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp20
	jpl i Lp21
	sta i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp22
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp21
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp21
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp21
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp20
	jpl i Lp21
	sta i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp22
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp20
	jpl i Lp34
	sta i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp22
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp19
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp34
	saa 1
	ldx ,b -126
	jmp Lk3
Lp17:	.word _5INIT
Lp18:	.word Lv3
Lp19:	.word Lv2
Lp20:	.word Lr1
Lp21:	.word _5ERET
Lp22:	.word Lv1
Lp23:	.word Lt0
Lp24:	.word _5UTI4
Lp25:	.word Lt1
Lp26:	.word Lt2
Lp27:	.word Lt3
Lp28:	.word Lt4
Lp29:	.word Lt5
Lp30:	.word Lt6
Lp31:	.word Lt7
Lk3:
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp21
	jpl i Lp35
	jpl i Lp21
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp21
	jmp Ll11
Ll12:
	copy sl dx
	stx ,b -122
	sta ,b -123
	lda i Lp18
	add Lp38
	sta i Lp18
	jmp i ,b -122
Ll11:
	saa 8
	ldx ,b -126
	sta ,x 6
	jpl i Lp39
	jpl Ll12
	sta i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl Ll12
	jpl i Lp41
Lp32:	.word Lt8
Lp33:	.word _5UTI4
Lp34:	.word _5ERET
Lp35:	.word Lr2
Lp36:	.word Lt9
Lp38:	.word 1000
Lp39:	.word Lr0
Lp40:	.word Lt10
Lp41:	.word _5QUIT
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
