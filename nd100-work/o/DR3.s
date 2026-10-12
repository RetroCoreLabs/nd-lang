# module DR3: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# R1
	.space 3
Lv3:			# R2
	.space 3
Lv4:			# RP
	.space 1
Lr0:			# SUMA
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda i ,b -122
	ldx ,b -122
	add ,x 2
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# SETA
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 2
	lda ,b -121
	sta i ,b -122
	lda ,b -121
	aaa 1
	ldx ,b -122
	sta ,x 2
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
Lr2:			# VIAP
Ll2:
	copy ad1 sl dx
	jpl i Lp4
	.word 2
	ldx ,b -122
	lda ,x 1
	jpl i Lp5
Lp4:	.word _5ENTR
Lp5:	.word _5LEAV
Lr3:			# LREC
Ll3:
	copy ad1 sl dx
	jpl i Lp6
	.word 7
	lda ,b -122
	sta ,b -119
	ldx ,b -121
	lda ,x 2
	sta ,b -118
	lda ,b -119
	add ,b -118
	sta ,b -116
	jpl i Lp7
Lp6:	.word _5ENTR
Lp7:	.word _5LEAV
Lr4:			# MK
Ll4:
	copy ad1 sl dx
	jpl i Lp8
	.word 5
	lda ,b -122
	sta ,b -120
	lda ,b -122
	radd sa da
	sta ,b -119
	stz ,b -118
	copy sb da
	aaa -120
	jpl i Lp9
Lp8:	.word _5ENTR
Lp9:	.word _5LEAV
Lr5:			# INR
Ll5:
	copy ad1 sl dx
	jpl i Lp10
	.word 1
	sta ,b -122
	copy sa dx
	lda ,x 1
	jpl i Lp11
Lp10:	.word _5ENTR
Lp11:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp12
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 4
	ldx Lp13
	sta ,x 0
	saa 5
	sta ,x 1
	saa 6
	sta ,x 2
	lda Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda Lp19
	ldx ,b -126
	sta ,x 6
	saa 20
	sta ,x 7
	jpl i Lp20
	jpl i Lp15
	ldx Lp19
	lda ,x 2
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda Lp13
	sta i Lp22
	ldx ,b -126
	sta ,x 6
	jpl i Lp23
	jpl i Lp15
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp30
	jpl i Lp31
	lda Lp19
	ldx ,b -126
	sta ,x 6
	jpl i Lp23
	jpl i Lp31
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp30
	jpl i Lp31
	saa 3
	ldx ,b -126
	sta ,x 6
	lda Lp13
	sta ,x 7
	jpl i Lp26
	jpl i Lp31
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp30
	jpl i Lp31
	saa 7
	ldx ,b -126
	sta ,x 6
	jpl i Lp28
	jpl i Lp31
	copy sa dx
	ldf ,x 0
	stf i Lp19
	ldx Lp19
	lda ,x 1
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk6
Lp12:	.word _5INIT
Lp13:	.word Lv2
Lp14:	.word Lr0
Lp15:	.word _5ERET
Lp16:	.word Lv1
Lp17:	.word Lt0
Lp18:	.word _5UTI4
Lp19:	.word Lv3
Lp20:	.word Lr1
Lp21:	.word Lt1
Lp22:	.word Lv4
Lp23:	.word Lr2
Lp24:	.word Lt2
Lp25:	.word Lt3
Lp26:	.word Lr3
Lp27:	.word Lt4
Lp28:	.word Lr4
Lk6:
	saa 1
	swap cld sa dd
	ldt Lp29
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda Lp13
	jpl i Lp32
	jpl i Lp15
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp33
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	lda i Lp22
	ldx ,b -126
	sta ,x 6
	jpl i Lp14
	jpl i Lp15
	sta i Lp16
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp16
	.word 0154760
	std ,x 10
	jpl i Lp18
	jpl i Lp15
	jpl i Lp36
Lp29:	.word Lt5
Lp30:	.word _5UTI4
Lp31:	.word _5ERET
Lp32:	.word Lr5
Lp33:	.word Lt6
Lp35:	.word Lt7
Lp36:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
Lt3:
	.word 0x4936
Lt4:
	.word 0x4936
Lt5:
	.word 0x4936
Lt6:
	.word 0x4936
Lt7:
	.word 0x4936
