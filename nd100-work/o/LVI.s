# module LVI: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# RES
	.space 1
Lr0:			# MANY
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 63
	copy sb da
	aaa -89
	sta ,b -103
	aaa 1
	sta ,b -93
	aaa 1
	sta ,b -95
	aaa 1
	sta ,b -111
	aaa 1
	sta ,b -97
	aaa 1
	sta ,b -115
	aaa 1
	sta ,b -90
	aaa 1
	sta ,b -106
	aaa 1
	sta ,b -116
	aaa 1
	sta ,b -94
	aaa 1
	sta ,b -112
	aaa 1
	sta ,b -105
	aaa 1
	sta ,b -100
	aaa 1
	sta ,b -107
	aaa 1
	sta ,b -91
	aaa 1
	sta ,b -119
	aaa 1
	sta ,b -98
	aaa 1
	sta ,b -92
	aaa 1
	sta ,b -99
	aaa 1
	sta ,b -96
	aaa 1
	sta ,b -118
	aaa 1
	sta ,b -113
	aaa 1
	sta ,b -110
	aaa 1
	sta ,b -114
	aaa 1
	sta ,b -117
	aaa 1
	sta ,b -108
	aaa 1
	sta ,b -101
	aaa 1
	sta ,b -109
	aaa 1
	sta ,b -104
	aaa 1
	sta ,b -102
	lda ,b -122
	sax 0
	sta ,x i ,b -119
	lda ,b -122
	sax 0
	sta ,x i ,b -118
	lda ,b -122
	sax 0
	sta ,x i ,b -117
	lda ,b -122
	sax 0
	sta ,x i ,b -116
	lda ,b -122
	sax 0
	sta ,x i ,b -115
	lda ,b -122
	sax 0
	sta ,x i ,b -114
	lda ,b -122
	sax 0
	sta ,x i ,b -113
	lda ,b -122
	sax 0
	sta ,x i ,b -112
	lda ,b -122
	sax 0
	sta ,x i ,b -111
	lda ,b -122
	sax 0
	sta ,x i ,b -110
	lda ,b -122
	sax 0
	sta ,x i ,b -109
	lda ,b -122
	sax 0
	sta ,x i ,b -108
	lda ,b -122
	sax 0
	sta ,x i ,b -107
	lda ,b -122
	sax 0
	sta ,x i ,b -106
	lda ,b -122
	sax 0
	sta ,x i ,b -105
	lda ,b -122
	sax 0
	sta ,x i ,b -104
	lda ,b -122
	sax 0
	sta ,x i ,b -103
	lda ,b -122
	sax 0
	sta ,x i ,b -102
	lda ,b -122
	sax 0
	sta ,x i ,b -101
	lda ,b -122
	sax 0
	sta ,x i ,b -100
	lda ,b -122
	jmp Lk0
Lp0:	.word _5ENTR
Lk0:
	sax 0
	sta ,x i ,b -99
	lda ,b -122
	sax 0
	sta ,x i ,b -98
	lda ,b -122
	sax 0
	sta ,x i ,b -97
	lda ,b -122
	sax 0
	sta ,x i ,b -96
	lda ,b -122
	sax 0
	sta ,x i ,b -95
	lda ,b -122
	sax 0
	sta ,x i ,b -94
	lda ,b -122
	sax 0
	sta ,x i ,b -93
	lda ,b -122
	sax 0
	sta ,x i ,b -92
	lda ,b -122
	sax 0
	sta ,x i ,b -91
	lda ,b -122
	sax 0
	sta ,x i ,b -90
	stz ,b -120
	sax 0
	lda ,x i ,b -119
	add ,b -120
	sta ,b -120
	sax 0
	add ,x i ,b -118
	sta ,b -120
	sax 0
	add ,x i ,b -117
	sta ,b -120
	sax 0
	add ,x i ,b -116
	sta ,b -120
	sax 0
	add ,x i ,b -115
	sta ,b -120
	sax 0
	add ,x i ,b -114
	sta ,b -120
	sax 0
	add ,x i ,b -113
	sta ,b -120
	sax 0
	add ,x i ,b -112
	sta ,b -120
	sax 0
	add ,x i ,b -111
	sta ,b -120
	sax 0
	add ,x i ,b -110
	sta ,b -120
	sax 0
	add ,x i ,b -109
	sta ,b -120
	sax 0
	add ,x i ,b -108
	sta ,b -120
	sax 0
	add ,x i ,b -107
	sta ,b -120
	sax 0
	add ,x i ,b -106
	sta ,b -120
	sax 0
	add ,x i ,b -105
	sta ,b -120
	sax 0
	add ,x i ,b -104
	sta ,b -120
	sax 0
	add ,x i ,b -103
	sta ,b -120
	sax 0
	add ,x i ,b -102
	sta ,b -120
	sax 0
	add ,x i ,b -101
	sta ,b -120
	sax 0
	add ,x i ,b -100
	sta ,b -120
	sax 0
	add ,x i ,b -99
	sta ,b -120
	sax 0
	add ,x i ,b -98
	sta ,b -120
	sax 0
	add ,x i ,b -97
	sta ,b -120
	sax 0
	add ,x i ,b -96
	sta ,b -120
	sax 0
	add ,x i ,b -95
	sta ,b -120
	sax 0
	add ,x i ,b -94
	sta ,b -120
	sax 0
	add ,x i ,b -93
	sta ,b -120
	sax 0
	add ,x i ,b -92
	sta ,b -120
	sax 0
	add ,x i ,b -91
	sta ,b -120
	sax 0
	add ,x i ,b -90
	sta ,b -120
	jpl i Lp1
Lp1:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp2
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp3
	jpl i Lp4
	sta i Lp5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp4
	jpl i Lp8
Lp2:	.word _5INIT
Lp3:	.word Lr0
Lp4:	.word _5ERET
Lp5:	.word Lv1
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5QUIT
Lt0:
	.word 0x4937
