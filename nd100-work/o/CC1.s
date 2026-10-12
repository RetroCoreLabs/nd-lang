# module CC1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# BA
	.word 0x4142
	.word 0x4344
	.word 0x4546
Lv2:			# BB
	.word 0x4158
	.word 0x4344
	.word 0x4546
Lv3:			# BC
	.word 0x5158
	.word 0x4344
	.word 0x4546
Lv4:			# R
	.space 1
Lv5:			# SAME
	.space 1
Lr0:			# FIRST
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	sax 0
	ldt ,b -122
	lbyt
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# SECOND
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 4
	sax 1
	ldt ,b -122
	lbyt
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# SHOW
Ll4:
	copy ad1 sl dx
	jpl i Lp4
	.word 2
	lda ,b -121
	jaz Ll3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda ,b -122
	.word 0154760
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
	ldt Lp10
	stf ,x 7
	saa 0
	sub ,b -122
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
Ll2:
	jpl i Lp11
Lp4:	.word _5ENTR
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5ERET
Lp10:	.word Lt1
Lp11:	.word _5LEAV
Lt0:
	.word 0x4934
Lt1:
	.word 0x4934
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp12
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 5
	swap cld sa dd
	ldt Lp13
	ldx ,b -126
	stf ,x 6
	jpl i Lp14
	jpl i Lp15
	sta ,b -122
	saa 5
	swap cld sa dd
	ldt Lp16
	ldx ,b -126
	stf ,x 6
	jpl i Lp14
	jpl i Lp15
	copy sa dt
	lda ,b -122
	skp da eql st
	jmp Ll6
	saa 1
	sta i Lp18
	jmp Ll5
Ll6:
	saa 2
	sta i Lp18
Ll5:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp20
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp15
	saa 5
	swap cld sa dd
	ldt Lp13
	ldx ,b -126
	stf ,x 6
	jpl i Lp22
	jpl i Lp15
	sta ,b -122
	saa 5
	swap cld sa dd
	ldt Lp16
	ldx ,b -126
	stf ,x 6
	jpl i Lp22
	jpl i Lp15
	copy sa dt
	lda ,b -122
	skp da eql st
	jmp Ll8
	saa 1
	sta i Lp18
	jmp Ll7
Ll8:
	saa 2
	sta i Lp18
Ll7:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp15
	saa 5
	swap cld sa dd
	ldt Lp13
	ldx ,b -126
	stf ,x 6
	jpl i Lp14
	jpl i Lp15
	sta ,b -122
	saa 5
	swap cld sa dd
	ldt Lp26
	ldx ,b -126
	stf ,x 6
	jpl i Lp14
	jpl i Lp15
	copy sa dt
	lda ,b -122
	skp da ueq st
	jmp Ll10
	saa 3
	sta i Lp18
	jmp Ll9
Ll10:
	saa 4
	sta i Lp18
Ll9:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp15
	saa 5
	swap cld sa dd
	ldt Lp16
	ldx ,b -126
	stf ,x 6
	jpl i Lp14
	jpl i Lp15
	sta ,b -122
	saa 5
	swap cld sa dd
	jmp Lk3
Lp12:	.word _5INIT
Lp13:	.word Lv1
Lp14:	.word Lr0
Lp15:	.word _5ERET
Lp16:	.word Lv2
Lp18:	.word Lv4
Lp20:	.word Lt2
Lp21:	.word _5UTI4
Lp22:	.word Lr1
Lp25:	.word Lt3
Lp26:	.word Lv3
Lp29:	.word Lt4
Lk3:
	ldt Lp26
	ldx ,b -126
	stf ,x 6
	jpl i Lp14
	jpl i Lp15
	copy sa dt
	lda ,b -122
	skp da eql st
	jmp Ll13
	saa 1
	jmp Ll14
Ll13:
	saa 0
Ll14:
	sta i Lp34
	jaz Ll12
	saa 5
	sta i Lp18
	jmp Ll11
Ll12:
	saa 6
	sta i Lp18
Ll11:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp18
	.word 0154760
	std ,x 10
	jpl i Lp21
	jpl i Lp15
	saa 7
	ldx ,b -126
	sta ,x 6
	copy sx da
	aaa 7
	sta ,b -126
	saa 5
	swap cld sa dd
	ldt Lp13
	ldx ,b -126
	stf ,x 6
	jpl i Lp14
	jpl i Lp15
	sta ,b -122
	lda ,b -126
	aaa -7
	sta ,b -126
	aaa 7
	sta ,b -126
	saa 5
	swap cld sa dd
	ldt Lp16
	ldx ,b -126
	stf ,x 6
	jpl i Lp14
	jpl i Lp15
	sta ,b -121
	lda ,b -126
	aaa -7
	sta ,b -126
	lda ,b -122
	ldt ,b -121
	skp da eql st
	jmp Ll15
	saa 1
	jmp Ll16
Ll15:
	saa 0
Ll16:
	ldx ,b -126
	sta ,x 7
	jpl i Lp47
	jpl i Lp15
	saa 8
	ldx ,b -126
	sta ,x 6
	copy sx da
	aaa 7
	sta ,b -126
	saa 5
	swap cld sa dd
	ldt Lp13
	ldx ,b -126
	stf ,x 6
	jpl i Lp22
	jpl i Lp15
	sta ,b -122
	lda ,b -126
	aaa -7
	sta ,b -126
	aaa 7
	sta ,b -126
	saa 5
	swap cld sa dd
	ldt Lp16
	ldx ,b -126
	stf ,x 6
	jpl i Lp22
	jpl i Lp15
	sta ,b -121
	lda ,b -126
	aaa -7
	sta ,b -126
	lda ,b -122
	ldt ,b -121
	skp da eql st
	jmp Ll17
	saa 1
	jmp Ll18
Ll17:
	saa 0
Ll18:
	ldx ,b -126
	sta ,x 7
	jpl i Lp47
	jpl i Lp15
	saa 9
	ldx ,b -126
	sta ,x 6
	lda i Lp18
	sat 6
	skp da eql st
	jmp Ll19
	saa 1
	jmp Ll20
Ll19:
	saa 0
Ll20:
	sta ,x 7
	jmp Lk4
Lp34:	.word Lv5
Lp37:	.word Lt5
Lp41:	.word Lr2
Lk4:
	jpl i Lp41
	jpl i Lp48
	saa 10
	ldx ,b -126
	sta ,x 6
	lda i Lp49
	sat 6
	skp dt lst sa
	jmp Ll21
	saa 1
	jmp Ll22
Ll21:
	saa 0
Ll22:
	sta ,x 7
	jpl i Lp41
	jpl i Lp48
	jpl i Lp52
Lp47:	.word Lr2
Lp48:	.word _5ERET
Lp49:	.word Lv4
Lp52:	.word _5QUIT
Lt2:
	.word 0x4934
Lt3:
	.word 0x4934
Lt4:
	.word 0x4934
Lt5:
	.word 0x4934
