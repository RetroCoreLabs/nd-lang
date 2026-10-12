# module MX2: ND-100 code for nd100-as, written by plancc
	.text
	.globl _LFOUR
	.stabs "_LFOUR",0xa4,0,0,-2
_LFOUR:
Lv0:			# LFOUR
	.space 32
	.globl _BTWO
	.stabs "_BTWO",0xa4,0,0,-8
_BTWO:
Lv1:			# BTWO
	.space 129
	.globl _BTHREE
	.stabs "_BTHREE",0xa4,0,0,-1
_BTHREE:
Lv2:			# BTHREE
	.space 5
	.globl _BFOUR
	.stabs "_BFOUR",0xa4,0,0,-4
_BFOUR:
Lv3:			# BFOUR
	.space 4
	.globl _BONE
_BONE:
Lv4:			# BONE
	.space 3
	.globl _NFOUR
	.stabs "_NFOUR",0xa4,0,0,2
_NFOUR:
Lv5:			# NFOUR
	.space 8
	.globl _BFIVE
_BFIVE:
Lv6:			# BFIVE
	.space 4
	.globl _MARK
_MARK:
Lv7:			# MARK
	.space 2
	.globl _FILL
_FILL:
Lr0:			# FILL
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 0
	ldd Lp1
	sax 2
	std ,x i Lp2
	ldd Lp3
	sax 32
	std ,x i Lp2
	saa 65
	sax 17
	ldt Lp4
	sbyt
	saa 66
	ldx Lp5
	ldt Lp4
	sbyt
	saa 67
	sax 3
	ldt Lp6
	sbyt
	saa 68
	sax 11
	ldt Lp6
	sbyt
	saa 69
	sax 8
	ldt Lp7
	sbyt
	saa 70
	sax 15
	ldt Lp7
	sbyt
	saa 71
	sax 1
	ldt Lp8
	sbyt
	saa 72
	sax 4
	ldt Lp8
	sbyt
	ldd Lp9
	sax -2
	std ,x i Lp10
	ldd Lp11
	sax 4
	std ,x i Lp10
	saa 73
	sax 1
	ldt Lp12
	sbyt
	saa 74
	sax 6
	ldt Lp12
	sbyt
	saa 77
	sax 0
	sta ,x i Lp13
	jpl i Lp14
Lp0:	.word _5ENTR
Lp1:	.word 1
	.word 34464
Lp2:	.word Lv0-2
Lp3:	.word 3
	.word 3392
Lp4:	.word Lv1-8
Lp5:	.word 272
Lp6:	.word Lv2-1
Lp7:	.word Lv3-4
Lp8:	.word Lv4
Lp9:	.word 4
	.word 37856
Lp10:	.word Lv5+2
Lp11:	.word 6
	.word 6784
Lp12:	.word Lv6
Lp13:	.word Lv7
Lp14:	.word _5LEAV
