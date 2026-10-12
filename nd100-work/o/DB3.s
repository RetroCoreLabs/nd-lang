# module DB3: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
	.space 1
Lv4:			# P
	.space 1
Lv5:			# Q
	.space 1
Lv6:			# R
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 1
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 3
	sta i Lp1
	saa 5
	sta i Lp2
	copy sa dt
	lda i Lp1
	skp da lst st
	jmp Ll18
	saa 1
	jmp Ll19
Ll18:
	saa 0
Ll19:
	sta ,b -122
	copy st da
	sat 9
	skp da lst st
	jmp Ll20
	saa 1
	jmp Ll21
Ll20:
	saa 0
Ll21:
	and ,b -122
	sta i Lp7
	jaz Ll1
	saa 1
	sta i Lp9
	jmp Ll0
Ll1:
	saa 2
	sta i Lp9
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp1
	ldt i Lp2
	skp dt lst sa
	jmp Ll22
	saa 1
	jmp Ll23
Ll22:
	saa 0
Ll23:
	sta ,b -122
	copy st da
	sat 5
	skp da eql st
	jmp Ll24
	saa 1
	jmp Ll25
Ll24:
	saa 0
Ll25:
	ora ,b -122
	sta i Lp18
	jaz Ll3
	saa 3
	sta i Lp9
	jmp Ll2
Ll3:
	saa 4
	sta i Lp9
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp1
	ldt i Lp2
	skp da lst st
	jmp Ll26
	saa 1
	jmp Ll27
Ll26:
	saa 0
Ll27:
	bset bcm 0 da
	sta i Lp24
	jaz Ll5
	saa 5
	sta i Lp9
	jmp Ll4
Ll5:
	saa 6
	sta i Lp9
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp1
	ldt i Lp2
	skp da lst st
	jmp Ll28
	saa 1
	jmp Ll29
Ll28:
	saa 0
Ll29:
	and i Lp7
	sta i Lp24
	jaz Ll7
	saa 7
	sta i Lp9
	jmp Ll6
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word Lv2
Lp7:	.word Lv4
Lp9:	.word Lv3
Lp11:	.word Lt0
Lp12:	.word _5UTI4
Lp13:	.word _5ERET
Lp18:	.word Lv5
Lp21:	.word Lt1
Lp24:	.word Lv6
Lp27:	.word Lt2
Lk0:
Ll7:
	saa 8
	sta i Lp9
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp32
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp18
	bset bcm 0 da
	and i Lp7
	sta i Lp24
	jaz Ll9
	saa 9
	sta i Lp9
	jmp Ll8
Ll9:
	saa 10
	sta i Lp9
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp7
	jaz Ll11
	lda i Lp18
	jaf Ll11
	saa 11
	sta i Lp9
	jmp Ll10
Ll11:
	saa 12
	sta i Lp9
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp7
	jaz Ll31
	lda i Lp18
	jaf Ll30
Ll31:
	lda i Lp24
	jaz Ll13
Ll30:
	saa 13
	sta i Lp9
	jmp Ll12
Ll13:
	saa 14
	sta i Lp9
Ll12:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp45
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	lda i Lp7
	jaz Ll32
	lda i Lp18
	jaf Ll15
Ll32:
	saa 15
	sta i Lp9
	jmp Ll14
Ll15:
	saa 16
	sta i Lp9
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	lda i Lp9
	.word 0154760
	std ,x 10
	jpl i Lp12
	jpl i Lp13
	stz i Lp9
Ll16:
	lda i Lp7
	jaz Ll17
	lda i Lp9
	aaa 1
	sta i Lp9
	sat 3
	skp da lst st
	jmp Ll33
	saa 1
	jmp Ll34
Ll33:
	saa 0
Ll34:
	sta i Lp7
	jmp Ll16
Ll17:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp54
	stf ,x 7
	jmp Lk1
Lp32:	.word Lt3
Lp37:	.word Lt4
Lp40:	.word Lt5
Lp45:	.word Lt6
Lp49:	.word Lt7
Lp53:	.word Lv4
Lp54:	.word Lt8
Lk1:
	lda i Lp55
	.word 0154760
	std ,x 10
	jpl i Lp56
	jpl i Lp57
	jpl i Lp58
Lp55:	.word Lv3
Lp56:	.word _5UTI4
Lp57:	.word _5ERET
Lp58:	.word _5QUIT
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
