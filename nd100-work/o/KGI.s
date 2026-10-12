# module KGI: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# L4
	.space 2
Lv4:			# F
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
	saa 1
	sta i Lp1
	ldd Lp2
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp7
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp9
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp11
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	ldd Lp13
	std i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	ldd i Lp3
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jmp Ll1
	saa 1
	sta i Lp16
	jmp Ll0
Ll1:
	saa 2
	sta i Lp16
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jmp Ll3
	saa 1
	sta i Lp16
	jmp Ll2
Ll3:
	saa 2
	sta i Lp16
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	sta i Lp16
	jmp Ll4
Ll5:
	saa 2
	sta i Lp16
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 32768
	.word 0
Lp3:	.word Lv3
Lp4:	.word Lt0
Lp5:	.word _5UTI4
Lp6:	.word _5ERET
Lp7:	.word 32768
	.word 0
Lp8:	.word Lt1
Lp9:	.word 0
	.word 0
Lp10:	.word Lt2
Lp11:	.word 0
	.word 0
Lp12:	.word Lt3
Lp13:	.word 65535
	.word 65529
Lp14:	.word Lt4
Lp16:	.word Lv2
Lp18:	.word Lt5
Lp21:	.word Lt6
Lp23:	.word Lt7
Lk0:
	jpl i Lp5
	jpl i Lp6
	saa 1
	sta i Lp16
	jmp Ll6
Ll7:
	saa 2
	sta i Lp16
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jmp Ll9
	saa 1
	sta i Lp16
	jmp Ll8
Ll9:
	saa 2
	sta i Lp16
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jmp Ll11
	saa 1
	sta i Lp16
	jmp Ll10
Ll11:
	saa 2
	sta i Lp16
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	sta i Lp16
	jmp Ll12
Ll13:
	saa 2
	sta i Lp16
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	sta i Lp16
	jmp Ll14
Ll15:
	saa 2
	sta i Lp16
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	jmp Ll17
	saa 1
	sta i Lp16
	jmp Ll16
Ll17:
	saa 2
	sta i Lp16
Ll16:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	sta i Lp16
	jmp Ll18
Ll19:
	saa 2
	sta i Lp16
Ll18:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jmp Lk1
Lp27:	.word Lt8
Lp30:	.word Lt9
Lp33:	.word Lt10
Lp35:	.word Lt11
Lp37:	.word Lt12
Lp40:	.word Lt13
Lp42:	.word Lt14
Lk1:
	jpl i Lp43
	jpl i Lp44
	jmp Ll21
	saa 1
	sta i Lp46
	jmp Ll20
Ll21:
	saa 2
	sta i Lp46
Ll20:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp48
	stf ,x 7
	lda i Lp46
	.word 0154760
	std ,x 10
	jpl i Lp43
	jpl i Lp44
	stz i Lp49
	lda i Lp49
	jaz Ll23
	saa 1
	sta i Lp46
	jmp Ll22
Ll23:
	saa 2
	sta i Lp46
Ll22:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp52
	stf ,x 7
	lda i Lp46
	.word 0154760
	std ,x 10
	jpl i Lp43
	jpl i Lp44
	saa 1
	sta i Lp49
	jaz Ll25
	saa 1
	sta i Lp46
	jmp Ll24
Ll25:
	saa 2
	sta i Lp46
Ll24:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp55
	stf ,x 7
	lda i Lp46
	.word 0154760
	std ,x 10
	jpl i Lp43
	jpl i Lp44
	saa 5
	sta i Lp46
Ll26:
	jmp Ll27
	saa 6
	sta i Lp46
	jmp Ll26
Ll27:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp57
	stf ,x 7
	lda i Lp46
	.word 0154760
	std ,x 10
	jpl i Lp43
	jpl i Lp44
	jpl i Lp58
Lp43:	.word _5UTI4
Lp44:	.word _5ERET
Lp46:	.word Lv2
Lp48:	.word Lt15
Lp49:	.word Lv4
Lp52:	.word Lt16
Lp55:	.word Lt17
Lp57:	.word Lt18
Lp58:	.word _5QUIT
Lt0:
	.word 0x4931
	.word 0x3200
Lt1:
	.word 0x4931
	.word 0x3200
Lt2:
	.word 0x4931
	.word 0x3200
Lt3:
	.word 0x4931
	.word 0x3200
Lt4:
	.word 0x4931
	.word 0x3200
Lt5:
	.word 0x4931
	.word 0x3200
Lt6:
	.word 0x4931
	.word 0x3200
Lt7:
	.word 0x4931
	.word 0x3200
Lt8:
	.word 0x4931
	.word 0x3200
Lt9:
	.word 0x4931
	.word 0x3200
Lt10:
	.word 0x4931
	.word 0x3200
Lt11:
	.word 0x4931
	.word 0x3200
Lt12:
	.word 0x4931
	.word 0x3200
Lt13:
	.word 0x4931
	.word 0x3200
Lt14:
	.word 0x4931
	.word 0x3200
Lt15:
	.word 0x4931
	.word 0x3200
Lt16:
	.word 0x4931
	.word 0x3200
Lt17:
	.word 0x4931
	.word 0x3200
Lt18:
	.word 0x4931
	.word 0x3200
