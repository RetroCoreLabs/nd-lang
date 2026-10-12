# module LVP: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# RES
	.space 1
Lr0:			# MANY
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 131
	copy sb da
	aaa -55
	sta ,b -114
	aaa 1
	sta ,b -91
	aaa 1
	sta ,b -58
	aaa 1
	sta ,b -83
	aaa 1
	sta ,b -74
	aaa 1
	sta ,b -71
	aaa 1
	sta ,b -70
	aaa 1
	sta ,b -88
	aaa 1
	sta ,b -115
	aaa 1
	sta ,b -95
	aaa 1
	sta ,b -66
	aaa 1
	sta ,b -116
	aaa 1
	sta ,b -99
	aaa 1
	sta ,b -82
	aaa 1
	sta ,b -69
	aaa 1
	sta ,b -65
	aaa 1
	sta ,b -119
	aaa 1
	sta ,b -79
	aaa 1
	sta ,b -76
	aaa 1
	sta ,b -118
	aaa 1
	sta ,b -107
	aaa 1
	sta ,b -93
	aaa 1
	sta ,b -73
	aaa 1
	sta ,b -104
	aaa 1
	sta ,b -92
	aaa 1
	sta ,b -72
	aaa 1
	sta ,b -62
	aaa 1
	sta ,b -105
	aaa 1
	sta ,b -102
	aaa 1
	sta ,b -89
	aaa 1
	sta ,b -86
	aaa 1
	sta ,b -85
	aaa 1
	sta ,b -117
	aaa 1
	sta ,b -78
	aaa 1
	sta ,b -60
	aaa 1
	sta ,b -109
	aaa 1
	sta ,b -97
	aaa 1
	sta ,b -94
	aaa 1
	sta ,b -77
	aaa 1
	sta ,b -90
	aaa 1
	sta ,b -113
	aaa 1
	sta ,b -101
	aaa 1
	sta ,b -84
	aaa 1
	sta ,b -96
	aaa 1
	sta ,b -61
	aaa 1
	sta ,b -57
	aaa 1
	sta ,b -56
	aaa 1
	sta ,b -64
	aaa 1
	sta ,b -112
	aaa 1
	sta ,b -111
	aaa 1
	sta ,b -59
	aaa 1
	sta ,b -110
	aaa 1
	sta ,b -103
	aaa 1
	sta ,b -100
	aaa 1
	sta ,b -67
	aaa 1
	sta ,b -63
	aaa 1
	sta ,b -87
	aaa 1
	sta ,b -80
	aaa 1
	sta ,b -75
	aaa 1
	sta ,b -108
	aaa 1
	jmp Lk0
Lp0:	.word _5ENTR
Lk0:
	sta ,b -106
	aaa 1
	sta ,b -98
	aaa 1
	sta ,b -81
	aaa 1
	sta ,b -68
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
	lda ,b -122
	sax 0
	sta ,x i ,b -89
	lda ,b -122
	sax 0
	sta ,x i ,b -88
	lda ,b -122
	sax 0
	sta ,x i ,b -87
	lda ,b -122
	sax 0
	sta ,x i ,b -86
	lda ,b -122
	sax 0
	sta ,x i ,b -85
	lda ,b -122
	sax 0
	sta ,x i ,b -84
	lda ,b -122
	sax 0
	sta ,x i ,b -83
	lda ,b -122
	sax 0
	sta ,x i ,b -82
	lda ,b -122
	sax 0
	sta ,x i ,b -81
	lda ,b -122
	sax 0
	sta ,x i ,b -80
	lda ,b -122
	sax 0
	sta ,x i ,b -79
	lda ,b -122
	sax 0
	sta ,x i ,b -78
	lda ,b -122
	sax 0
	sta ,x i ,b -77
	lda ,b -122
	sax 0
	sta ,x i ,b -76
	lda ,b -122
	sax 0
	sta ,x i ,b -75
	lda ,b -122
	sax 0
	sta ,x i ,b -74
	lda ,b -122
	sax 0
	sta ,x i ,b -73
	lda ,b -122
	sax 0
	sta ,x i ,b -72
	lda ,b -122
	sax 0
	sta ,x i ,b -71
	lda ,b -122
	sax 0
	sta ,x i ,b -70
	lda ,b -122
	sax 0
	sta ,x i ,b -69
	lda ,b -122
	sax 0
	sta ,x i ,b -68
	lda ,b -122
	sax 0
	sta ,x i ,b -67
	lda ,b -122
	sax 0
	sta ,x i ,b -66
	lda ,b -122
	sax 0
	sta ,x i ,b -65
	lda ,b -122
	sax 0
	sta ,x i ,b -64
	lda ,b -122
	sax 0
	sta ,x i ,b -63
	lda ,b -122
	sax 0
	sta ,x i ,b -62
	lda ,b -122
	sax 0
	sta ,x i ,b -61
	lda ,b -122
	sax 0
	sta ,x i ,b -60
	lda ,b -122
	sax 0
	sta ,x i ,b -59
	lda ,b -122
	sax 0
	sta ,x i ,b -58
	lda ,b -122
	sax 0
	sta ,x i ,b -57
	lda ,b -122
	sax 0
	sta ,x i ,b -56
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
	sax 0
	add ,x i ,b -89
	sta ,b -120
	sax 0
	add ,x i ,b -88
	sta ,b -120
	sax 0
	add ,x i ,b -87
	sta ,b -120
	sax 0
	add ,x i ,b -86
	sta ,b -120
	sax 0
	add ,x i ,b -85
	sta ,b -120
	sax 0
	add ,x i ,b -84
	sta ,b -120
	sax 0
	add ,x i ,b -83
	sta ,b -120
	sax 0
	add ,x i ,b -82
	sta ,b -120
	sax 0
	add ,x i ,b -81
	sta ,b -120
	sax 0
	add ,x i ,b -80
	sta ,b -120
	sax 0
	add ,x i ,b -79
	sta ,b -120
	sax 0
	add ,x i ,b -78
	sta ,b -120
	sax 0
	add ,x i ,b -77
	sta ,b -120
	sax 0
	add ,x i ,b -76
	sta ,b -120
	sax 0
	add ,x i ,b -75
	sta ,b -120
	sax 0
	add ,x i ,b -74
	sta ,b -120
	sax 0
	add ,x i ,b -73
	sta ,b -120
	sax 0
	add ,x i ,b -72
	sta ,b -120
	sax 0
	add ,x i ,b -71
	sta ,b -120
	sax 0
	add ,x i ,b -70
	sta ,b -120
	sax 0
	add ,x i ,b -69
	sta ,b -120
	sax 0
	add ,x i ,b -68
	sta ,b -120
	sax 0
	add ,x i ,b -67
	sta ,b -120
	sax 0
	add ,x i ,b -66
	sta ,b -120
	sax 0
	add ,x i ,b -65
	sta ,b -120
	sax 0
	add ,x i ,b -64
	sta ,b -120
	sax 0
	add ,x i ,b -63
	sta ,b -120
	sax 0
	add ,x i ,b -62
	sta ,b -120
	sax 0
	add ,x i ,b -61
	sta ,b -120
	sax 0
	add ,x i ,b -60
	sta ,b -120
	sax 0
	add ,x i ,b -59
	sta ,b -120
	sax 0
	add ,x i ,b -58
	sta ,b -120
	sax 0
	add ,x i ,b -57
	sta ,b -120
	sax 0
	add ,x i ,b -56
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
