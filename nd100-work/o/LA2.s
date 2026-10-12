# module LA2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lr0:			# AT
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 5
	ldx ,b -119
	ldt ,b -122
	lbyt
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
Lr1:			# HIGH
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 4
	lda ,b -120
	jpl i Lp3
Lp2:	.word _5ENTR
Lp3:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp4
	.word 8
	.word Lv0
	.word 301
	.word 0
	.word 0
	copy sb da
	aaa -118
	sta ,b -122
	aaa 2
	sta ,b -121
	saa 2
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -122
	stf ,x 9
	ldd Lp6
	jpl i Lp7
	jpl i Lp8
	saa 2
	swap cld sa dd
	ldt Lp9
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -121
	stf ,x 9
	ldd Lp10
	jpl i Lp7
	jpl i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 2
	swap cld sa dd
	ldt ,b -122
	ldx ,b -126
	stf ,x 6
	saa 1
	sta ,x 9
	jpl i Lp12
	jpl i Lp19
	sta ,b -119
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -119
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 2
	swap cld sa dd
	ldt ,b -121
	ldx ,b -126
	stf ,x 6
	saa 2
	sta ,x 9
	jpl i Lp12
	jpl i Lp19
	sta ,b -119
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -119
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 2
	swap cld sa dd
	ldt ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp16
	jpl i Lp19
	sta ,b -119
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -119
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp18
	jpl i Lp19
	saa 3
	sta ,b -120
	sax 0
	ldt ,b -122
	jmp Lk2
Lp4:	.word _5INIT
Lp5:	.word Lt0
Lp6:	.word 1
	.word 1
Lp7:	.word _5MOVE
Lp8:	.word _5ERET
Lp9:	.word Lt1
Lp10:	.word 1
	.word 1
Lp11:	.word Lt2
Lp12:	.word Lr0
Lp13:	.word _5UTI4
Lp14:	.word Lt3
Lp15:	.word Lt4
Lp16:	.word Lr1
Lk2:
	lbyt
	sax 1
	ldt ,b -121
	sta ,b -119
	lbyt
	add ,b -119
	add ,b -120
	sta ,b -120
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda ,b -120
	.word 0154760
	std ,x 10
	jpl i Lp13
	jpl i Lp8
	jpl i Lp20
Lp17:	.word Lt5
Lp18:	.word _5UTI4
Lp19:	.word _5ERET
Lp20:	.word _5QUIT
Lt0:
	.word 0x6162
	.word 0x6300
Lt1:
	.word 0x7879
	.word 0x7a00
Lt2:
	.word 0x4937
Lt3:
	.word 0x4937
Lt4:
	.word 0x4937
Lt5:
	.word 0x4937
