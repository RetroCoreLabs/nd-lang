# module MA2: ND-100 code for nd100-as, written by plancc
	.text
	.globl _GV
_GV:
Lv0:			# GV
	.word 0x0007
	.globl _GW
_GW:
Lv1:			# GW
	.space 1
	.globl _GARR
_GARR:
Lv2:			# GARR
	.space 5
	.globl _GBS
_GBS:
Lv3:			# GBS
	.word 0x6162
	.word 0x6364
	.word 0x6566
Lv4:			# PRIV
	.word 0x0003
	.globl _ADDONE
_ADDONE:
Lr0:			# ADDONE
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	aaa 1
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
	.globl _SETIT
_SETIT:
Lr1:			# SETIT
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 1
	lda i Lp3
	add i Lp4
	sta ,b -122
	jpl i Lp5
Lp2:	.word _5ENTR
Lp3:	.word Lv0
Lp4:	.word Lv4
Lp5:	.word _5LEAV
	.globl _TOTAL
_TOTAL:
Lr2:			# TOTAL
Ll2:
	copy ad1 sl dx
	jpl i Lp6
	.word 1
	sax 0
	lda ,x i Lp7
	sax 1
	add ,x i Lp7
	sax 2
	add ,x i Lp7
	sax 3
	add ,x i Lp7
	sax 4
	add ,x i Lp7
	jpl i Lp8
Lp6:	.word _5ENTR
Lp7:	.word Lv2
Lp8:	.word _5LEAV
