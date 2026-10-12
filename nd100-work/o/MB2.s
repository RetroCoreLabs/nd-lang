# module MB2: ND-100 code for nd100-as, written by plancc
	.text
	.globl _LONGERN
_LONGERN:
Lv1:			# LONGERNAME
	.word 0x000b
	.globl _TAB
	.stabs "_TAB",0xa4,0,0,-2
_TAB:
Lv2:			# TAB
	.space 5
	.globl _FLAG
_FLAG:
Lv3:			# FLAG
	.word 0x0001
	.globl _USEARR
_USEARR:
Lr1:			# USEARR
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	ldx ,b -121
	lda ,x i ,b -122
	ldx ,b -120
	add ,x i ,b -122
	jpl i Lp1
Lp0:	.word _5ENTR
Lp1:	.word _5LEAV
	.globl _BUMP
_BUMP:
Lr2:			# BUMP
Ll1:
	copy ad1 sl dx
	jpl i Lp2
	.word 0
	lda i Lp3
	ldx ,b -126
	sta ,x 6
	jpl i Lp4
	jpl i Lp5
	sta i Lp3
	lda i Lp6
	aaa 1
	sta i Lp6
	lda i Lp7
	bset bcm 0 da
	sta i Lp7
	jpl i Lp8
Lp2:	.word _5ENTR
Lp3:	.word _SHARED
Lp4:	.word _DBL
Lp5:	.word _5ERET
Lp6:	.word Lv1
Lp7:	.word Lv3
Lp8:	.word _5LEAV
