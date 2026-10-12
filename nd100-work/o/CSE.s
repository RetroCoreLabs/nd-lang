# module CSE: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# ONE
Ll3:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	stz ,b -120
	lda ,b -122
	ldt Lp1
	skp dt mgre sa
	jmp Ll1
	skp da mgre
	jmp Ll1
	copy sa dx
	ldx ,x i Lp3
	jmp ,x 0
Ll2:
	saa 5
	sta ,b -120
	jmp Ll0
Ll1:
	saa 6
	sta ,b -120
Ll0:
	jpl i Lp5
Lp0:	.word _5ENTR
Lp1:	.word 255
Lp3:	.word Lb0
Lp5:	.word _5LEAV
Lb0:
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll2
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
	.word Ll1
Lr1:			# BIG
Ll8:
	copy ad1 sl dx
	jpl i Lp6
	.word 3
	stz ,b -120
	lda ,b -122
	ldt Lp7
	skp dt mgre sa
	jmp Ll5
	skp da mgre
	jmp Ll5
	copy sa dx
	ldx ,x i Lp9
	jmp ,x 0
Ll6:
	saa 1
	sta ,b -120
	jmp Ll4
Ll7:
	saa 2
	sta ,b -120
	jmp Ll4
Ll5:
	saa 3
	sta ,b -120
Ll4:
	jpl i Lp11
Lp6:	.word _5ENTR
Lp7:	.word 255
Lp9:	.word Lb1
Lp11:	.word _5LEAV
Lb1:
	.word Ll6
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll7
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
	.word Ll5
Lr2:			# LO1
Ll13:
	copy ad1 sl dx
	jpl i Lp12
	.word 3
	stz ,b -120
	lda ,b -122
	sat 15
	skp dt mgre sa
	jmp Ll10
	skp da mgre
	jmp Ll10
	copy sa dx
	ldx ,x i Lp14
	jmp ,x 0
Ll11:
	saa 5
	sta ,b -120
	jmp Ll9
Ll12:
	saa 6
	sta ,b -120
	jmp Ll9
Ll10:
	saa 7
	sta ,b -120
Ll9:
	jpl i Lp16
Lp12:	.word _5ENTR
Lp14:	.word Lb2
Lp16:	.word _5LEAV
Lb2:
	.word Ll10
	.word Ll10
	.word Ll10
	.word Ll11
	.word Ll12
	.word Ll10
	.word Ll10
	.word Ll10
	.word Ll10
	.word Ll10
	.word Ll10
	.word Ll10
	.word Ll10
	.word Ll10
	.word Ll10
	.word Ll10
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp17
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 7
	ldx ,b -126
	sta ,x 6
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
	saa 8
	ldx ,b -126
	sta ,x 6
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
	lda Lp24
	ldx ,b -126
	sta ,x 6
	jpl i Lp25
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	saa 5
	ldx ,b -126
	sta ,x 6
	jpl i Lp25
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
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp28
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp28
	jpl i Lp19
	sta i Lp20
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp20
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp19
	jpl i Lp31
Lp17:	.word _5INIT
Lp18:	.word Lr0
Lp19:	.word _5ERET
Lp20:	.word Lv1
Lp21:	.word Lt3
Lp22:	.word _5UTI4
Lp23:	.word Lt4
Lp24:	.word 200
Lp25:	.word Lr1
Lp26:	.word Lt5
Lp27:	.word Lt6
Lp28:	.word Lr2
Lp29:	.word Lt7
Lp30:	.word Lt8
Lp31:	.word _5QUIT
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
