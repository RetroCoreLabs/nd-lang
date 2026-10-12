# module DB6: ND-100 code for nd100-as, written by plancc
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
	saa 1
	sta i Lp1
	saa 3
	sta i Lp2
	lda i Lp1
	jaz Ll1
	lda i Lp2
	add Lp4
	sta i Lp5
	add Lp6
	sta i Lp7
	add Lp8
	sta i Lp2
	add Lp9
	sta i Lp5
	add Lp10
	sta i Lp7
	add Lp11
	sta i Lp2
	add Lp12
	sta i Lp5
	add Lp13
	sta i Lp7
	add Lp14
	sta i Lp2
	add Lp15
	sta i Lp5
	add Lp16
	sta i Lp7
	add Lp17
	sta i Lp2
	add Lp18
	sta i Lp5
	add Lp19
	sta i Lp7
	add Lp20
	sta i Lp2
	add Lp21
	sta i Lp5
	add Lp22
	sta i Lp7
	add Lp23
	sta i Lp2
	add Lp24
	sta i Lp5
	add Lp25
	sta i Lp7
	add Lp26
	sta i Lp2
	add Lp27
	sta i Lp5
	add Lp28
	sta i Lp7
	add Lp29
	sta i Lp2
	add Lp30
	sta i Lp5
	add Lp31
	sta i Lp7
	add Lp32
	sta i Lp2
	add Lp33
	sta i Lp5
	add Lp34
	sta i Lp7
	add Lp35
	sta i Lp2
	add Lp36
	sta i Lp5
	add Lp37
	sta i Lp7
	add Lp38
	sta i Lp2
	add Lp39
	sta i Lp5
	add Lp40
	sta i Lp7
	add Lp41
	sta i Lp2
	add Lp42
	sta i Lp5
	add Lp43
	sta i Lp7
	add Lp44
	sta i Lp2
	add Lp45
	sta i Lp5
	add Lp46
	sta i Lp7
	add Lp47
	sta i Lp2
	add Lp48
	sta i Lp5
	add Lp49
	sta i Lp7
	add Lp50
	sta i Lp2
	add Lp51
	sta i Lp5
Ll1:
Ll0:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp52
	stf ,x 7
	lda i Lp2
	.word 0154760
	std ,x 10
	jpl i Lp53
	jpl i Lp54
	lda i Lp1
	skp da eql
	jmp i Lp55
	lda i Lp2
	add Lp56
	sta i Lp5
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv4
Lp2:	.word Lv1
Lp4:	.word 300
Lp5:	.word Lv2
Lp6:	.word 301
Lp7:	.word Lv3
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
Lp25:	.word 319
Lp26:	.word 320
Lp27:	.word 321
Lp28:	.word 322
Lp29:	.word 323
Lp30:	.word 324
Lp31:	.word 325
Lp32:	.word 326
Lp33:	.word 327
Lp34:	.word 328
Lp35:	.word 329
Lp36:	.word 330
Lp37:	.word 331
Lp38:	.word 332
Lp39:	.word 333
Lp40:	.word 334
Lp41:	.word 335
Lp42:	.word 336
Lp43:	.word 337
Lp44:	.word 338
Lp45:	.word 339
Lp46:	.word 340
Lp47:	.word 341
Lp48:	.word 342
Lp49:	.word 343
Lp50:	.word 344
Lp51:	.word 345
Lp52:	.word Lt0
Lp53:	.word _5UTI4
Lp54:	.word _5ERET
Lp55:	.word Ll3
Lp56:	.word 300
Lk0:
	add Lp57
	sta i Lp7
	add Lp58
	sta i Lp2
	add Lp59
	sta i Lp5
	add Lp60
	sta i Lp7
	add Lp61
	sta i Lp2
	add Lp62
	sta i Lp5
	add Lp63
	sta i Lp7
	add Lp64
	sta i Lp2
	add Lp65
	sta i Lp5
	add Lp66
	sta i Lp7
	add Lp67
	sta i Lp2
	add Lp68
	sta i Lp5
	add Lp69
	sta i Lp7
	add Lp70
	sta i Lp2
	add Lp71
	sta i Lp5
	add Lp72
	sta i Lp7
	add Lp73
	sta i Lp2
	add Lp74
	sta i Lp5
	add Lp75
	sta i Lp7
	add Lp76
	sta i Lp2
	add Lp77
	sta i Lp5
	add Lp78
	sta i Lp7
	add Lp79
	sta i Lp2
	add Lp80
	sta i Lp5
	add Lp81
	sta i Lp7
	add Lp82
	sta i Lp2
	add Lp83
	sta i Lp5
	add Lp84
	sta i Lp7
	add Lp85
	sta i Lp2
	add Lp86
	sta i Lp5
	add Lp87
	sta i Lp7
	add Lp88
	sta i Lp2
	add Lp89
	sta i Lp5
	add Lp90
	sta i Lp7
	add Lp91
	sta i Lp2
	add Lp92
	sta i Lp5
	add Lp93
	sta i Lp7
	add Lp94
	sta i Lp95
	add Lp96
	sta i Lp97
	add Lp98
	sta i Lp99
	add Lp100
	sta i Lp95
	add Lp101
	sta i Lp97
	add Lp102
	sta i Lp99
	add Lp103
	sta i Lp95
	add Lp104
	sta i Lp97
Ll3:
Ll2:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp105
	stf ,x 7
	lda i Lp95
	.word 0154760
	std ,x 10
	jpl i Lp53
	jpl i Lp54
	jpl i Lp108
Lp57:	.word 301
Lp58:	.word 302
Lp59:	.word 303
Lp60:	.word 304
Lp61:	.word 305
Lp62:	.word 306
Lp63:	.word 307
Lp64:	.word 308
Lp65:	.word 309
Lp66:	.word 310
Lp67:	.word 311
Lp68:	.word 312
Lp69:	.word 313
Lp70:	.word 314
Lp71:	.word 315
Lp72:	.word 316
Lp73:	.word 317
Lp74:	.word 318
Lp75:	.word 319
Lp76:	.word 320
Lp77:	.word 321
Lp78:	.word 322
Lp79:	.word 323
Lp80:	.word 324
Lp81:	.word 325
Lp82:	.word 326
Lp83:	.word 327
Lp84:	.word 328
Lp85:	.word 329
Lp86:	.word 330
Lp87:	.word 331
Lp88:	.word 332
Lp89:	.word 333
Lp90:	.word 334
Lp91:	.word 335
Lp92:	.word 336
Lp93:	.word 337
Lp94:	.word 338
Lp95:	.word Lv1
Lp96:	.word 339
Lp97:	.word Lv2
Lp98:	.word 340
Lp99:	.word Lv3
Lp100:	.word 341
Lp101:	.word 342
Lp102:	.word 343
Lp103:	.word 344
Lp104:	.word 345
Lp105:	.word Lt1
Lp108:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
