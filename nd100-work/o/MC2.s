# module MC2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# A
	.space 1
Lv3:			# B
	.space 1
Lv4:			# S4
	.space 2
Lv5:			# N4
	.space 2
Lv6:			# NM
	.space 32
Lv7:			# IA
	.space 4
Lr0:			# NOTHAND
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 7
	lda Lp1
	sta ,b -117
	copy sb da
	aaa -117
	ldx ,b -126
	sta ,x 6
	saa 63
	swap cld sa dd
	ldt Lp2
	stf ,x 7
	lda Lp3
	sta ,x 10
	lda Lp4
	sta ,x 11
	jpl i Lp5
	jpl i Lp6
	saa 99
	sta ,b -117
	copy sb da
	aaa -117
	ldx ,b -126
	sta ,x 6
	copy sb da
	aaa -121
	sta ,x 7
	copy sb da
	aaa -120
	sta ,x 8
	copy sb da
	aaa -122
	sta ,x 9
	lda Lp7
	sta ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 9
	sta ,b -117
	copy sb da
	aaa -117
	ldx ,b -126
	sta ,x 6
	copy sb da
	aaa -119
	sta ,x 7
	copy sb da
	aaa -121
	sta ,x 8
	jpl i Lp5
	jpl i Lp6
	saa 9
	sta ,b -117
	copy sb da
	aaa -117
	ldx ,b -126
	sta ,x 6
	lda Lp8
	aaa 2
	sta ,x 7
	lda Lp9
	sta ,b -116
	copy sb da
	aaa -116
	sta ,x 8
	jpl i Lp5
	jpl i Lp6
	jpl i Lp10
Lp0:	.word _5ENTR
Lp1:	.word 145
Lp2:	.word Lv6
Lp3:	.word Lv4
Lp4:	.word Lv5
Lp5:	.word _5MON_P
Lp6:	.word _5ERET
Lp7:	.word Lv2
Lp8:	.word Lv7
Lp9:	.word 300
Lp10:	.word _5LEAV
Lr1:			# HAND
Ll3:
	copy ad1 sl dx
	jpl i Lp11
	.word 4
	jmp Ll1
Ll2:
	copy sl dx
	stx ,b -120
	sta ,b -123
	lda i Lp13
	aaa 1
	sta i Lp13
	jmp i ,b -120
Ll1:
	lda Lp14
	sta ,b -119
	copy sb da
	aaa -119
	ldx ,b -126
	sta ,x 6
	saa 63
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda Lp16
	sta ,x 10
	lda Lp17
	sta ,x 11
	jpl i Lp18
	jpl Ll2
	lda Lp19
	sta ,b -119
	copy sb da
	aaa -119
	ldx ,b -126
	sta ,x 6
	lda Lp20
	sta ,x 7
	lda Lp21
	sta ,x 8
	copy sb da
	aaa -121
	sta ,x 9
	jpl i Lp18
	jpl Ll2
	lda ,b -121
	add ,b -122
	sta i Lp13
	jpl i Lp22
Lp11:	.word _5ENTR
Lp13:	.word Lv1
Lp14:	.word 145
Lp15:	.word Lv6
Lp16:	.word Lv4
Lp17:	.word Lv5
Lp18:	.word _5MON_P
Lp19:	.word 183
Lp20:	.word Lv2
Lp21:	.word Lv3
Lp22:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp23
	.word 3
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp24
	lda i Lp24
	ldt Lp25
	skp da eql st
	jmp Ll5
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp27
	jpl i Lp28
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp29
	jpl i Lp28
Ll5:
Ll4:
	saa 65
	sta i Lp30
	saa 2
	sta ,b -122
	copy sb da
	aaa -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,b -121
	copy sb da
	aaa -121
	sta ,x 7
	lda Lp30
	sta ,x 8
	jpl i Lp31
	jpl i Lp28
	saa 2
	sta ,b -122
	copy sb da
	aaa -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,b -121
	copy sb da
	aaa -121
	sta ,x 7
	saa 66
	sta ,b -120
	copy sb da
	aaa -120
	sta ,x 8
	jpl i Lp31
	jpl i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp30
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp28
	jpl i Lp34
Lp23:	.word _5INIT
Lp24:	.word Lv1
Lp25:	.word 12345
Lp27:	.word Lr0
Lp28:	.word _5ERET
Lp29:	.word Lr1
Lp30:	.word Lv2
Lp31:	.word _5MON_P
Lp32:	.word Lt0
Lp33:	.word _5UTI4
Lp34:	.word _5QUIT
Lt0:
	.word 0x4934
