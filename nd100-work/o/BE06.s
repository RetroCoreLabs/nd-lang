# module BE06: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# W
	.space 1
Lv2:			# U1
	.space 1
Lv3:			# U2
	.space 1
Lv4:			# V1
	.space 1
Lv5:			# S1
	.space 1
Lv6:			# R4
	.space 2
Lv7:			# C1
	.space 1
Lv8:			# C2
	.space 1
Lr0:			# P
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	lda ,b -122
	.word 0154760
	std ,x 10
	jpl i Lp2
	jpl i Lp3
	jpl i Lp4
Lp0:	.word _5ENTR
Lp1:	.word Lt0
Lp2:	.word _5UTI4
Lp3:	.word _5ERET
Lp4:	.word _5LEAV
Lt0:
	.word 0x4938
Lr1:			# ADDU
Ll1:
	copy ad1 sl dx
	jpl i Lp5
	.word 3
	lda ,b -122
	add ,b -121
	jpl i Lp6
Lp5:	.word _5ENTR
Lp6:	.word _5LEAV
Lr2:			# WIDE
Ll2:
	copy ad1 sl dx
	jpl i Lp7
	.word 1
	sta ,b -122
	add Lp8
	jpl i Lp9
Lp7:	.word _5ENTR
Lp8:	.word 1000
Lp9:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp10
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	lda Lp11
	sta i Lp12
	aaa 1
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda Lp16
	sta i Lp12
	saa 100
	sta i Lp17
	lda i Lp12
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp12
	add i Lp17
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp12
	add i Lp17
	sta i Lp18
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp12
	sha 1
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp12
	ldt Lp19
	skp dt mlst sa
	jmp Ll4
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	jmp Ll3
Ll4:
	ldx ,b -126
	stz ,x 6
	jpl i Lp14
	jpl i Lp15
Ll3:
	lda i Lp12
	ldt i Lp17
	skp dt mlst sa
	jmp Ll6
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	jmp Ll5
Ll6:
	ldx ,b -126
	stz ,x 6
	jpl i Lp14
	jpl i Lp15
Ll5:
	lda i Lp17
	ldt i Lp12
	skp da mlst st
	jmp Ll8
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	jmp Ll7
Ll8:
	ldx ,b -126
	stz ,x 6
	jpl i Lp14
	jpl i Lp15
Ll7:
	lda i Lp12
	sub i Lp17
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp17
	sub i Lp12
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	saa -50
	sta i Lp26
	add i Lp12
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp26
	add i Lp12
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp26
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda Lp27
	jmp Lk3
Lp10:	.word _5INIT
Lp11:	.word 255
Lp12:	.word Lv2
Lp13:	.word Lv1
Lp14:	.word Lr0
Lp15:	.word _5ERET
Lp16:	.word 200
Lp17:	.word Lv3
Lp18:	.word Lv4
Lp19:	.word 150
Lp26:	.word Lv5
Lp27:	.word 60000
Lk3:
	sta i Lp18
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp18
	radd sa da
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp18
	aaa 1
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp18
	ldt Lp30
	skp dt mlst sa
	jmp Ll10
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	jmp Ll9
Ll10:
	ldx ,b -126
	stz ,x 6
	jpl i Lp14
	jpl i Lp15
Ll9:
	lda i Lp18
	add i Lp12
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	saa 65
	sta i Lp33
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp33
	aaa 1
	sta i Lp34
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda Lp35
	sta i Lp33
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	lda i Lp33
	sat 100
	skp dt mlst sa
	jmp Ll12
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	jmp Ll11
Ll12:
	ldx ,b -126
	stz ,x 6
	jpl i Lp14
	jpl i Lp15
Ll11:
	lda i Lp33
	ldt Lp38
	skp da eql st
	jmp Ll14
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	jmp Ll13
Ll14:
	ldx ,b -126
	stz ,x 6
	jpl i Lp14
	jpl i Lp15
Ll13:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	lda i Lp33
	swap cld sa dd
	std ,x 10
	jpl i Lp47
	jpl i Lp15
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	lda i Lp12
	swap cld sa dd
	std ,x 10
	jpl i Lp47
	jpl i Lp15
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp44
	stf ,x 7
	lda i Lp26
	.word 0154760
	std ,x 10
	jpl i Lp47
	jpl i Lp48
	saa 1
	jmp Lk4
Lp29:	.word _5ERET
Lp30:	.word 40000
Lp33:	.word Lv7
Lp34:	.word Lv8
Lp35:	.word 200
Lp38:	.word 200
Lp41:	.word Lt1
Lp42:	.word _5UTI4
Lp43:	.word Lt2
Lp44:	.word Lt3
Lk4:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp45
	stf ,x 7
	lda i Lp46
	swap cld sa dd
	std ,x 10
	jpl i Lp42
	jpl i Lp29
	lda Lp49
	ldx ,b -126
	sta ,x 6
	saa 100
	sta ,x 7
	jpl i Lp50
	jpl i Lp29
	sta i Lp51
	ldx ,b -126
	sta ,x 6
	jpl i Lp52
	jpl i Lp29
	lda i Lp53
	ldx ,b -126
	sta ,x 6
	saa 20
	sta ,x 7
	jpl i Lp50
	jpl i Lp29
	sta i Lp51
	ldx ,b -126
	sta ,x 6
	jpl i Lp52
	jpl i Lp29
	lda i Lp53
	jpl i Lp54
	jpl i Lp29
	sta i Lp51
	ldx ,b -126
	sta ,x 6
	jpl i Lp52
	jpl i Lp29
	ldd Lp55
	std i Lp56
	rinc dd
	radd adc da
	copy sd da
	sta i Lp51
	ldx ,b -126
	sta ,x 6
	jpl i Lp52
	jpl i Lp29
	lda i Lp53
	ldx ,b -126
	sta ,x 6
	jpl i Lp52
	jpl i Lp29
	lda i Lp53
	add i Lp57
	ldx ,b -126
	sta ,x 6
	jpl i Lp52
	jpl i Lp29
	lda i Lp58
	ldx ,b -126
	sta ,x 6
	jpl i Lp52
	jpl i Lp29
	jpl i Lp59
Lp45:	.word Lt4
Lp46:	.word Lv4
Lp47:	.word _5UTI4
Lp48:	.word _5ERET
Lp49:	.word 200
Lp50:	.word Lr1
Lp51:	.word Lv1
Lp52:	.word Lr0
Lp53:	.word Lv2
Lp54:	.word Lr2
Lp55:	.word 1
	.word 34463
Lp56:	.word Lv6
Lp57:	.word Lv3
Lp58:	.word Lv5
Lp59:	.word _5QUIT
Lt1:
	.word 0x4938
Lt2:
	.word 0x4938
Lt3:
	.word 0x4938
Lt4:
	.word 0x4938
