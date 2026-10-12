# module SH2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# V
	.space 1
Lv2:			# K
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
	lda Lp1
	sta i Lp2
	sha 1
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 2
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 3
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 4
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 5
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 6
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 7
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 8
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp3
	.word 0154760
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 3000
Lp2:	.word Lv1
Lp3:	.word Lv2
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word Lt1
Lp8:	.word Lt2
Lp9:	.word Lt3
Lp10:	.word Lt4
Lp11:	.word Lt5
Lp12:	.word Lt6
Lp13:	.word Lt7
Lk0:
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 9
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 10
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 12
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	sha 14
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	mpy Lp20
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	mpy Lp22
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	mpy Lp24
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	lda i Lp2
	mpy Lp26
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda i Lp29
	mpy Lp30
	jmp Lk1
Lp14:	.word _5UTI4
Lp15:	.word _5ERET
Lp16:	.word Lt8
Lp17:	.word Lt9
Lp18:	.word Lt10
Lp19:	.word Lt11
Lp20:	.word 32768
Lp21:	.word Lt12
Lp22:	.word 65534
Lp23:	.word Lt13
Lp24:	.word 65532
Lp25:	.word Lt14
Lp26:	.word 65280
Lp27:	.word Lt15
Lp28:	.word Lv2
Lp29:	.word Lv1
Lp30:	.word 3
Lk1:
	sta i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda i Lp29
	sta i Lp28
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
	jpl i Lp14
	jpl i Lp15
	lda i Lp29
	mpy Lp35
	sta i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	saa 2
	mpy i Lp29
	sta i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda Lp38
	mpy i Lp29
	sta i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp39
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda Lp40
	mpy i Lp29
	sta i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda i Lp29
	swap cld sa dd
	sat 2
	rdiv st
	sta i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp14
	jpl i Lp15
	lda i Lp29
	swap cld sa dd
	sat 4
	rdiv st
	sta i Lp28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp29
	swap cld sa dd
	sat 8
	rdiv st
	sta i Lp44
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	jmp Lk2
Lp31:	.word Lt16
Lp32:	.word _5UTI4
Lp33:	.word _5ERET
Lp34:	.word Lt17
Lp35:	.word 0
Lp36:	.word Lt18
Lp37:	.word Lt19
Lp38:	.word 256
Lp39:	.word Lt20
Lp40:	.word 1024
Lp41:	.word Lt21
Lp42:	.word Lt22
Lp43:	.word Lt23
Lp44:	.word Lv2
Lk2:
	swap cld sa dd
	ldt Lp45
	stf ,x 7
	lda i Lp44
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp48
	swap cld sa dd
	sat 16
	rdiv st
	sta i Lp44
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	lda i Lp44
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp48
	swap cld sa dd
	ldt Lp50
	rdiv st
	sta i Lp44
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp51
	stf ,x 7
	lda i Lp44
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp48
	swap cld sa dd
	ldt Lp52
	rdiv st
	sta i Lp44
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp53
	stf ,x 7
	lda i Lp44
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp48
	swap cld sa dd
	ldt Lp54
	rdiv st
	sta i Lp44
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp55
	stf ,x 7
	lda i Lp44
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp48
	swap cld sa dd
	sat -2
	rdiv st
	sta i Lp44
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp56
	stf ,x 7
	lda i Lp44
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp48
	swap cld sa dd
	sat 1
	rdiv st
	sta i Lp44
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp57
	stf ,x 7
	lda i Lp44
	.word 0154760
	std ,x 10
	jpl i Lp32
	jpl i Lp33
	lda i Lp48
	swap cld sa dd
	sat 2
	rdiv st
	copy sd da
	sta i Lp44
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp58
	stf ,x 7
	lda i Lp44
	.word 0154760
	jmp Lk3
Lp45:	.word Lt24
Lp48:	.word Lv1
Lp49:	.word Lt25
Lp50:	.word 256
Lp51:	.word Lt26
Lp52:	.word 1024
Lp53:	.word Lt27
Lp54:	.word 16384
Lp55:	.word Lt28
Lp56:	.word Lt29
Lp57:	.word Lt30
Lp58:	.word Lt31
Lk3:
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	lda i Lp48
	swap cld sa dd
	ldt Lp61
	rdiv st
	copy sd da
	sta i Lp62
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp63
	stf ,x 7
	lda i Lp62
	.word 0154760
	std ,x 10
	jpl i Lp59
	jpl i Lp60
	jpl i Lp64
Lp59:	.word _5UTI4
Lp60:	.word _5ERET
Lp61:	.word 256
Lp62:	.word Lv2
Lp63:	.word Lt32
Lp64:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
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
Lt18:
	.word 0x4937
Lt19:
	.word 0x4937
Lt20:
	.word 0x4937
Lt21:
	.word 0x4937
Lt22:
	.word 0x4937
Lt23:
	.word 0x4937
Lt24:
	.word 0x4937
Lt25:
	.word 0x4937
Lt26:
	.word 0x4937
Lt27:
	.word 0x4937
Lt28:
	.word 0x4937
Lt29:
	.word 0x4937
Lt30:
	.word 0x4937
Lt31:
	.word 0x4937
Lt32:
	.word 0x4937
