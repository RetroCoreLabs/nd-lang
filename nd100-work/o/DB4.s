# module DB4: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# C
	.space 1
Lv3:			# P
	.space 1
Lv4:			# Q
	.space 1
Lr0:			# POS
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	skp lst sa
	jmp Ll1
	saa 1
	jmp Ll2
Ll1:
	saa 0
Ll2:
	jpl i Lp3
Lp0:	.word _5ENTR
Lp3:	.word _5LEAV
Lr1:			# INV
Ll3:
	copy ad1 sl dx
	jpl i Lp4
	.word 2
	lda ,b -122
	bset bcm 0 da
	jpl i Lp5
Lp4:	.word _5ENTR
Lp5:	.word _5LEAV
Lr2:			# BOTH
Ll4:
	copy ad1 sl dx
	jpl i Lp6
	.word 3
	sta ,b -121
	and ,b -122
	sta ,b -120
	jpl i Lp7
Lp6:	.word _5ENTR
Lp7:	.word _5LEAV
Lr3:			# SETT
Ll5:
	copy ad1 sl dx
	jpl i Lp8
	.word 1
	saa 1
	sta ,b -122
	jpl i Lp9
Lp8:	.word _5ENTR
Lp9:	.word _5LEAV
Lr4:			# NUM
Ll8:
	copy ad1 sl dx
	jpl i Lp10
	.word 2
	lda ,b -122
	jaz Ll7
	saa 1
	jpl i Lp12
Ll7:
Ll6:
	saa 0
	jpl i Lp12
Lp10:	.word _5ENTR
Lp12:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp13
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	sta i Lp14
	ldx ,b -126
	sta ,x 6
	jpl i Lp15
	jpl i Lp16
	sta i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	lda i Lp17
	ldx ,b -126
	sta ,x 6
	jpl i Lp19
	jpl i Lp16
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp20
	jpl i Lp16
	lda i Lp17
	ldx ,b -126
	sta ,x 6
	jpl i Lp21
	jpl i Lp16
	sta i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	lda i Lp22
	ldx ,b -126
	sta ,x 6
	jpl i Lp19
	jpl i Lp16
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp20
	jpl i Lp16
	lda i Lp22
	ldx ,b -126
	sta ,x 6
	lda i Lp17
	jpl i Lp24
	jpl i Lp16
	sta i Lp22
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	lda i Lp22
	ldx ,b -126
	sta ,x 6
	jpl i Lp19
	jpl i Lp16
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp20
	jpl i Lp16
	jpl i Lp26
	jpl i Lp16
	ldx ,b -126
	lda ,x 6
	sta i Lp22
	saa 1
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	lda i Lp22
	ldx ,b -126
	sta ,x 6
	jpl i Lp19
	jpl i Lp16
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	jmp Lk5
Lp13:	.word _5INIT
Lp14:	.word Lv1
Lp15:	.word Lr0
Lp16:	.word _5ERET
Lp17:	.word Lv3
Lp18:	.word Lt0
Lp19:	.word Lr4
Lp20:	.word _5UTI4
Lp21:	.word Lr1
Lp22:	.word Lv4
Lp23:	.word Lt1
Lp24:	.word Lr2
Lp25:	.word Lt2
Lp26:	.word Lr3
Lp27:	.word Lt3
Lk5:
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp20
	jpl i Lp16
	lda i Lp14
	ldx ,b -126
	sta ,x 6
	jpl i Lp15
	jpl i Lp16
	jaz Ll10
	saa 5
	sta i Lp32
	jmp Ll9
Ll10:
	saa 6
	sta i Lp32
Ll9:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp20
	jpl i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	lda i Lp14
	sat 3
	skp da eql st
	jmp Ll11
	saa 1
	jmp Ll12
Ll11:
	saa 0
Ll12:
	ldx ,b -126
	sta ,x 6
	jpl i Lp19
	jpl i Lp16
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp20
	jpl i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp39
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp19
	jpl i Lp16
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp20
	jpl i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	copy sa dx
	stz ,x 6
	jpl i Lp19
	jpl i Lp16
	sta ,b -122
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -122
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp20
	jpl i Lp16
	jpl i Lp41
Lp32:	.word Lv2
Lp34:	.word Lt4
Lp35:	.word Lt5
Lp39:	.word Lt6
Lp40:	.word Lt7
Lp41:	.word _5QUIT
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
Lt2:
	.word 0x4934
Lt3:
	.word 0x4934
Lt4:
	.word 0x4934
Lt5:
	.word 0x4934
Lt6:
	.word 0x4934
Lt7:
	.word 0x4934
