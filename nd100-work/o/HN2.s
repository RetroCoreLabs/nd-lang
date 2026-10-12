# module HN2: ND-100 code for nd100-as, written by plancc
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
Lr1:			# FIRST
Ll5:
	copy ad1 sl dx
	jpl i Lp4
	.word 2
	jmp Ll3
Ll4:
	copy sl dx
	stx ,b -121
	sta ,b -123
	lda i Lp6
	aaa 1
	sta i Lp6
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl i Lp8
	sta i Lp9
	jmp i ,b -121
Ll3:
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp7
	jpl Ll4
	sta i Lp10
	jpl i Lp11
Lp4:	.word _5ENTR
Lp6:	.word Lv3
Lp7:	.word Lr0
Lp8:	.word _5ERET
Lp9:	.word Lv2
Lp10:	.word Lv1
Lp11:	.word _5LEAV
Lr2:			# SECOND
Ll10:
	copy ad1 sl dx
	jpl i Lp12
	.word 3
	jmp Ll6
Ll7:
	copy sl dx
	stx ,b -121
	sta ,b -123
	lda i Lp14
	aaa 10
	sta i Lp14
	jmp i ,b -121
Ll6:
	jmp Ll8
Ll9:
	copy sl dx
	stx ,b -120
	sta ,b -123
	lda i Lp14
	aaa 100
	sta i Lp14
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl Ll7
	sta i Lp17
	jmp i ,b -120
Ll8:
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl Ll9
	sta i Lp18
	jpl i Lp19
Lp12:	.word _5ENTR
Lp14:	.word Lv3
Lp16:	.word Lr0
Lp17:	.word Lv2
Lp18:	.word Lv1
Lp19:	.word _5LEAV
Lr3:			# INIF
Ll17:
	copy ad1 sl dx
	jpl i Lp20
	.word 3
	jmp Ll11
Ll12:
	copy sl dx
	stx ,b -121
	sta ,b -123
	lda i Lp22
	add Lp23
	sta i Lp22
	jmp i ,b -121
Ll11:
	lda ,b -122
	sat 1
	skp da eql st
	jmp Ll14
	jmp Ll15
Ll16:
	copy sl dx
	stx ,b -120
	sta ,b -123
	lda i Lp22
	aaa 5
	sta i Lp22
	jmp i ,b -120
Ll15:
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp26
	jpl Ll16
	sta i Lp27
Ll14:
Ll13:
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp26
	jpl Ll16
	sta i Lp27
	jpl i Lp28
Lp20:	.word _5ENTR
Lp22:	.word Lv3
Lp23:	.word 1000
Lp26:	.word Lr0
Lp27:	.word Lv1
Lp28:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp29
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp30
	stz i Lp31
	jmp Ll18
Ll19:
	copy sl dx
	stx ,b -122
	sta ,b -123
	lda i Lp30
	add Lp33
	sta i Lp30
	jmp i ,b -122
Ll18:
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp34
	jpl Ll19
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
	jpl i Lp36
	jpl Ll19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp45
	jpl Ll19
	saa 8
	ldx ,b -126
	sta ,x 6
	jpl i Lp34
	jpl Ll19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp38
	stf ,x 7
	lda i Lp30
	.word 0154760
	std ,x 10
	jpl i Lp45
	jpl Ll19
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp39
	jpl Ll19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp30
	.word 0154760
	std ,x 10
	jpl i Lp45
	jpl Ll19
	saa 8
	ldx ,b -126
	sta ,x 6
	jpl i Lp39
	jpl Ll19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	lda i Lp30
	.word 0154760
	std ,x 10
	jpl i Lp45
	jpl Ll19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp45
	jpl Ll19
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp47
	jpl Ll19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp44
	stf ,x 7
	lda i Lp30
	.word 0154760
	std ,x 10
	jmp Lk4
Lp29:	.word _5INIT
Lp30:	.word Lv3
Lp31:	.word Lv2
Lp33:	.word 20000
Lp34:	.word Lr1
Lp35:	.word Lt0
Lp36:	.word _5UTI4
Lp37:	.word Lt1
Lp38:	.word Lt2
Lp39:	.word Lr2
Lp40:	.word Lt3
Lp41:	.word Lt4
Lp42:	.word Lt5
Lp43:	.word Lr3
Lp44:	.word Lt6
Lk4:
	jpl i Lp36
	jpl i Lp46
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp43
	jpl i Lp46
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp48
	stf ,x 7
	lda i Lp30
	.word 0154760
	std ,x 10
	jpl i Lp36
	jpl i Lp46
	jpl i Lp49
Lp45:	.word _5UTI4
Lp46:	.word Ll19
Lp47:	.word Lr3
Lp48:	.word Lt7
Lp49:	.word _5QUIT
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
