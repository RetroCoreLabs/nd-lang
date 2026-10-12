# module LA1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# DIGITS
	.word 0x3031
	.word 0x3233
	.word 0x3435
	.word 0x3637
	.word 0x3839
Lv2:			# LINEB
	.space 10
Lr0:			# PUTNUM
Ll10:
	copy ad1 sl dx
	jpl i Lp0
	.word 11
	copy sb da
	aaa -113
	sta ,b -116
	lda ,b -121
	sta ,b -119
	jap Ll1
	stz ,b -119
Ll1:
Ll0:
	stz ,b -118
	lda ,b -119
	jaf Ll3
	sax 0
	ldt Lp3
	lbyt
	ldx ,b -122
	ldt Lp4
	sbyt
	saa 1
	jpl i Lp5
Ll3:
Ll2:
Ll4:
	lda ,b -119
	skp lst sa
	jmp Ll5
	.word 0154760
	sat 10
	rdiv st
	copy sd da
	copy sa dx
	ldt Lp3
	lbyt
	ldx ,b -118
	ldt ,b -116
	sbyt
	copy ad1 sx da
	sta ,b -118
	lda ,b -119
	.word 0154760
	sat 10
	rdiv st
	sta ,b -119
	jmp Ll4
Ll5:
	saa 1
	sta ,b -117
	ldt ,b -118
	skp dt gre sa
	jmp Ll9
Ll8:
	lda ,b -118
	sub ,b -117
	sta ,b -115
	lda ,b -122
	add ,b -117
	aaa -1
	sta ,b -114
	ldx ,b -115
	ldt ,b -116
	lbyt
	ldx ,b -114
	ldt Lp4
	sbyt
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -118
	skp dx eql st
	jmp Ll8
Ll9:
Ll6:
Ll7:
	lda ,b -118
	jpl i Lp5
Lp0:	.word _5ENTR
Lp3:	.word Lv1
Lp4:	.word Lv2
Lp5:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp8
	.word 5
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz ,b -121
	stz ,b -122
Ll13:
	saa 32
	ldx ,b -122
	ldt Lp9
	sbyt
	copy ad1 sx da
	sta ,b -122
	sat 19
	skp dx eql st
	jmp Ll13
Ll14:
Ll11:
Ll12:
	ldx ,b -126
	stz ,x 6
	lda Lp10
	sta ,x 7
	jpl i Lp11
	jpl i Lp12
	sta ,b -121
	saa 5
	ldx ,b -126
	sta ,x 6
	saa 7
	sta ,x 7
	jpl i Lp11
	jpl i Lp12
	sta ,b -121
	saa 9
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	jpl i Lp11
	jpl i Lp12
	sta ,b -121
	stz ,b -122
Ll17:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda ,b -122
	copy sa dd
	lda ,b -122
	ldt Lp9
	stf ,b -120
	ldf ,b -120
	stf ,x 10
	jpl i Lp14
	jpl i Lp12
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	sat 19
	skp dx eql st
	jmp Ll17
Ll18:
Ll15:
Ll16:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda ,b -121
	.word 0154760
	std ,x 10
	jpl i Lp16
	jpl i Lp12
	jpl i Lp17
Lp8:	.word _5INIT
Lp9:	.word Lv2
Lp10:	.word 1234
Lp11:	.word Lr0
Lp12:	.word _5ERET
Lp13:	.word Lt0
Lp14:	.word _5UTBY
Lp15:	.word Lt1
Lp16:	.word _5UTI4
Lp17:	.word _5QUIT
Lt0:
	.word 0x4131
Lt1:
	.word 0x4937
