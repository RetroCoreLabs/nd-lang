# module DI18: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# A
	.space 1
Lv3:			# B
	.space 1
Lr0:			# CALLEE
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	aaa 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# FAR
Ll37:
	copy ad1 sl dx
	jpl i Lp2
	.word 3
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp3
	jpl i Lp4
	sta ,b -120
	lda i Lp5
	jaf Ll2
	lda i Lp7
	aaa 1
	sta i Lp7
Ll2:
Ll1:
	lda i Lp5
	jaf Ll4
	lda i Lp7
	aaa 1
	sta i Lp7
Ll4:
Ll3:
	lda i Lp5
	jaf Ll6
	lda i Lp7
	aaa 1
	sta i Lp7
Ll6:
Ll5:
	lda i Lp5
	jaf Ll8
	lda i Lp7
	aaa 1
	sta i Lp7
Ll8:
Ll7:
	lda i Lp5
	jaf Ll10
	lda i Lp7
	aaa 1
	sta i Lp7
Ll10:
Ll9:
	lda i Lp5
	jaf Ll12
	lda i Lp7
	aaa 1
	sta i Lp7
Ll12:
Ll11:
	lda i Lp5
	jaf Ll14
	lda i Lp7
	aaa 1
	sta i Lp7
Ll14:
Ll13:
	lda i Lp5
	jaf Ll16
	lda i Lp7
	aaa 1
	sta i Lp7
Ll16:
Ll15:
	lda i Lp5
	jaf Ll18
	lda i Lp7
	aaa 1
	sta i Lp7
Ll18:
Ll17:
	lda i Lp5
	jaf Ll20
	lda i Lp7
	aaa 1
	sta i Lp7
Ll20:
Ll19:
	lda i Lp5
	jaf Ll22
	lda i Lp7
	aaa 1
	sta i Lp7
Ll22:
Ll21:
	lda i Lp5
	jaf Ll24
	lda i Lp7
	aaa 1
	sta i Lp7
Ll24:
Ll23:
	lda i Lp5
	jaf Ll26
	lda i Lp7
	aaa 1
	sta i Lp7
Ll26:
Ll25:
	lda i Lp5
	jaf Ll28
	lda i Lp7
	aaa 1
	sta i Lp7
Ll28:
Ll27:
	lda i Lp5
	jaf Ll30
	lda i Lp7
	aaa 1
	sta i Lp7
Ll30:
Ll29:
	lda i Lp5
	jaf Ll32
	lda i Lp7
	aaa 1
	sta i Lp7
Ll32:
Ll31:
	lda i Lp5
	jaf Ll34
	lda i Lp7
	aaa 1
	sta i Lp7
Ll34:
Ll33:
	lda i Lp5
	jaf Ll36
	lda i Lp7
	aaa 1
	sta i Lp7
Ll36:
Ll35:
	lda ,b -120
	jpl i Lp25
Lp2:	.word _5ENTR
Lp3:	.word Lr0
Lp4:	.word _5ERET
Lp5:	.word Lv2
Lp7:	.word Lv3
Lp25:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp26
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp27
	stz i Lp28
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp29
	jpl i Lp30
	sta i Lp31
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp30
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp33
	jpl i Lp30
	jpl i Lp35
Lp26:	.word _5INIT
Lp27:	.word Lv2
Lp28:	.word Lv3
Lp29:	.word Lr1
Lp30:	.word _5ERET
Lp31:	.word Lv1
Lp32:	.word Lt0
Lp33:	.word _5UTI4
Lp34:	.word Lt1
Lp35:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
