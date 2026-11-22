# module LINES: ND-100 code for nd100-as, written by planc
	.text
	.globl _5ENTR
	.globl _5LEAV
	.globl _5UTBY
	.globl _5ERET
	.globl _5UTI4
	.globl _MAIN
	.globl _5INIT
	.globl _5QUIT
	.stabs "LINES.PLNC",100,0,0,Lgso
Lgso:
	.file "LINES.PLNC"
Lv0:			# STACK
	.stabs "STACK:word(0:300)",0x26,0,0,Lv0
	.space 301
Lv1:			# N
	.stabs "N:word",0x26,0,0,Lv1
	.space 1
Lv2:			# TOTAL
	.stabs "TOTAL:word",0x26,0,0,Lv2
	.space 1
Lr0:			# TWICE
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 1
	sta ,b -122
	.stabn 68,0,6,Lg0
Lg0:
	sha 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
	.stabs "TWICE",0x24,0,0,Lr0
Lr1:			# SHOW
Ll3:
	copy ad1 sl dx
	jpl i Lp2
	.word 1
	sta ,b -122
	.stabn 68,0,10,Lg1
Lg1:
	sat 10
	skp dt lst sa
	jmp Ll2
	.stabn 68,0,11,Lg2
Lg2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	saa 3
	swap cld sa dd
	ldt Lp5
	stf ,x 10
	jpl i Lp6
	jpl i Lp7
	.stabn 68,0,12,Lg3
Lg3:
Ll2:
Ll1:
	.stabn 68,0,13,Lg4
Lg4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda ,b -122
	.word 0154760
	std ,x 10
	jpl i Lp9
	jpl i Lp7
	jpl i Lp10
Lp2:	.word _5ENTR
Lp4:	.word Lt0
Lp5:	.word Lt1
Lp6:	.word _5UTBY
Lp7:	.word _5ERET
Lp8:	.word Lt2
Lp9:	.word _5UTI4
Lp10:	.word _5LEAV
	.stabs "SHOW",0x24,0,0,Lr1
Lt0:
	.word 0x4100
Lt1:
	.word 0x2062
	.word 0x6967
Lt2:
	.word 0x4936
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	.stabn 68,0,17,Lg5
Lg5:
	sax 0
	jpl i Lp11
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	.stabn 68,0,18,Lg6
Lg6:
	stz i Lp12
	.stabn 68,0,20,Lg7
Lg7:
	saa 1
	sta i Lp13
Ll6:
	.stabn 68,0,21,Lg8
Lg8:
	lda i Lp13
	jpl i Lp14
	jpl i Lp15
	add i Lp12
	sta i Lp12
	.stabn 68,0,20,Lg9
Lg9:
	ldx i Lp13
	copy ad1 sx da
	sta i Lp13
	sat 5
	skp dx eql st
	jmp Ll6
	.stabn 68,0,22,Lg10
Lg10:
Ll7:
Ll4:
Ll5:
	.stabn 68,0,23,Lg11
Lg11:
	lda i Lp12
	jpl i Lp16
	jpl i Lp15
	jpl i Lp17
Lp11:	.word _5INIT
Lp12:	.word Lv2
Lp13:	.word Lv1
Lp14:	.word Lr0
Lp15:	.word _5ERET
Lp16:	.word Lr1
Lp17:	.word _5QUIT
	.stabs "MAIN",0x24,0,0,_MAIN
