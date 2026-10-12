# module LB: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A4
	.space 2
Lv2:			# B4
	.space 2
Lv3:			# V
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
	ldd Lp1
	std i Lp2
	ldd Lp3
	std i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp da ueq sl
	skp dd eql st
	jmp Ll1
	saa 1
	sta i Lp6
	jmp Ll0
Ll1:
	saa 2
	sta i Lp6
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp da eql sl
	jmp Ll22
	skp dd ueq st
	jmp Ll3
Ll22:
	saa 1
	sta i Lp6
	jmp Ll2
Ll3:
	saa 2
	sta i Lp6
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp da gre sl
	jmp Ll23
	skp da ueq sl
	skp dd mlst st
	jmp Ll5
Ll23:
	saa 1
	sta i Lp6
	jmp Ll4
Ll5:
	saa 2
	sta i Lp6
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp dl gre sa
	jmp Ll24
	skp da ueq sl
	skp dt mlst sd
	jmp Ll7
Ll24:
	saa 1
	sta i Lp6
	jmp Ll6
Ll7:
	saa 2
	sta i Lp6
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp da gre sl
	jmp Ll25
	skp da ueq sl
	skp dt mgre sd
	jmp Ll9
Ll25:
	saa 1
	sta i Lp6
	jmp Ll8
Ll9:
	saa 2
	sta i Lp6
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word 1
	.word 34464
Lp2:	.word Lv1
Lp3:	.word 0
	.word 5
Lp4:	.word Lv2
Lp6:	.word Lv3
Lp8:	.word Lt0
Lp9:	.word _5UTI4
Lp10:	.word _5ERET
Lp13:	.word Lt1
Lp16:	.word Lt2
Lp19:	.word Lt3
Lk0:
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp dl gre sa
	jmp Ll26
	skp da ueq sl
	skp dd mgre st
	jmp Ll11
Ll26:
	saa 1
	sta i Lp6
	jmp Ll10
Ll11:
	saa 2
	sta i Lp6
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldd i Lp2
	skp da ueq
	skp dd eql
	jmp Ll13
	saa 1
	sta i Lp6
	jmp Ll12
Ll13:
	saa 2
	sta i Lp6
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldd i Lp2
	skp gre sa
	jmp Ll27
	skp da ueq
	skp mlst sd
	jmp Ll15
Ll27:
	saa 1
	sta i Lp6
	jmp Ll14
Ll15:
	saa 2
	sta i Lp6
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldd i Lp2
	jan Ll28
	skp da ueq
	skp dd mlst
	jmp Ll17
Ll28:
	saa 1
	sta i Lp6
	jmp Ll16
Ll17:
	saa 2
	sta i Lp6
Ll16:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	lda i Lp6
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp10
	ldd Lp37
	copy sd dt
	copy sa dl
	ldd i Lp2
	skp dl gre sa
	jmp Ll29
	skp da ueq sl
	skp dd mgre st
	jmp Ll19
Ll29:
	saa 1
	sta i Lp6
	jmp Ll18
Ll19:
	saa 2
	sta i Lp6
Ll18:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp41
	.word 0154760
	std ,x 10
	jmp Lk1
Lp22:	.word Lt4
Lp27:	.word Lt5
Lp30:	.word Lt6
Lp33:	.word Lt7
Lp36:	.word Lt8
Lp37:	.word 1
	.word 4464
Lp40:	.word Lt9
Lp41:	.word Lv3
Lk1:
	jpl i Lp42
	jpl i Lp43
	sat 5
	copy dl
	ldd i Lp44
	skp da ueq sl
	skp dd eql st
	jmp Ll21
	saa 1
	sta i Lp41
	jmp Ll20
Ll21:
	saa 2
	sta i Lp41
Ll20:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp47
	stf ,x 7
	lda i Lp41
	.word 0154760
	std ,x 10
	jpl i Lp42
	jpl i Lp43
	jpl i Lp48
Lp42:	.word _5UTI4
Lp43:	.word _5ERET
Lp44:	.word Lv2
Lp47:	.word Lt10
Lp48:	.word _5QUIT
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
