# module CSD: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# G
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp1
	saa 3
	sta i Lp2
	ldt Lp3
	skp dt mgre sa
	jmp Ll1
	skp da mgre
	jmp Ll1
	copy sa dx
	ldx ,x i Lp5
	jmp ,x 0
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	saa 3
	swap cld sa dd
	ldt Lp7
	stf ,x 10
	jpl i Lp8
	jpl i Lp9
	jmp Ll0
Ll3:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp12
	stf ,x 10
	jpl i Lp8
	jpl i Lp29
	jmp Ll0
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	saa 3
	swap cld sa dd
	ldt Lp14
	stf ,x 10
	jpl i Lp8
	jpl i Lp29
	jmp Ll0
Ll1:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp16
	stf ,x 10
	jpl i Lp8
	jpl i Lp29
Ll0:
	saa 4
	sta i Lp2
	ldt Lp17
	skp dt mgre sa
	jmp Ll6
	skp da mgre
	jmp Ll6
	copy sa dx
	ldx ,x i Lp19
	jmp ,x 0
Ll7:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	saa 2
	swap cld sa dd
	ldt Lp21
	stf ,x 10
	jpl i Lp8
	jpl i Lp29
	jmp Ll5
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	saa 5
	swap cld sa dd
	ldt Lp24
	stf ,x 10
	jpl i Lp8
	jpl i Lp29
	jmp Ll5
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	saa 5
	swap cld sa dd
	ldt Lp26
	stf ,x 10
	jpl i Lp8
	jpl i Lp29
Ll5:
	saa 1
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv2
Lp3:	.word 255
Lp5:	.word Lb0
Lp6:	.word Lt0
Lp7:	.word Lt1
Lp8:	.word _5UTBY
Lp9:	.word _5ERET
Lp11:	.word Lt2
Lp12:	.word Lt3
Lp13:	.word Lt4
Lp14:	.word Lt5
Lp15:	.word Lt6
Lp16:	.word Lt7
Lp17:	.word 255
Lp19:	.word Lb1
Lp20:	.word Lt9
Lp21:	.word Lt10
Lp23:	.word Lt11
Lp24:	.word Lt12
Lp25:	.word Lt13
Lp26:	.word Lt14
Lk0:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp1
	.word 0154760
	std ,x 10
	jpl i Lp28
	jpl i Lp9
	jpl i Lp30
Lp27:	.word Lt16
Lp28:	.word _5UTI4
Lp29:	.word _5ERET
Lp30:	.word _5QUIT
Lt0:
	.word 0x414c
	.word 0x3400
Lt1:
	.word 0x7a65
	.word 0x726f
Lt2:
	.word 0x414c
	.word 0x3500
Lt3:
	.word 0x7468
	.word 0x7265
	.word 0x6500
Lt4:
	.word 0x414c
	.word 0x3400
Lt5:
	.word 0x666f
	.word 0x7572
Lt6:
	.word 0x414c
	.word 0x3500
Lt7:
	.word 0x6f74
	.word 0x6865
	.word 0x7200
Lb0:
	.word Ll2
	.word Ll1
	.word Ll1
	.word Ll3
	.word Ll4
	.word Ll4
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
	.word Ll1
	.word Ll1
Lt9:
	.word 0x414c
	.word 0x3300
Lt10:
	.word 0x7465
	.word 0x6e00
Lt11:
	.word 0x414c
	.word 0x3600
Lt12:
	.word 0x656c
	.word 0x6576
	.word 0x656e
Lt13:
	.word 0x414c
	.word 0x3600
Lt14:
	.word 0x7477
	.word 0x656c
	.word 0x7665
Lb1:
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll7
	.word Ll8
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
	.word Ll6
Lt16:
	.word 0x4937
