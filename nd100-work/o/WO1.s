# module WO1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# M
	.space 1
Lv3:			# Y
	.space 1
Lv4:			# Z
	.space 1
Lr0:			# LOC
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	lda ,b -122
	and ,b -121
	sta ,b -119
	and i Lp1
	sta ,b -119
	ora ,b -121
	sta ,b -119
	ldt ,b -122
	rexo st da
	sta ,b -119
	and Lp2
	sta ,b -119
	jpl i Lp3
Lp0:	.word _5ENTR
Lp1:	.word Lv2
Lp2:	.word 127
Lp3:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp4
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	lda Lp5
	sta i Lp6
	lda Lp7
	sta i Lp8
	lda i Lp6
	and Lp9
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	and Lp14
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	and i Lp8
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	ora Lp17
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	ora Lp19
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	ora i Lp8
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	sat 7
	rexo st da
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	ldt Lp23
	rexo st da
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	jmp Lk1
Lp4:	.word _5INIT
Lp5:	.word 1234
Lp6:	.word Lv1
Lp7:	.word 255
Lp8:	.word Lv2
Lp9:	.word 127
Lp10:	.word Lv3
Lp11:	.word Lt0
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp14:	.word 300
Lp15:	.word Lt1
Lp16:	.word Lt2
Lp17:	.word 7
Lp18:	.word Lt3
Lp19:	.word 300
Lp20:	.word Lt4
Lp21:	.word Lt5
Lp22:	.word Lt6
Lp23:	.word 300
Lk1:
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	ldt i Lp8
	rexo st da
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	aaa 1
	and i Lp8
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp8
	aaa 1
	and i Lp6
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	aaa 1
	sta ,b -122
	lda i Lp8
	aaa -1
	ora ,b -122
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp6
	aaa 1
	sta ,b -122
	lda i Lp8
	aaa -1
	ldt ,b -122
	rexo st da
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	saa 7
	and i Lp6
	sta i Lp10
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp10
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp33
	sta i Lp34
	and i Lp35
	sta i Lp10
	lda i Lp35
	and i Lp34
	sta i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp36
	jmp Lk2
Lp24:	.word Lt7
Lp27:	.word Lt8
Lp28:	.word Lt9
Lp29:	.word Lt10
Lp30:	.word Lt11
Lp31:	.word Lt12
Lp32:	.word Lt13
Lp33:	.word Lv1
Lp34:	.word Lv4
Lp35:	.word Lv2
Lp36:	.word Lv3
Lp37:	.word Lt14
Lk2:
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	lda i Lp33
	.word 0154760
	ldt i Lp35
	rdiv st
	sta i Lp34
	ora i Lp35
	sta i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp36
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	lda i Lp33
	and Lp41
	sta i Lp36
	lda i Lp33
	and Lp42
	sta i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp43
	stf ,x 7
	lda i Lp36
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp44
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	lda Lp45
	ldx ,b -126
	sta ,x 6
	lda Lp46
	sta ,x 7
	jpl i Lp47
	jpl i Lp39
	sta i Lp36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp48
	stf ,x 7
	lda i Lp36
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	lda i Lp33
	and Lp49
	sat 2
	skp da eql st
	jmp Ll2
	saa 1
	sta i Lp36
Ll2:
Ll1:
	lda i Lp33
	and i Lp35
	jaz Ll4
	saa 2
	sta i Lp34
Ll4:
Ll3:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp52
	stf ,x 7
	lda i Lp36
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp53
	stf ,x 7
	lda i Lp34
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	jpl i Lp54
Lp38:	.word _5UTI4
Lp39:	.word _5ERET
Lp40:	.word Lt15
Lp41:	.word 65535
Lp42:	.word 0
Lp43:	.word Lt16
Lp44:	.word Lt17
Lp45:	.word 1023
Lp46:	.word 4660
Lp47:	.word Lr0
Lp48:	.word Lt18
Lp49:	.word 2
Lp52:	.word Lt19
Lp53:	.word Lt20
Lp54:	.word _5QUIT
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
