# module LT: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# R4
	.space 2
Lv2:			# Q4
	.space 2
Lv3:			# U
	.space 1
Lv4:			# U2
	.space 1
Lv5:			# V
	.space 1
Lv6:			# W
	.space 1
Lv7:			# A4
	.space 2
Lv8:			# X4
	.space 2
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	ldd Lp1
	std i Lp2
	ldd Lp3
	std i Lp4
	lda Lp5
	sta i Lp6
	saa 3
	sta i Lp7
	saa -5
	sta i Lp8
	ldd Lp9
	std i Lp10
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp11
	jpl i Lp12
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp16
	jpl i Lp12
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp18
	jpl i Lp12
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	ldd Lp20
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp11
	jpl i Lp12
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	ldd i Lp4
	ldx ,b -126
	std ,x 6
	ldd i Lp10
	jpl i Lp11
	jpl i Lp12
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	ldd i Lp10
	ldx ,b -126
	std ,x 6
	ldd i Lp2
	jpl i Lp11
	jpl i Lp12
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 1
	.word 24464
Lp2:	.word Lv1
Lp3:	.word 0
	.word 7
Lp4:	.word Lv2
Lp5:	.word 60000
Lp6:	.word Lv3
Lp7:	.word Lv4
Lp8:	.word Lv6
Lp9:	.word 1
	.word 34464
Lp10:	.word Lv7
Lp11:	.word _5IDV
Lp12:	.word _5ERET
Lp13:	.word Lv8
Lp14:	.word Lt0
Lp15:	.word _5UTI4
Lp16:	.word _5IMOD
Lp17:	.word Lt1
Lp18:	.word _5IMU
Lp19:	.word Lt2
Lp20:	.word 0
	.word 7
Lp21:	.word Lt3
Lp22:	.word Lt4
Lp23:	.word Lt5
Lk0:
	jpl i Lp15
	jpl i Lp12
	lda i Lp6
	swap cld sa dd
	ldt i Lp8
	rdiv st
	.word 0154760
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	lda i Lp6
	mpy i Lp7
	swap cld sa dd
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	lda i Lp6
	swap cld sa dd
	std ,b -122
	lda i Lp7
	swap cld sa dd
	ldx ,b -126
	std ,x 6
	ldd ,b -122
	jpl i Lp11
	jpl i Lp12
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	lda i Lp6
	sub i Lp7
	.word 0154760
	std i Lp13
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	ldd i Lp13
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp dl mgre sa
	jmp Ll14
	skp da ueq sl
	skp dt mlst sd
	jmp Ll1
Ll14:
	saa 1
	sta i Lp32
	jmp Ll0
Ll1:
	saa 2
	sta i Lp32
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp15
	jpl i Lp12
	ldd i Lp10
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp dl mgre sa
	jmp Ll15
	skp da ueq sl
	skp dt mlst sd
	jmp Ll3
Ll15:
	saa 1
	sta i Lp32
	jmp Ll2
Ll3:
	saa 2
	sta i Lp32
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldd i Lp38
	jmp Lk1
Lp24:	.word _5UTI4
Lp25:	.word _5ERET
Lp26:	.word Lt6
Lp27:	.word Lt7
Lp29:	.word Lt8
Lp30:	.word Lt9
Lp32:	.word Lv5
Lp34:	.word Lt10
Lp37:	.word Lt11
Lp38:	.word Lv1
Lk1:
	skp da ueq
	skp dd eql
	jmp Ll5
	saa 1
	sta i Lp32
	jmp Ll4
Ll5:
	saa 2
	sta i Lp32
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp41
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	sat 5
	copy dl
	ldd i Lp38
	skp da mgre sl
	jmp Ll16
	skp da ueq sl
	skp dd mlst st
	jmp Ll7
Ll16:
	saa 1
	sta i Lp32
	jmp Ll6
Ll7:
	saa 2
	sta i Lp32
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp46
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp47
	ldt i Lp48
	skp dt mlst sa
	jmp Ll9
	saa 1
	sta i Lp32
	jmp Ll8
Ll9:
	saa 2
	sta i Lp32
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp51
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp48
	ldt i Lp47
	skp da mlst st
	jmp Ll11
	saa 1
	sta i Lp32
	jmp Ll10
Ll11:
	saa 2
	sta i Lp32
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp54
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	lda i Lp47
	swap cld sa dd
	std ,b -122
	ldd i Lp55
	copy sd dt
	copy sa dl
	ldd ,b -122
	skp dl gre sa
	jmp Ll17
	skp da ueq sl
	skp dt mlst sd
	jmp Ll13
Ll17:
	saa 1
	sta i Lp32
	jmp Ll12
Ll13:
	saa 2
	sta i Lp32
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp58
	stf ,x 7
	lda i Lp32
	.word 0154760
	std ,x 10
	jpl i Lp24
	jpl i Lp25
	ldd i Lp38
	copy sd da
	sta i Lp48
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp59
	stf ,x 7
	jmp Lk2
Lp41:	.word Lt12
Lp46:	.word Lt13
Lp47:	.word Lv3
Lp48:	.word Lv6
Lp51:	.word Lt14
Lp54:	.word Lt15
Lp55:	.word Lv7
Lp58:	.word Lt16
Lp59:	.word Lt17
Lk2:
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp60
	jpl i Lp61
	ldd i Lp62
	rinc dd
	radd adc da
	copy sd da
	sta i Lp48
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp63
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp60
	jpl i Lp61
	lda i Lp47
	swap cld sa dd
	copy sd dt
	copy sa dl
	ldd i Lp62
	radd st dd
	radd adc sl da
	copy sd da
	sta i Lp48
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	lda i Lp48
	.word 0154760
	std ,x 10
	jpl i Lp60
	jpl i Lp61
	jpl i Lp65
Lp60:	.word _5UTI4
Lp61:	.word _5ERET
Lp62:	.word Lv1
Lp63:	.word Lt18
Lp64:	.word Lt19
Lp65:	.word _5QUIT
Lt0:
	.word 0x4931
	.word 0x3100
Lt1:
	.word 0x4931
	.word 0x3100
Lt2:
	.word 0x4931
	.word 0x3100
Lt3:
	.word 0x4931
	.word 0x3100
Lt4:
	.word 0x4931
	.word 0x3100
Lt5:
	.word 0x4931
	.word 0x3100
Lt6:
	.word 0x4931
	.word 0x3100
Lt7:
	.word 0x4931
	.word 0x3100
Lt8:
	.word 0x4931
	.word 0x3100
Lt9:
	.word 0x4931
	.word 0x3100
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
Lt17:
	.word 0x4938
Lt18:
	.word 0x4938
Lt19:
	.word 0x4938
