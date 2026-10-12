# module HN5: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# CNT
	.space 1
Lr0:			# MAYFAIL
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	sat 5
	skp dt lst sa
	jmp Ll1
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -122
	aaa 1
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word _5ERET
Lp3:	.word _5LEAV
Lr1:			# FAR
Ll5:
	copy ad1 sl dx
	jpl i Lp4
	.word 1
	jmp Ll3
Ll4:
	copy sl dx
	stx ,b -122
	sta ,b -123
	lda i Lp6
	aaa 1
	sta i Lp6
	jmp i ,b -122
Ll3:
	lda i Lp7
	add Lp8
	sta i Lp9
	add Lp10
	sta i Lp7
	add Lp11
	sta i Lp9
	add Lp12
	sta i Lp7
	add Lp13
	sta i Lp9
	add Lp14
	sta i Lp7
	add Lp15
	sta i Lp9
	add Lp16
	sta i Lp7
	add Lp17
	sta i Lp9
	add Lp18
	sta i Lp7
	add Lp19
	sta i Lp9
	add Lp20
	sta i Lp7
	add Lp21
	sta i Lp9
	add Lp22
	sta i Lp7
	add Lp23
	sta i Lp9
	add Lp24
	sta i Lp7
	add Lp25
	sta i Lp9
	add Lp26
	sta i Lp7
	add Lp27
	sta i Lp9
	add Lp28
	sta i Lp7
	add Lp29
	sta i Lp9
	add Lp30
	sta i Lp7
	add Lp31
	sta i Lp9
	add Lp32
	sta i Lp7
	add Lp33
	sta i Lp9
	add Lp34
	sta i Lp7
	add Lp35
	sta i Lp9
	add Lp36
	sta i Lp7
	add Lp37
	sta i Lp9
	add Lp38
	sta i Lp7
	add Lp39
	sta i Lp9
	add Lp40
	sta i Lp7
	add Lp41
	sta i Lp9
	add Lp42
	sta i Lp7
	add Lp43
	sta i Lp9
	add Lp44
	sta i Lp7
	add Lp45
	sta i Lp9
	add Lp46
	sta i Lp7
	add Lp47
	sta i Lp9
	add Lp48
	sta i Lp7
	add Lp49
	sta i Lp9
	add Lp50
	sta i Lp7
	add Lp51
	sta i Lp9
	add Lp52
	sta i Lp7
	add Lp53
	sta i Lp9
	add Lp54
	sta i Lp7
	add Lp55
	sta i Lp9
	add Lp56
	sta i Lp7
	add Lp57
	sta i Lp9
	add Lp58
	sta i Lp7
	add Lp59
	sta i Lp9
	add Lp60
	sta i Lp7
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp62
	jpl Ll4
	sta i Lp7
	saa 8
	ldx ,b -126
	sta ,x 6
	jmp Lk1
Lp4:	.word _5ENTR
Lp6:	.word Lv3
Lp7:	.word Lv1
Lp8:	.word 200
Lp9:	.word Lv2
Lp10:	.word 300
Lp11:	.word 201
Lp12:	.word 301
Lp13:	.word 202
Lp14:	.word 302
Lp15:	.word 203
Lp16:	.word 303
Lp17:	.word 204
Lp18:	.word 304
Lp19:	.word 205
Lp20:	.word 305
Lp21:	.word 206
Lp22:	.word 306
Lp23:	.word 207
Lp24:	.word 307
Lp25:	.word 208
Lp26:	.word 308
Lp27:	.word 209
Lp28:	.word 309
Lp29:	.word 210
Lp30:	.word 310
Lp31:	.word 211
Lp32:	.word 311
Lp33:	.word 212
Lp34:	.word 312
Lp35:	.word 213
Lp36:	.word 313
Lp37:	.word 214
Lp38:	.word 314
Lp39:	.word 215
Lp40:	.word 315
Lp41:	.word 216
Lp42:	.word 316
Lp43:	.word 217
Lp44:	.word 317
Lp45:	.word 218
Lp46:	.word 318
Lp47:	.word 219
Lp48:	.word 319
Lp49:	.word 220
Lp50:	.word 320
Lp51:	.word 221
Lp52:	.word 321
Lp53:	.word 222
Lp54:	.word 322
Lp55:	.word 223
Lp56:	.word 323
Lp57:	.word 224
Lp58:	.word 324
Lp59:	.word 225
Lp60:	.word 325
Lp61:	.word Lr0
Lk1:
	jpl i Lp61
	jpl i Lp63
	sta i Lp7
	jpl i Lp64
Lp62:	.word Lr0
Lp63:	.word Ll4
Lp64:	.word _5LEAV
Lr2:			# LONGH
Ll8:
	copy ad1 sl dx
	jpl i Lp65
	.word 1
	jmp Ll6
Ll7:
	copy sl dx
	stx ,b -122
	sta ,b -123
	lda i Lp67
	add Lp68
	sta i Lp69
	add Lp70
	sta i Lp67
	add Lp71
	sta i Lp69
	add Lp72
	sta i Lp67
	add Lp73
	sta i Lp69
	add Lp74
	sta i Lp67
	add Lp75
	sta i Lp69
	add Lp76
	sta i Lp67
	add Lp77
	sta i Lp69
	add Lp78
	sta i Lp67
	add Lp79
	sta i Lp69
	add Lp80
	sta i Lp67
	add Lp81
	sta i Lp69
	add Lp82
	sta i Lp67
	add Lp83
	sta i Lp69
	add Lp84
	sta i Lp67
	add Lp85
	sta i Lp69
	add Lp86
	sta i Lp67
	add Lp87
	sta i Lp69
	add Lp88
	sta i Lp67
	add Lp89
	sta i Lp69
	add Lp90
	sta i Lp67
	add Lp91
	sta i Lp69
	add Lp92
	sta i Lp67
	add Lp93
	sta i Lp69
	add Lp94
	sta i Lp67
	add Lp95
	sta i Lp69
	add Lp96
	sta i Lp67
	add Lp97
	sta i Lp69
	add Lp98
	sta i Lp67
	add Lp99
	sta i Lp69
	add Lp100
	sta i Lp67
	add Lp101
	sta i Lp69
	add Lp102
	sta i Lp67
	add Lp103
	sta i Lp69
	add Lp104
	sta i Lp67
	add Lp105
	sta i Lp69
	add Lp106
	sta i Lp67
	add Lp107
	sta i Lp69
	add Lp108
	sta i Lp67
	add Lp109
	sta i Lp69
	add Lp110
	sta i Lp67
	add Lp111
	sta i Lp69
	add Lp112
	sta i Lp67
	add Lp113
	sta i Lp69
	add Lp114
	sta i Lp67
	add Lp115
	sta i Lp69
	add Lp116
	sta i Lp67
	add Lp117
	sta i Lp69
	add Lp118
	sta i Lp67
	add Lp119
	sta i Lp69
	add Lp120
	sta i Lp67
	lda i Lp121
	aaa 10
	sta i Lp121
	jmp i ,b -122
Ll6:
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp122
	jpl Ll7
	sta i Lp67
	jpl i Lp123
Lp65:	.word _5ENTR
Lp67:	.word Lv1
Lp68:	.word 200
Lp69:	.word Lv2
Lp70:	.word 300
Lp71:	.word 201
Lp72:	.word 301
Lp73:	.word 202
Lp74:	.word 302
Lp75:	.word 203
Lp76:	.word 303
Lp77:	.word 204
Lp78:	.word 304
Lp79:	.word 205
Lp80:	.word 305
Lp81:	.word 206
Lp82:	.word 306
Lp83:	.word 207
Lp84:	.word 307
Lp85:	.word 208
Lp86:	.word 308
Lp87:	.word 209
Lp88:	.word 309
Lp89:	.word 210
Lp90:	.word 310
Lp91:	.word 211
Lp92:	.word 311
Lp93:	.word 212
Lp94:	.word 312
Lp95:	.word 213
Lp96:	.word 313
Lp97:	.word 214
Lp98:	.word 314
Lp99:	.word 215
Lp100:	.word 315
Lp101:	.word 216
Lp102:	.word 316
Lp103:	.word 217
Lp104:	.word 317
Lp105:	.word 218
Lp106:	.word 318
Lp107:	.word 219
Lp108:	.word 319
Lp109:	.word 220
Lp110:	.word 320
Lp111:	.word 221
Lp112:	.word 321
Lp113:	.word 222
Lp114:	.word 322
Lp115:	.word 223
Lp116:	.word 323
Lp117:	.word 224
Lp118:	.word 324
Lp119:	.word 225
Lp120:	.word 325
Lp121:	.word Lv3
Lp122:	.word Lr0
Lp123:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp124
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp125
	saa 1
	sta i Lp126
	jpl i Lp127
	jpl i Lp128
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp129
	stf ,x 7
	lda i Lp125
	.word 0154760
	std ,x 10
	jpl i Lp130
	jpl i Lp128
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp131
	stf ,x 7
	lda i Lp126
	.word 0154760
	std ,x 10
	jpl i Lp130
	jpl i Lp128
	jpl i Lp132
	jpl i Lp128
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp133
	stf ,x 7
	lda i Lp125
	.word 0154760
	std ,x 10
	jpl i Lp130
	jpl i Lp128
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp134
	stf ,x 7
	lda i Lp126
	.word 0154760
	std ,x 10
	jpl i Lp130
	jpl i Lp128
	jpl i Lp135
Lp124:	.word _5INIT
Lp125:	.word Lv3
Lp126:	.word Lv1
Lp127:	.word Lr1
Lp128:	.word _5ERET
Lp129:	.word Lt0
Lp130:	.word _5UTI4
Lp131:	.word Lt1
Lp132:	.word Lr2
Lp133:	.word Lt2
Lp134:	.word Lt3
Lp135:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
Lt3:
	.word 0x4936
