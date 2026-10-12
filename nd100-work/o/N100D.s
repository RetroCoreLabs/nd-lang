# module N100D: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# A
	.space 1
Lv2:			# B
	.space 1
Lv3:			# C
	.space 1
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 7
	sta i Lp1
	lda Lp2
	sta i Lp3
	aaa -5
	sta ,b -122
	lda i Lp1
	sub ,b -122
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp5
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	aaa 1
	sta ,b -122
	lda i Lp3
	aaa -2
	add ,b -122
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	aaa 1
	sta ,b -122
	lda i Lp3
	aaa -2
	mpy ,b -122
	sta ,b -122
	lda i Lp1
	aaa 2
	sta ,b -121
	lda i Lp3
	sub Lp9
	mpy ,b -121
	sta ,b -121
	lda ,b -122
	.word 0154760
	ldt ,b -121
	rdiv st
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	sha 2
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp11
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	sha 3
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	saa -5
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	saa 127
	sta i Lp4
	saa 1
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word Lv1
Lp2:	.word 300
Lp3:	.word Lv2
Lp4:	.word Lv3
Lp5:	.word Lt0
Lp6:	.word _5UTI4
Lp7:	.word _5ERET
Lp8:	.word Lt1
Lp9:	.word 291
Lp10:	.word Lt2
Lp11:	.word Lt3
Lp12:	.word Lt4
Lp13:	.word Lt5
Lk0:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda Lp17
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	saa -128
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda Lp20
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	aaa 127
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	add Lp23
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	aaa -128
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	sub Lp26
	sta i Lp4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp27
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp6
	jpl i Lp7
	lda i Lp1
	jap Ll1
	saa 1
	sta i Lp4
Ll1:
Ll0:
	lda i Lp29
	sat 127
	skp da eql st
	jmp Ll3
	saa 2
	sta i Lp31
Ll3:
Ll2:
	lda i Lp29
	ldt Lp32
	jmp Lk1
Lp14:	.word Lt6
Lp17:	.word 128
Lp18:	.word Lt7
Lp19:	.word Lt8
Lp20:	.word 65407
Lp21:	.word Lt9
Lp22:	.word Lt10
Lp23:	.word 128
Lp24:	.word Lt11
Lp25:	.word Lt12
Lp26:	.word 129
Lp27:	.word Lt13
Lp29:	.word Lv1
Lp31:	.word Lv3
Lp32:	.word 128
Lk1:
	skp da eql st
	jmp Ll5
	saa 3
	sta i Lp31
Ll5:
Ll4:
	lda i Lp29
	sat -5
	skp da eql st
	jmp Ll7
	saa 4
	sta i Lp31
Ll7:
Ll6:
	lda i Lp29
	ldt Lp35
	skp da ueq st
	jmp Ll9
	saa 5
	sta i Lp31
Ll9:
Ll8:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp37
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	lda i Lp29
	add i Lp41
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	ldd Lp43
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp44
	stf ,x 7
	lda i Lp41
	aaa -1
	mpy i Lp29
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	lda i Lp41
	.word 0154760
	sat -7
	rdiv st
	sta i Lp31
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp45
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	lda i Lp29
	mpy Lp46
	sta i Lp31
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp47
	stf ,x 7
	lda i Lp31
	.word 0154760
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	lda i Lp29
	sat 7
	skp da eql st
	jmp i Lp48
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	ldd Lp50
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp51
	stf ,x 7
	ldd Lp52
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	jmp Lk2
Lp35:	.word 65407
Lp37:	.word Lt14
Lp38:	.word _5UTI4
Lp39:	.word _5ERET
Lp40:	.word Lt15
Lp41:	.word Lv2
Lp42:	.word Lt16
Lp43:	.word 65535
	.word 65531
Lp44:	.word Lt17
Lp45:	.word Lt18
Lp46:	.word 65533
Lp47:	.word Lt19
Lp48:	.word Ll11
Lp49:	.word Lt20
Lp50:	.word 0
	.word 1
Lp51:	.word Lt21
Lp52:	.word 0
	.word 2
Lk2:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp53
	stf ,x 7
	ldd Lp54
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp57
	stf ,x 7
	ldd Lp58
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp59
	stf ,x 7
	ldd Lp60
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp61
	stf ,x 7
	ldd Lp62
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp63
	stf ,x 7
	ldd Lp64
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp65
	stf ,x 7
	ldd Lp66
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp67
	stf ,x 7
	ldd Lp68
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp69
	stf ,x 7
	ldd Lp70
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp71
	stf ,x 7
	ldd Lp72
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp73
	stf ,x 7
	ldd Lp74
	std ,x 10
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp75
	stf ,x 7
	ldd Lp76
	std ,x 10
	jpl i Lp55
	jpl i Lp56
	jmp i Lp77
Ll11:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp78
	stf ,x 7
	jmp Lk3
Lp53:	.word Lt22
Lp54:	.word 0
	.word 3
Lp55:	.word _5UTI4
Lp56:	.word _5ERET
Lp57:	.word Lt23
Lp58:	.word 0
	.word 4
Lp59:	.word Lt24
Lp60:	.word 0
	.word 5
Lp61:	.word Lt25
Lp62:	.word 0
	.word 6
Lp63:	.word Lt26
Lp64:	.word 0
	.word 7
Lp65:	.word Lt27
Lp66:	.word 0
	.word 8
Lp67:	.word Lt28
Lp68:	.word 0
	.word 9
Lp69:	.word Lt29
Lp70:	.word 0
	.word 10
Lp71:	.word Lt30
Lp72:	.word 0
	.word 11
Lp73:	.word Lt31
Lp74:	.word 0
	.word 12
Lp75:	.word Lt32
Lp76:	.word 0
	.word 13
Lp77:	.word Ll10
Lp78:	.word Lt33
Lk3:
	ldd Lp79
	std ,x 10
	jpl i Lp55
	jpl i Lp56
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp82
	stf ,x 7
	ldd Lp83
	std ,x 10
	jpl i Lp55
	jpl i Lp56
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp84
	stf ,x 7
	ldd Lp85
	std ,x 10
	jpl i Lp55
	jpl i Lp56
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp86
	stf ,x 7
	ldd Lp87
	std ,x 10
	jpl i Lp55
	jpl i Lp56
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp88
	stf ,x 7
	ldd Lp89
	std ,x 10
	jpl i Lp55
	jpl i Lp56
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp90
	stf ,x 7
	ldd Lp91
	std ,x 10
	jpl i Lp55
	jpl i Lp56
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp92
	stf ,x 7
	ldd Lp93
	std ,x 10
	jpl i Lp55
	jpl i Lp56
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp94
	stf ,x 7
	ldd Lp95
	std ,x 10
	jpl i Lp55
	jpl i Lp56
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp96
	stf ,x 7
	ldd Lp97
	std ,x 10
	jpl i Lp55
	jpl i Lp56
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp98
	stf ,x 7
	ldd Lp99
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp100
	stf ,x 7
	ldd Lp101
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp102
	stf ,x 7
	ldd Lp103
	std ,x 10
	jmp Lk4
Lp79:	.word 0
	.word 21
Lp80:	.word _5UTI4
Lp81:	.word _5ERET
Lp82:	.word Lt34
Lp83:	.word 0
	.word 22
Lp84:	.word Lt35
Lp85:	.word 0
	.word 23
Lp86:	.word Lt36
Lp87:	.word 0
	.word 24
Lp88:	.word Lt37
Lp89:	.word 0
	.word 25
Lp90:	.word Lt38
Lp91:	.word 0
	.word 26
Lp92:	.word Lt39
Lp93:	.word 0
	.word 27
Lp94:	.word Lt40
Lp95:	.word 0
	.word 28
Lp96:	.word Lt41
Lp97:	.word 0
	.word 29
Lp98:	.word Lt42
Lp99:	.word 0
	.word 30
Lp100:	.word Lt43
Lp101:	.word 0
	.word 31
Lp102:	.word Lt44
Lp103:	.word 0
	.word 32
Lk4:
	jpl i Lp80
	jpl i Lp81
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp106
	stf ,x 7
	ldd Lp107
	std ,x 10
	jpl i Lp80
	jpl i Lp81
Ll10:
	stz i Lp108
Ll12:
	lda i Lp108
	aaa 1
	sta i Lp108
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp109
	stf ,x 7
	lda i Lp108
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp110
	stf ,x 7
	lda i Lp108
	aaa 100
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp111
	stf ,x 7
	lda i Lp108
	add Lp112
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp113
	stf ,x 7
	lda i Lp108
	add Lp114
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp115
	stf ,x 7
	lda i Lp108
	add Lp116
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp117
	stf ,x 7
	lda i Lp108
	add Lp118
	.word 0154760
	std ,x 10
	jpl i Lp80
	jpl i Lp81
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp119
	stf ,x 7
	lda i Lp108
	add Lp120
	.word 0154760
	std ,x 10
	jpl i Lp125
	jpl i Lp126
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp121
	stf ,x 7
	lda i Lp108
	add Lp122
	.word 0154760
	std ,x 10
	jpl i Lp125
	jpl i Lp126
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	jmp Lk5
Lp104:	.word _5UTI4
Lp105:	.word _5ERET
Lp106:	.word Lt45
Lp107:	.word 0
	.word 33
Lp108:	.word Lv1
Lp109:	.word Lt46
Lp110:	.word Lt47
Lp111:	.word Lt48
Lp112:	.word 200
Lp113:	.word Lt49
Lp114:	.word 300
Lp115:	.word Lt50
Lp116:	.word 400
Lp117:	.word Lt51
Lp118:	.word 500
Lp119:	.word Lt52
Lp120:	.word 600
Lp121:	.word Lt53
Lp122:	.word 700
Lk5:
	swap cld sa dd
	ldt Lp123
	stf ,x 7
	lda i Lp108
	add Lp124
	.word 0154760
	std ,x 10
	jpl i Lp104
	jpl i Lp105
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp127
	stf ,x 7
	lda i Lp108
	add Lp128
	.word 0154760
	std ,x 10
	jpl i Lp104
	jpl i Lp105
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp129
	stf ,x 7
	lda i Lp108
	add Lp130
	.word 0154760
	std ,x 10
	jpl i Lp104
	jpl i Lp105
	lda i Lp108
	sat 2
	skp da lst st
	jmp Ll13
	jmp i Lp132
Ll13:
	jpl i Lp133
Lp123:	.word Lt54
Lp124:	.word 800
Lp125:	.word _5UTI4
Lp126:	.word _5ERET
Lp127:	.word Lt55
Lp128:	.word 900
Lp129:	.word Lt56
Lp130:	.word 1000
Lp132:	.word Ll12
Lp133:	.word _5QUIT
Lt0:
	.word 0x4938
Lt1:
	.word 0x4938
Lt2:
	.word 0x4938
Lt3:
	.word 0x4938
Lt4:
	.word 0x4938
Lt5:
	.word 0x4938
Lt6:
	.word 0x4938
Lt7:
	.word 0x4938
Lt8:
	.word 0x4938
Lt9:
	.word 0x4938
Lt10:
	.word 0x4938
Lt11:
	.word 0x4938
Lt12:
	.word 0x4938
Lt13:
	.word 0x4938
Lt14:
	.word 0x4938
Lt15:
	.word 0x4938
Lt16:
	.word 0x4938
Lt17:
	.word 0x4938
Lt18:
	.word 0x4938
Lt19:
	.word 0x4938
Lt20:
	.word 0x4934
Lt21:
	.word 0x4934
Lt22:
	.word 0x4934
Lt23:
	.word 0x4934
Lt24:
	.word 0x4934
Lt25:
	.word 0x4934
Lt26:
	.word 0x4934
Lt27:
	.word 0x4934
Lt28:
	.word 0x4934
Lt29:
	.word 0x4934
Lt30:
	.word 0x4934
Lt31:
	.word 0x4934
Lt32:
	.word 0x4934
Lt33:
	.word 0x4934
Lt34:
	.word 0x4934
Lt35:
	.word 0x4934
Lt36:
	.word 0x4934
Lt37:
	.word 0x4934
Lt38:
	.word 0x4934
Lt39:
	.word 0x4934
Lt40:
	.word 0x4934
Lt41:
	.word 0x4934
Lt42:
	.word 0x4934
Lt43:
	.word 0x4934
Lt44:
	.word 0x4934
Lt45:
	.word 0x4934
Lt46:
	.word 0x4934
Lt47:
	.word 0x4934
Lt48:
	.word 0x4934
Lt49:
	.word 0x4934
Lt50:
	.word 0x4934
Lt51:
	.word 0x4934
Lt52:
	.word 0x4934
Lt53:
	.word 0x4934
Lt54:
	.word 0x4934
Lt55:
	.word 0x4934
Lt56:
	.word 0x4934
