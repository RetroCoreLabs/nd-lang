# module EO4: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
	.space 1
Lv4:			# D
	.space 1
Lv5:			# G
	.space 1
Lv6:			# CNT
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
	.word 1
	jmp Ll3
Ll4:
	copy sl dx
	stx ,b -122
	sta ,b -123
	lda i Lp6
	aaa 1
	sta i Lp6
	jmp i ,b -122
Ll3:
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	jmp Lk1
Lp4:	.word _5ENTR
Lp6:	.word Lv6
Lp7:	.word Lv1
Lp8:	.word Lv2
Lk1:
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp9
	jpl i Lp10
	sta i Lp11
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp7
	aaa 1
	sta i Lp8
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	jmp Lk2
Lp9:	.word Lr0
Lp10:	.word Ll4
Lp11:	.word Lv5
Lp12:	.word Lv1
Lp13:	.word Lv2
Lk2:
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	lda i Lp12
	aaa 1
	sta i Lp13
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	sta i Lp16
	lda i Lp17
	aaa 1
	sta i Lp18
	lda i Lp17
	aaa 1
	sta i Lp18
	lda i Lp17
	aaa 1
	sta i Lp18
	lda i Lp17
	aaa 1
	sta i Lp18
	lda i Lp17
	aaa 1
	sta i Lp18
	lda i Lp17
	aaa 1
	sta i Lp18
	stz i Lp19
	stz i Lp20
	jpl i Lp21
Lp14:	.word Lr0
Lp15:	.word Ll4
Lp16:	.word Lv5
Lp17:	.word Lv1
Lp18:	.word Lv2
Lp19:	.word Lv3
Lp20:	.word Lv4
Lp21:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp22
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp23
	jpl i Lp24
	jpl i Lp25
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp23
	.word 0154760
	std ,x 10
	jpl i Lp27
	jpl i Lp25
	jpl i Lp28
Lp22:	.word _5INIT
Lp23:	.word Lv6
Lp24:	.word Lr1
Lp25:	.word _5ERET
Lp26:	.word Lt0
Lp27:	.word _5UTI4
Lp28:	.word _5QUIT
Lt0:
	.word 0x4936
