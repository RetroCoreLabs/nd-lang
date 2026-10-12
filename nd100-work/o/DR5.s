# module DR5: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# X
	.space 1
Lv2:			# Y
	.space 1
Lv3:			# R1
	.space 3
Lv4:			# R2
	.space 3
Lv5:			# RP
	.space 1
Lr0:			# PR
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
	.word 0x4936
Lr1:			# VIAP
Ll3:
	copy ad1 sl dx
	jpl i Lp5
	.word 5
	ldx ,b -122
	lda ,x 1
	sta ,b -119
	lda i ,b -122
	sta ,b -118
	lda i ,b -122
	sta ,b -119
	lda i ,b -122
	sta ,b -118
	lda i ,b -122
	add ,x 1
	sta ,b -119
	stz i ,b -122
	stz ,x 1
	lda i ,b -122
	jaf Ll2
	saa 1
	sta ,b -118
Ll2:
Ll1:
	lda ,b -121
	sta i ,b -122
	lda i ,b -122
	add ,b -121
	sta ,b -119
	lda i ,b -122
	add ,b -121
	sta ,b -118
	lda ,b -121
	sub i ,b -122
	sta ,b -118
	add ,b -119
	jpl i Lp7
Lp5:	.word _5ENTR
Lp7:	.word _5LEAV
Lr2:			# INR
Ll4:
	copy ad1 sl dx
	jpl i Lp8
	.word 1
	sta ,b -122
	lda i ,b -122
	ldx ,b -122
	add ,x 1
	jpl i Lp9
Lp8:	.word _5ENTR
Lp9:	.word _5LEAV
Lr3:			# INZ
Ll5:
	copy ad1 sl dx
	jpl i Lp10
	.word 1
	sta ,b -122
	lda i ,b -122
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
	saa 3
	sta i Lp13
	saa 4
	ldx Lp14
	sta ,x 0
	saa 5
	sta ,x 1
	saa 6
	sta ,x 2
	lda ,x 0
	add i Lp13
	sta i Lp15
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	lda i Lp13
	ldx Lp14
	sub ,x 0
	sta i Lp15
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	ldx Lp14
	lda ,x 0
	mpy i Lp13
	sta i Lp15
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	lda i Lp13
	.word 0154760
	ldx Lp14
	ldt ,x 0
	rdiv st
	sta i Lp15
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	lda i Lp13
	ldx Lp14
	ldt ,x 0
	skp da lst st
	jmp Ll7
	saa 1
	sta i Lp15
Ll7:
Ll6:
	lda i Lp15
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	ldx Lp14
	lda ,x 0
	add i Lp13
	sta i Lp15
	lda ,x 0
	sub i Lp13
	sta i Lp15
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	ldx Lp14
	lda ,x 0
	ldt i Lp13
	skp dt lst sa
	jmp Ll9
	saa 2
	sta i Lp15
Ll9:
Ll8:
	lda i Lp15
	ldx ,b -126
	sta ,x 6
	jpl i Lp22
	jpl i Lp23
	ldx Lp14
	lda ,x 0
	skp lst sa
	jmp Ll11
	saa 1
	sta ,x 1
Ll11:
Ll10:
	lda ,x 2
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp22
	jpl i Lp23
	ldx Lp14
	lda ,x 0
	ldx Lp21
	sta ,x 0
	sta i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp22
	jpl i Lp23
	lda i Lp13
	aaa 1
	ldx Lp14
	mpy ,x 1
	sta i Lp15
	ldx ,b -126
	sta ,x 6
	jpl i Lp22
	jpl i Lp23
	ldx Lp14
	lda ,x 1
	mpy ,x 2
	add ,x 0
	sta i Lp15
	ldx ,b -126
	sta ,x 6
	jpl i Lp22
	jpl i Lp23
	ldx Lp14
	lda ,x 0
	jmp Lk4
Lp12:	.word _5INIT
Lp13:	.word Lv1
Lp14:	.word Lv3
Lp15:	.word Lv2
Lp16:	.word Lr0
Lp17:	.word _5ERET
Lp21:	.word Lv4
Lk4:
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	ldx Lp14
	lda ,x 2
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp25
	jpl i Lp17
	lda Lp14
	sta i Lp26
	copy sa dx
	lda ,x 0
	sta i Lp13
	lda ,x 1
	sta i Lp15
	add i Lp13
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	lda i Lp13
	ldx i Lp26
	sta ,x 0
	lda ,x 0
	aaa 1
	sta ,x 0
	lda ,x 1
	add i Lp13
	sta i Lp15
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	lda i Lp26
	ldx ,b -126
	sta ,x 6
	saa 9
	sta ,x 7
	jpl i Lp27
	jpl i Lp17
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	lda Lp14
	jpl i Lp28
	jpl i Lp17
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	lda Lp14
	jpl i Lp29
	jpl i Lp17
	ldx ,b -126
	sta ,x 6
	jpl i Lp16
	jpl i Lp17
	jpl i Lp30
Lp22:	.word Lr0
Lp23:	.word _5ERET
Lp24:	.word Lt1
Lp25:	.word _5UTI4
Lp26:	.word Lv5
Lp27:	.word Lr1
Lp28:	.word Lr2
Lp29:	.word Lr3
Lp30:	.word _5QUIT
Lt1:
	.word 0x4936
