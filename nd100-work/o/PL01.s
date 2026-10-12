# module PL01: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
	.space 1
Lv4:			# D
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
	saa 7
	sta i Lp1
	lda Lp2
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp5
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp7
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp8
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp9
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp10
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp11
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp12
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp13
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp14
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp15
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp16
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp17
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp18
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp19
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp20
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp21
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp22
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp23
	sta i Lp6
	sub i Lp1
	sta i Lp3
	add i Lp1
	sta i Lp4
	add Lp24
	sta i Lp6
	sub i Lp1
	sta i Lp3
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 300
Lp3:	.word Lv2
Lp4:	.word Lv3
Lp5:	.word 300
Lp6:	.word Lv4
Lp7:	.word 301
Lp8:	.word 302
Lp9:	.word 303
Lp10:	.word 304
Lp11:	.word 305
Lp12:	.word 306
Lp13:	.word 307
Lp14:	.word 308
Lp15:	.word 309
Lp16:	.word 310
Lp17:	.word 311
Lp18:	.word 312
Lp19:	.word 313
Lp20:	.word 314
Lp21:	.word 315
Lp22:	.word 316
Lp23:	.word 317
Lp24:	.word 318
Lk0:
	add i Lp1
	sta i Lp4
	add Lp25
	sta i Lp6
	sub i Lp1
	sta i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp3
	.word 0154760
	std ,x 10
	jpl i Lp27
	jpl i Lp28
	jpl i Lp29
Lp25:	.word 319
Lp26:	.word Lt0
Lp27:	.word _5UTI4
Lp28:	.word _5ERET
Lp29:	.word _5QUIT
Lt0:
	.word 0x4938
