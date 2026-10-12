# module CSF: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lr0:			# R0
Ll3:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	stz ,b -120
	lda ,b -122
	sat 1
	skp dt mgre sa
	jmp Ll1
	skp da mgre
	jmp Ll1
	copy sa dx
	ldx ,x i Lp2
	jmp ,x 0
Ll2:
	saa 5
	sta ,b -120
	jmp Ll0
Ll1:
	saa 6
	sta ,b -120
Ll0:
	jpl i Lp4
Lp0:	.word _5ENTR
Lp2:	.word Lb0
Lp4:	.word _5LEAV
Lb0:
	.word Ll2
	.word Ll1
Lr1:			# R1
Ll7:
	copy ad1 sl dx
	jpl i Lp5
	.word 3
	stz ,b -120
	lda ,b -122
	sat 3
	skp dt mgre sa
	jmp Ll5
	skp da mgre
	jmp Ll5
	copy sa dx
	ldx ,x i Lp7
	jmp ,x 0
Ll6:
	saa 5
	sta ,b -120
	jmp Ll4
Ll5:
	saa 6
	sta ,b -120
Ll4:
	jpl i Lp9
Lp5:	.word _5ENTR
Lp7:	.word Lb1
Lp9:	.word _5LEAV
Lb1:
	.word Ll6
	.word Ll5
	.word Ll5
	.word Ll5
Lr2:			# R2
Ll11:
	copy ad1 sl dx
	jpl i Lp10
	.word 3
	stz ,b -120
	lda ,b -122
	sat 7
	skp dt mgre sa
	jmp Ll9
	skp da mgre
	jmp Ll9
	copy sa dx
	ldx ,x i Lp12
	jmp ,x 0
Ll10:
	saa 5
	sta ,b -120
	jmp Ll8
Ll9:
	saa 6
	sta ,b -120
Ll8:
	jpl i Lp14
Lp10:	.word _5ENTR
Lp12:	.word Lb2
Lp14:	.word _5LEAV
Lb2:
	.word Ll10
	.word Ll9
	.word Ll9
	.word Ll9
	.word Ll9
	.word Ll9
	.word Ll9
	.word Ll9
Lr3:			# R3
Ll15:
	copy ad1 sl dx
	jpl i Lp15
	.word 3
	stz ,b -120
	lda ,b -122
	sat 15
	skp dt mgre sa
	jmp Ll13
	skp da mgre
	jmp Ll13
	copy sa dx
	ldx ,x i Lp17
	jmp ,x 0
Ll14:
	saa 5
	sta ,b -120
	jmp Ll12
Ll13:
	saa 6
	sta ,b -120
Ll12:
	jpl i Lp19
Lp15:	.word _5ENTR
Lp17:	.word Lb3
Lp19:	.word _5LEAV
Lb3:
	.word Ll14
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
	.word Ll13
Lr4:			# R4
Ll19:
	copy ad1 sl dx
	jpl i Lp20
	.word 3
	stz ,b -120
	lda ,b -122
	sat 127
	skp dt mgre sa
	jmp Ll17
	skp da mgre
	jmp Ll17
	copy sa dx
	ldx ,x i Lp22
	jmp ,x 0
Ll18:
	saa 5
	sta ,b -120
	jmp Ll16
Ll17:
	saa 6
	sta ,b -120
Ll16:
	jpl i Lp24
Lp20:	.word _5ENTR
Lp22:	.word Lb4
Lp24:	.word _5LEAV
Lb4:
	.word Ll18
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
	.word Ll17
Lr5:			# R5
Ll23:
	copy ad1 sl dx
	jpl i Lp25
	.word 3
	stz ,b -120
	lda ,b -122
	ldt Lp26
	skp dt mgre sa
	jmp Ll21
	skp da mgre
	jmp Ll21
	copy sa dx
	ldx ,x i Lp28
	jmp ,x 0
Ll22:
	saa 5
	sta ,b -120
	jmp Ll20
Ll21:
	saa 6
	sta ,b -120
Ll20:
	jpl i Lp30
Lp25:	.word _5ENTR
Lp26:	.word 255
Lp28:	.word Lb5
Lp30:	.word _5LEAV
Lb5:
	.word Ll22
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
	.word Ll21
Lr6:			# R6
Ll27:
	copy ad1 sl dx
	jpl i Lp31
	.word 3
	stz ,b -120
	lda ,b -122
	sat 7
	skp dt mgre sa
	jmp Ll25
	skp da mgre
	jmp Ll25
	copy sa dx
	ldx ,x i Lp33
	jmp ,x 0
Ll26:
	saa 5
	sta ,b -120
	jmp Ll24
Ll25:
	saa 6
	sta ,b -120
Ll24:
	jpl i Lp35
Lp31:	.word _5ENTR
Lp33:	.word Lb6
Lp35:	.word _5LEAV
Lb6:
	.word Ll25
	.word Ll26
	.word Ll25
	.word Ll25
	.word Ll25
	.word Ll25
	.word Ll25
	.word Ll25
Lr7:			# R7
Ll31:
	copy ad1 sl dx
	jpl i Lp36
	.word 3
	stz ,b -120
	lda ,b -122
	sat 3
	skp dt mgre sa
	jmp Ll29
	skp da mgre
	jmp Ll29
	copy sa dx
	ldx ,x i Lp38
	jmp ,x 0
Ll30:
	saa 5
	sta ,b -120
	jmp Ll28
Ll29:
	saa 6
	sta ,b -120
Ll28:
	jpl i Lp40
Lp36:	.word _5ENTR
Lp38:	.word Lb7
Lp40:	.word _5LEAV
Lb7:
	.word Ll29
	.word Ll30
	.word Ll29
	.word Ll29
Lr8:			# R8
Ll35:
	copy ad1 sl dx
	jpl i Lp41
	.word 3
	stz ,b -120
	lda ,b -122
	sat 1
	skp dt mgre sa
	jmp Ll33
	skp da mgre
	jmp Ll33
	copy sa dx
	ldx ,x i Lp43
	jmp ,x 0
Ll34:
	saa 5
	sta ,b -120
	jmp Ll32
Ll33:
	saa 6
	sta ,b -120
Ll32:
	jpl i Lp45
Lp41:	.word _5ENTR
Lp43:	.word Lb8
Lp45:	.word _5LEAV
Lb8:
	.word Ll34
	.word Ll33
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp46
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	ldx ,b -126
	stz ,x 6
	jpl i Lp47
	jpl i Lp48
	sta i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp50
	stf ,x 7
	lda i Lp49
	.word 0154760
	std ,x 10
	jpl i Lp51
	jpl i Lp48
	ldx ,b -126
	stz ,x 6
	jpl i Lp52
	jpl i Lp48
	sta i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp53
	stf ,x 7
	lda i Lp49
	.word 0154760
	std ,x 10
	jpl i Lp51
	jpl i Lp48
	ldx ,b -126
	stz ,x 6
	jpl i Lp54
	jpl i Lp48
	sta i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp55
	stf ,x 7
	lda i Lp49
	.word 0154760
	std ,x 10
	jpl i Lp64
	jpl i Lp65
	ldx ,b -126
	stz ,x 6
	jpl i Lp56
	jpl i Lp65
	sta i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp57
	stf ,x 7
	lda i Lp49
	.word 0154760
	std ,x 10
	jpl i Lp64
	jpl i Lp65
	ldx ,b -126
	stz ,x 6
	jpl i Lp58
	jpl i Lp65
	sta i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp59
	stf ,x 7
	lda i Lp49
	.word 0154760
	std ,x 10
	jpl i Lp64
	jpl i Lp65
	ldx ,b -126
	stz ,x 6
	jpl i Lp60
	jpl i Lp65
	sta i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp61
	stf ,x 7
	lda i Lp49
	.word 0154760
	std ,x 10
	jpl i Lp64
	jpl i Lp65
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp62
	jpl i Lp65
	sta i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp63
	stf ,x 7
	lda i Lp49
	.word 0154760
	std ,x 10
	jmp Lk9
Lp46:	.word _5INIT
Lp47:	.word Lr0
Lp48:	.word _5ERET
Lp49:	.word Lv1
Lp50:	.word Lt9
Lp51:	.word _5UTI4
Lp52:	.word Lr1
Lp53:	.word Lt10
Lp54:	.word Lr2
Lp55:	.word Lt11
Lp56:	.word Lr3
Lp57:	.word Lt12
Lp58:	.word Lr4
Lp59:	.word Lt13
Lp60:	.word Lr5
Lp61:	.word Lt14
Lp62:	.word Lr6
Lp63:	.word Lt15
Lk9:
	jpl i Lp51
	jpl i Lp48
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp66
	jpl i Lp48
	sta i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp67
	stf ,x 7
	lda i Lp49
	.word 0154760
	std ,x 10
	jpl i Lp51
	jpl i Lp48
	ldx ,b -126
	stz ,x 6
	jpl i Lp68
	jpl i Lp48
	sta i Lp49
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp69
	stf ,x 7
	lda i Lp49
	.word 0154760
	std ,x 10
	jpl i Lp51
	jpl i Lp48
	jpl i Lp70
Lp64:	.word _5UTI4
Lp65:	.word _5ERET
Lp66:	.word Lr7
Lp67:	.word Lt16
Lp68:	.word Lr8
Lp69:	.word Lt17
Lp70:	.word _5QUIT
Lt9:
	.word 0x4937
Lt10:
	.word 0x4937
Lt11:
	.word 0x4937
Lt12:
	.word 0x4937
Lt13:
	.word 0x4937
Lt14:
	.word 0x4937
Lt15:
	.word 0x4937
Lt16:
	.word 0x4937
Lt17:
	.word 0x4937
