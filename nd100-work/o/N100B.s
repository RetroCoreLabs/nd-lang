# module N100B: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 7
	sta i Lp1
	lda Lp2
	sta i Lp3
	lda i Lp1
	sat 7
	skp da eql st
	jmp Ll1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	ldd Lp6
	std ,x 10
	jpl i Lp7
	jpl i Lp8
Ll1:
Ll0:
	lda i Lp1
	sat 7
	skp da ueq st
	jmp Ll3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	ldd Lp11
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	jmp Ll2
Ll3:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	ldd Lp14
	std ,x 10
	jpl i Lp7
	jpl i Lp8
Ll2:
	lda i Lp1
	ldt i Lp3
	skp da lst st
	jmp Ll5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	ldd Lp17
	std ,x 10
	jpl i Lp7
	jpl i Lp8
Ll5:
Ll4:
	lda i Lp1
	ldt i Lp3
	skp dt lst sa
	jmp Ll7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	ldd Lp20
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	jmp Ll6
Ll7:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	ldd Lp23
	std ,x 10
	jpl i Lp7
	jpl i Lp8
Ll6:
	lda i Lp1
	sat 7
	skp dt gre sa
	jmp Ll9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	ldd Lp26
	std ,x 10
	jpl i Lp7
	jpl i Lp8
Ll9:
Ll8:
	lda i Lp1
	ldt i Lp3
	skp da gre st
	jmp Ll11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	ldd Lp29
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 300
Lp3:	.word Lv2
Lp5:	.word Lt0
Lp6:	.word 0
	.word 1
Lp7:	.word _5UTI4
Lp8:	.word _5ERET
Lp10:	.word Lt1
Lp11:	.word 0
	.word 2
Lp13:	.word Lt2
Lp14:	.word 0
	.word 3
Lp16:	.word Lt3
Lp17:	.word 0
	.word 4
Lp19:	.word Lt4
Lp20:	.word 0
	.word 5
Lp22:	.word Lt5
Lp23:	.word 0
	.word 6
Lp25:	.word Lt6
Lp26:	.word 0
	.word 7
Lp28:	.word Lt7
Lp29:	.word 0
	.word 8
Lk0:
	jpl i Lp7
	jpl i Lp8
	jmp Ll10
Ll11:
	lda i Lp3
	ldt Lp33
	skp da gre st
	jmp Ll12
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	ldd Lp36
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	jmp Ll10
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	ldd Lp38
	std ,x 10
	jpl i Lp7
	jpl i Lp8
Ll10:
	lda i Lp3
	ldt Lp39
	skp da lst st
	jmp Ll14
	saa 11
	sta i Lp41
Ll14:
Ll13:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp41
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	lda i Lp3
	ldt Lp43
	skp dt lst sa
	jmp Ll16
	saa 12
	sta i Lp41
Ll16:
Ll15:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp45
	stf ,x 7
	lda i Lp41
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	lda i Lp1
	aaa 1
	sta ,b -122
	lda i Lp3
	sub Lp46
	copy sa dt
	lda ,b -122
	skp da eql st
	jmp Ll18
	saa 13
	sta i Lp41
Ll18:
Ll17:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp48
	stf ,x 7
	lda i Lp41
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	lda i Lp3
	ldt i Lp1
	skp dt gre sa
	jmp Ll20
	saa 14
	sta i Lp41
Ll20:
Ll19:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp50
	stf ,x 7
	lda i Lp41
	.word 0154760
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	saa 0
	ldt i Lp51
	skp da eql st
	jmp Ll22
	saa 15
	sta i Lp41
Ll22:
Ll21:
	lda i Lp51
	ldt i Lp53
	skp da ueq st
	jmp Ll24
	saa 16
	sta i Lp41
Ll24:
Ll23:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	jmp Lk1
Lp30:	.word _5UTI4
Lp31:	.word _5ERET
Lp33:	.word 300
Lp35:	.word Lt8
Lp36:	.word 0
	.word 9
Lp37:	.word Lt9
Lp38:	.word 0
	.word 10
Lp39:	.word 1000
Lp41:	.word Lv3
Lp42:	.word Lt10
Lp43:	.word 1000
Lp45:	.word Lt11
Lp46:	.word 292
Lp48:	.word Lt12
Lp50:	.word Lt13
Lp51:	.word Lv1
Lp53:	.word Lv2
Lk1:
	ldt Lp55
	stf ,x 7
	lda i Lp41
	.word 0154760
	std ,x 10
	jpl i Lp30
	jpl i Lp31
	lda i Lp51
	jap Ll26
	saa 17
	sta i Lp41
Ll26:
Ll25:
	lda i Lp51
	skp lst sa
	jmp Ll28
	saa 18
	sta i Lp41
Ll28:
Ll27:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp60
	stf ,x 7
	lda i Lp41
	.word 0154760
	std ,x 10
	jpl i Lp30
	jpl i Lp31
	lda i Lp51
	jan Ll30
	saa 19
	sta i Lp41
Ll30:
Ll29:
	lda i Lp51
	skp gre sa
	jmp Ll32
	saa 20
	sta i Lp41
Ll32:
Ll31:
	lda i Lp51
	jaf Ll34
	saa 21
	sta i Lp41
Ll34:
Ll33:
	lda i Lp51
	jaz Ll36
	saa 22
	sta i Lp41
Ll36:
Ll35:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp65
	stf ,x 7
	lda i Lp41
	.word 0154760
	std ,x 10
	jpl i Lp30
	jpl i Lp31
	jpl i Lp66
Lp55:	.word Lt14
Lp56:	.word _5UTI4
Lp57:	.word _5ERET
Lp60:	.word Lt15
Lp65:	.word Lt16
Lp66:	.word _5QUIT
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
Lt8:
	.word 0x4934
Lt9:
	.word 0x4934
Lt10:
	.word 0x4934
Lt11:
	.word 0x4934
Lt12:
	.word 0x4934
Lt13:
	.word 0x4934
Lt14:
	.word 0x4934
Lt15:
	.word 0x4934
Lt16:
	.word 0x4934
