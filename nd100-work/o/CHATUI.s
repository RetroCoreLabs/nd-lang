# module CHATUI: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 1201
Lv1:			# CACHE
	.space 11550
Lv2:			# CACHECOUNT
	.word 0x0000
Lv3:			# CACHEFIRST
	.word 0x0000
Lv4:			# VIEWFROM
	.word 0x0000
Lv5:			# LINEBUF
	.space 39
Lv6:			# CAL
	.space 7
Lv7:			# INPBUF
	.space 38
Lv8:			# INPLEN
	.word 0x0000
Lv9:			# MEMSYS
	.space 64
Lv10:			# MEMCOUNT
	.word 0x0000
Lv11:			# SYSPAD
	.space 4
Lv12:			# LASTADD
	.word 0x0000
	.word 0x0000
Lv13:			# NOWTIME
	.word 0x0000
	.word 0x0000
Lv14:			# ADDEVERY
	.word 0x0000
	.word 0x00fa
Lv15:			# ADDCOUNT
	.word 0x0000
Lv16:			# DIGITS
	.word 0x3031
	.word 0x3233
	.word 0x3435
	.word 0x3637
	.word 0x3839
Lv17:			# SPACEBYTE
	.word 0x2000
Lv18:			# COLONBYTE
	.word 0x3a00
Lv19:			# STARBYTE
	.word 0x2a00
Lv20:			# ATBYTE
	.word 0x4000
Lv21:			# ECHOTAB
	.space 8
Lv22:			# TERMTYPE
	.space 2
Lv23:			# TERMKIND
	.space 2
Lv24:			# MYNICK
	.word 0x4152
	.word 0x4e45
Lv25:			# MYSYS
	.word 0x4431
	.word 0x3030
Lv26:			# ROOMNAME
	.word 0x2373
	.word 0x696e
	.word 0x7472
	.word 0x616e
	.word 0x2d64
	.word 0x6576
Lv27:			# HERECOUNT
	.word 0x0000
	.word 0x000e
Lr26:			# WINENTER
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 5
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	lda ,b -122
	add ,b -120
	aaa -1
	sta ,x 8
	lda ,b -121
	add ,b -119
	aaa -1
	sta ,x 9
	jpl i Lp1
	jpl i Lp2
	sta ,b -118
	jpl i Lp3
Lp0:	.word _5ENTR
Lp1:	.word _VTDSCR
Lp2:	.word _5ERET
Lp3:	.word _5LEAV
Lr27:			# WINLEAVE
Ll1:
	copy ad1 sl dx
	jpl i Lp4
	.word 1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa -1
	sta ,x 8
	saa -1
	sta ,x 9
	jpl i Lp5
	jpl i Lp6
	sta ,b -122
	jpl i Lp7
Lp4:	.word _5ENTR
Lp5:	.word _VTDSCR
Lp6:	.word _5ERET
Lp7:	.word _5LEAV
Lr28:			# FLUSH
Ll2:
	copy ad1 sl dx
	jpl i Lp8
	.word 1
	jpl i Lp9
	jpl i Lp10
	sta ,b -122
	jpl i Lp11
Lp8:	.word _5ENTR
Lp9:	.word _VTWBUF
Lp10:	.word _5ERET
Lp11:	.word _5LEAV
Lr29:			# PUT2
Ll5:
	copy ad1 sl dx
	jpl i Lp12
	.word 4
	lda ,b -121
	sta ,b -120
	jap Ll4
	stz ,b -120
Ll4:
Ll3:
	lda ,b -120
	.word 0154760
	sat 100
	rdiv st
	copy sd da
	sta ,b -120
	.word 0154760
	sat 10
	rdiv st
	copy sa dx
	ldt Lp14
	lbyt
	ldx ,b -122
	ldt Lp15
	sbyt
	lda ,b -120
	.word 0154760
	sat 10
	rdiv st
	copy sd da
	aax 1
	stx ,b -119
	copy sa dx
	ldt Lp14
	lbyt
	ldx ,b -119
	ldt Lp15
	sbyt
	jpl i Lp16
Lp12:	.word _5ENTR
Lp14:	.word Lv16
Lp15:	.word Lv5
Lp16:	.word _5LEAV
Lr30:			# BLANKLINE
Ll10:
	copy ad1 sl dx
	jpl i Lp17
	.word 1
	stz ,b -122
Ll8:
	sax 0
	ldt Lp18
	lbyt
	ldx ,b -122
	ldt Lp19
	sbyt
	copy ad1 sx da
	sta ,b -122
	sat 76
	skp dx eql st
	jmp Ll8
Ll9:
Ll6:
Ll7:
	jpl i Lp20
Lp17:	.word _5ENTR
Lp18:	.word Lv17
Lp19:	.word Lv5
Lp20:	.word _5LEAV
Lr31:			# PUTFIELD
Ll19:
	copy ad1 sl dx
	jpl i Lp21
	.word 10
	lda ,b -118
	aaa 1
	sta ,b -115
	ldt ,b -121
	skp dt lst sa
	jmp Ll12
	copy st da
	sta ,b -115
Ll12:
Ll11:
	skp lst sa
	jmp Ll14
	stz ,b -116
	aaa -1
	sta ,b -114
	copy sa dt
	lda ,b -116
	skp dt gre sa
	jmp Ll18
Ll17:
	lda ,b -122
	add ,b -116
	sta ,b -113
	ldx ,b -116
	ldt ,b -120
	lbyt
	ldx ,b -113
	ldt Lp25
	sbyt
	ldx ,b -116
	copy ad1 sx da
	sta ,b -116
	ldt ,b -114
	skp dx eql st
	jmp Ll17
Ll18:
Ll15:
Ll16:
Ll14:
Ll13:
	lda ,b -115
	jpl i Lp26
Lp21:	.word _5ENTR
Lp25:	.word Lv5
Lp26:	.word _5LEAV
Lr32:			# SAMEBYTES
Ll30:
	copy ad1 sl dx
	jpl i Lp27
	.word 10
	lda ,b -120
	sta ,b -114
	ldt ,b -117
	skp da ueq st
	jmp Ll21
	saa 0
	jpl i Lp29
Ll21:
Ll20:
	lda ,b -114
	jan Ll23
	stz ,b -115
	copy sa dt
	lda ,b -115
	skp dt gre sa
	jmp Ll27
Ll26:
	ldx ,b -115
	ldt ,b -122
	lbyt
	ldt ,b -119
	sta ,b -113
	lbyt
	copy sa dt
	lda ,b -113
	skp da ueq st
	jmp Ll29
	saa 0
	jpl i Lp29
Ll29:
Ll28:
	copy ad1 sx da
	sta ,b -115
	ldt ,b -114
	skp dx eql st
	jmp Ll26
Ll27:
Ll24:
Ll25:
Ll23:
Ll22:
	saa 1
	jpl i Lp29
Lp27:	.word _5ENTR
Lp29:	.word _5LEAV
Lr33:			# PUTWHO
Ll35:
	copy ad1 sl dx
	jpl i Lp33
	.word 11
	ldf ,b -119
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp34
	stf ,x 9
	jpl i Lp35
	jpl i Lp36
	sat 1
	skp da eql st
	jmp Ll32
	saa 7
	ldx ,b -126
	sta ,x 6
	saa 13
	sta ,x 7
	ldf ,b -122
	stf ,x 8
	jpl i Lp38
	jpl i Lp36
	sta ,b -114
	jpl i Lp39
Ll32:
Ll31:
	lda ,b -117
	aaa 1
	sta ,b -116
	saa 12
	sub ,b -116
	sta ,b -115
	sat 1
	skp da lst st
	jmp Ll34
	saa 1
	sta ,b -115
Ll34:
Ll33:
	saa 7
	ldx ,b -126
	sta ,x 6
	lda ,b -115
	sta ,x 7
	ldf ,b -122
	stf ,x 8
	jpl i Lp38
	jpl i Lp36
	sta ,b -114
	aaa 7
	sta ,b -112
	sax 0
	ldt Lp41
	lbyt
	ldx ,b -112
	ldt Lp42
	sbyt
	saa 7
	add ,b -114
	aaa 1
	ldx ,b -126
	sta ,x 6
	saa 13
	sub ,b -114
	aaa -1
	sta ,x 7
	ldf ,b -119
	stf ,x 8
	jpl i Lp38
	jpl i Lp36
	sta ,b -113
	jpl i Lp39
Lp33:	.word _5ENTR
Lp34:	.word Lv25
Lp35:	.word Lr32
Lp36:	.word _5ERET
Lp38:	.word Lr31
Lp39:	.word _5LEAV
Lp41:	.word Lv20
Lp42:	.word Lv5
Lr34:			# CACHEADD
Ll50:
	copy ad1 sl dx
	jpl i Lp43
	.word 4
	lda i Lp44
	ldt Lp45
	skp da gre st
	jmp Ll37
	lda i Lp47
	sta ,b -122
	lda i Lp47
	aaa 1
	sta i Lp47
	skp da gre st
	jmp Ll39
	stz i Lp47
Ll39:
Ll38:
	jmp Ll36
Ll37:
	sta ,b -122
	lda i Lp44
	aaa 1
	sta i Lp44
Ll36:
	lda ,b -122
	mpy Lp50
	sta ,b -120
	stz ,b -121
Ll42:
	lda ,b -120
	add ,b -121
	sta ,b -119
	ldx ,b -121
	ldt Lp51
	lbyt
	ldx ,b -119
	ldt Lp52
	sbyt
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	sat 76
	skp dx eql st
	jmp Ll42
Ll43:
Ll40:
Ll41:
	lda i Lp53
	skp lst sa
	jmp Ll45
	aaa 1
	sta i Lp53
	lda i Lp44
	aaa -17
	copy sa dt
	lda i Lp53
	skp dt lst sa
	jmp Ll47
	lda i Lp44
	aaa -17
	sta i Lp53
Ll47:
Ll46:
	jap Ll49
	stz i Lp53
Ll49:
Ll48:
Ll45:
Ll44:
	jpl i Lp57
Lp43:	.word _5ENTR
Lp44:	.word Lv2
Lp45:	.word 300
Lp47:	.word Lv3
Lp50:	.word 77
Lp51:	.word Lv5
Lp52:	.word Lv1
Lp53:	.word Lv4
Lp57:	.word _5LEAV
Lr35:			# SLOTAT
Ll53:
	copy ad1 sl dx
	jpl i Lp58
	.word 3
	lda i Lp59
	add ,b -122
	sta ,b -120
	ldt Lp60
	skp da gre st
	jmp Ll52
	rsub st da
	sta ,b -120
Ll52:
Ll51:
	jpl i Lp62
Lp58:	.word _5ENTR
Lp59:	.word Lv3
Lp60:	.word 300
Lp62:	.word _5LEAV
Lr36:			# PADSYS
Ll66:
	copy ad1 sl dx
	jpl i Lp63
	.word 6
	lda ,b -120
	aaa 1
	sta ,b -118
	sat 8
	skp dt lst sa
	jmp Ll55
	copy st da
	sta ,b -118
Ll55:
Ll54:
	stz ,b -119
Ll58:
	sax 0
	ldt Lp65
	lbyt
	ldx ,b -119
	ldt Lp66
	sbyt
	copy ad1 sx da
	sta ,b -119
	sat 7
	skp dx eql st
	jmp Ll58
Ll59:
Ll56:
Ll57:
	lda ,b -118
	skp lst sa
	jmp Ll61
	stz ,b -119
	aaa -1
	sta ,b -117
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll65
Ll64:
	ldx ,b -119
	ldt ,b -122
	lbyt
	ldt Lp66
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldt ,b -117
	skp dx eql st
	jmp Ll64
Ll65:
Ll62:
Ll63:
Ll61:
Ll60:
	jpl i Lp69
Lp63:	.word _5ENTR
Lp65:	.word Lv17
Lp66:	.word Lv11
Lp69:	.word _5LEAV
Lr37:			# NOTEMEMBER
Ll81:
	copy ad1 sl dx
	jpl i Lp70
	.word 11
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp71
	jpl i Lp72
	lda i Lp73
	skp lst sa
	jmp Ll68
	stz ,b -119
	aaa -1
	sta ,b -116
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll72
Ll71:
	lda ,b -119
	sha 3
	sta ,b -118
	aaa 8
	aaa -1
	copy sa dd
	lda ,b -118
	ldt Lp76
	stf ,b -115
	ldf ,b -115
	ldx ,b -126
	stf ,x 6
	saa 7
	swap cld sa dd
	ldt Lp77
	stf ,x 9
	jpl i Lp78
	jpl i Lp72
	sat 1
	skp da eql st
	jmp Ll74
	jpl i Lp80
Ll74:
Ll73:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -116
	skp dx eql st
	jmp Ll71
Ll72:
Ll69:
Ll70:
Ll68:
Ll67:
	lda i Lp73
	sat 16
	skp da gre st
	jmp Ll76
	jpl i Lp80
Ll76:
Ll75:
	sha 3
	sta ,b -118
	stz ,b -117
Ll79:
	lda ,b -118
	add ,b -117
	sta ,b -112
	ldx ,b -117
	ldt Lp77
	lbyt
	ldx ,b -112
	ldt Lp76
	sbyt
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	sat 7
	skp dx eql st
	jmp Ll79
Ll80:
Ll77:
Ll78:
	lda i Lp73
	aaa 1
	sta i Lp73
	jpl i Lp80
Lp70:	.word _5ENTR
Lp71:	.word Lr36
Lp72:	.word _5ERET
Lp73:	.word Lv10
Lp76:	.word Lv9
Lp77:	.word Lv11
Lp78:	.word Lr32
Lp80:	.word _5LEAV
Lr38:			# ROOMTRUNKED
Ll90:
	copy ad1 sl dx
	jpl i Lp82
	.word 7
	saa 3
	swap cld sa dd
	ldt Lp83
	ldx ,b -126
	stf ,x 6
	jpl i Lp84
	jpl i Lp85
	lda i Lp86
	skp lst sa
	jmp Ll83
	stz ,b -121
	aaa -1
	sta ,b -119
	copy sa dt
	lda ,b -121
	skp dt gre sa
	jmp Ll87
Ll86:
	lda ,b -121
	sha 3
	sta ,b -120
	aaa 8
	aaa -1
	copy sa dd
	lda ,b -120
	ldt Lp89
	stf ,b -118
	ldf ,b -118
	ldx ,b -126
	stf ,x 6
	saa 7
	swap cld sa dd
	ldt Lp90
	stf ,x 9
	jpl i Lp91
	jpl i Lp85
	jaf Ll89
	saa 1
	jpl i Lp93
Ll89:
Ll88:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt ,b -119
	skp dx eql st
	jmp Ll86
Ll87:
Ll84:
Ll85:
Ll83:
Ll82:
	saa 0
	jpl i Lp93
Lp82:	.word _5ENTR
Lp83:	.word Lv25
Lp84:	.word Lr36
Lp85:	.word _5ERET
Lp86:	.word Lv10
Lp89:	.word Lv9
Lp90:	.word Lv11
Lp91:	.word Lr32
Lp93:	.word _5LEAV
Lr39:			# PUSHROW
Ll99:
	copy ad1 sl dx
	jpl i Lp94
	.word 16
	jpl i Lp95
	jpl i Lp96
	lda ,b -122
	sat 1
	skp da eql st
	jmp Ll92
	ldx ,b -126
	stz ,x 6
	sax 3
	lda ,x i Lp98
	ldx ,b -126
	sta ,x 7
	jpl i Lp99
	jpl i Lp96
	sax 0
	ldt Lp100
	lbyt
	sax 2
	ldt Lp101
	sbyt
	saa 3
	ldx ,b -126
	sta ,x 6
	sax 2
	lda ,x i Lp98
	ldx ,b -126
	sta ,x 7
	jpl i Lp99
	jpl i Lp96
	ldf ,b -121
	ldx ,b -126
	stf ,x 6
	ldf ,b -118
	stf ,x 9
	jpl i Lp102
	jpl i Lp96
Ll92:
Ll91:
	lda ,b -111
	skp lst sa
	jmp Ll94
	stz ,b -110
	aaa -1
	sta ,b -109
	copy sa dt
	lda ,b -110
	skp dt gre sa
	jmp Ll98
Ll97:
	lda ,b -112
	add ,b -110
	sta ,b -108
	saa 20
	add ,b -110
	sta ,b -107
	ldx ,b -108
	ldt ,b -115
	lbyt
	ldx ,b -107
	ldt Lp101
	sbyt
	ldx ,b -110
	copy ad1 sx da
	sta ,b -110
	ldt ,b -109
	skp dx eql st
	jmp Ll97
Ll98:
Ll95:
Ll96:
Ll94:
Ll93:
	jpl i Lp105
	jpl i Lp96
	jpl i Lp106
Lp94:	.word _5ENTR
Lp95:	.word Lr30
Lp96:	.word _5ERET
Lp98:	.word Lv6
Lp99:	.word Lr29
Lp100:	.word Lv18
Lp101:	.word Lv5
Lp102:	.word Lr33
Lp105:	.word Lr34
Lp106:	.word _5LEAV
Lr40:			# ADDSAID
Ll104:
	copy ad1 sl dx
	jpl i Lp107
	.word 13
	saa 6
	swap cld sa dd
	ldt Lp108
	ldx ,b -126
	stf ,x 6
	jpl i Lp109
	jpl i Lp110
	ldf ,b -119
	ldx ,b -126
	stf ,x 6
	jpl i Lp111
	jpl i Lp110
	lda ,b -114
	aaa 1
	sta ,b -113
	stz ,b -112
	saa 1
	sta ,b -110
Ll100:
	lda ,b -113
	sub ,b -112
	sta ,b -111
	sat 57
	skp dt lst sa
	jmp Ll103
	copy st da
	sta ,b -111
Ll103:
Ll102:
	lda ,b -110
	ldx ,b -126
	sta ,x 6
	ldf ,b -122
	stf ,x 7
	ldf ,b -119
	stf ,x 10
	ldf ,b -116
	stf ,x 13
	lda ,b -112
	sta ,x 16
	lda ,b -111
	sta ,x 17
	jpl i Lp113
	jpl i Lp110
	stz ,b -110
	lda ,b -112
	add ,b -111
	sta ,b -112
	ldt ,b -113
	skp da lst st
	jmp Ll101
	jmp Ll100
Ll101:
	jpl i Lp115
Lp107:	.word _5ENTR
Lp108:	.word Lv6
Lp109:	.word _MN113
Lp110:	.word _5ERET
Lp111:	.word Lr37
Lp113:	.word Lr39
Lp115:	.word _5LEAV
Lr41:			# PAINTCHAT
Ll115:
	copy ad1 sl dx
	jpl i Lp116
	.word 10
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 19
	sta ,x 8
	saa 80
	sta ,x 9
	jpl i Lp117
	jpl i Lp118
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	saa 18
	sta ,x 8
	saa 79
	sta ,x 9
	jpl i Lp119
	jpl i Lp118
	sta ,b -117
	lda i Lp120
	aaa -17
	sub i Lp121
	sta ,b -121
	jap Ll106
	stz ,b -121
Ll106:
Ll105:
	lda i Lp120
	sub ,b -121
	sta ,b -120
	sat 17
	skp dt lst sa
	jmp Ll108
	copy st da
	sta ,b -120
Ll108:
Ll107:
	skp lst sa
	jmp Ll110
	stz ,b -122
	aaa -1
	sta ,b -116
	copy sa dt
	lda ,b -122
	skp dt gre sa
	jmp Ll114
Ll113:
	lda ,b -121
	add ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp126
	jpl i Lp118
	sta ,b -119
	mpy Lp127
	sta ,b -118
	saa 2
	add ,b -122
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	saa 77
	sta ,x 8
	lda ,b -118
	aaa 77
	aaa -1
	copy sa dd
	lda ,b -118
	ldt Lp128
	stf ,b -115
	ldf ,b -115
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp129
	stf ,x 12
	jpl i Lp130
	jpl i Lp118
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt ,b -116
	skp dx eql st
	jmp Ll113
Ll114:
Ll111:
Ll112:
Ll110:
Ll109:
	jpl i Lp131
	jpl i Lp118
	jpl i Lp132
Lp116:	.word _5ENTR
Lp117:	.word Lr26
Lp118:	.word _5ERET
Lp119:	.word _VTCREC
Lp120:	.word Lv2
Lp121:	.word Lv4
Lp126:	.word Lr35
Lp127:	.word 77
Lp128:	.word Lv1
Lp129:	.word Lt0
Lp130:	.word _BYTDIS
Lp131:	.word Lr27
Lp132:	.word _5LEAV
Lt0:
Lr42:			# DRAWSTATUS
Ll120:
	copy ad1 sl dx
	jpl i Lp133
	.word 5
	saa 6
	swap cld sa dd
	ldt Lp134
	ldx ,b -126
	stf ,x 6
	jpl i Lp135
	jpl i Lp136
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 3
	sta ,x 8
	saa 80
	sta ,x 9
	jpl i Lp137
	jpl i Lp136
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 2
	sta ,x 8
	saa 79
	sta ,x 9
	jpl i Lp138
	jpl i Lp136
	sta ,b -122
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	stz ,x 8
	saa 11
	swap cld sa dd
	ldt Lp139
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp140
	stf ,x 12
	jpl i Lp141
	jpl i Lp136
	jpl i Lp142
	jpl i Lp136
	sat 1
	skp da eql st
	jmp Ll117
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 15
	sta ,x 7
	stz ,x 8
	saa 5
	swap cld sa dd
	ldt Lp144
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp145
	stf ,x 12
	jpl i Lp141
	jpl i Lp136
Ll117:
Ll116:
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 26
	sta ,x 7
	saa 4
	sta ,x 8
	ldd i Lp146
	std ,x 9
	saa -1
	swap cld sa dd
	ldt Lp147
	stf ,x 11
	jpl i Lp148
	jpl i Lp136
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 31
	sta ,x 7
	stz ,x 8
	saa 3
	swap cld sa dd
	ldt Lp149
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp150
	stf ,x 12
	jpl i Lp141
	jpl i Lp136
	jpl i Lp151
	jpl i Lp136
	ldx ,b -126
	stz ,x 6
	sax 4
	lda ,x i Lp134
	ldx ,b -126
	sta ,x 7
	jpl i Lp155
	jpl i Lp156
	sax 0
	ldt Lp153
	lbyt
	sax 2
	ldt Lp154
	sbyt
	saa 3
	ldx ,b -126
	sta ,x 6
	sax 5
	lda ,x i Lp134
	ldx ,b -126
	sta ,x 7
	jmp Lk16
Lp133:	.word _5ENTR
Lp134:	.word Lv6
Lp135:	.word _MN113
Lp136:	.word _5ERET
Lp137:	.word Lr26
Lp138:	.word _VTCREC
Lp139:	.word Lv26
Lp140:	.word Lt1
Lp141:	.word _BYTDIS
Lp142:	.word Lr38
Lp144:	.word Lt2
Lp145:	.word Lt3
Lp146:	.word Lv27
Lp147:	.word Lt4
Lp148:	.word _INTDIS
Lp149:	.word Lt5
Lp150:	.word Lt6
Lp151:	.word Lr30
Lp152:	.word Lr29
Lp153:	.word Lv17
Lp154:	.word Lv5
Lk16:
	jpl i Lp152
	jpl i Lp136
	sax 0
	ldt Lp153
	lbyt
	sax 5
	ldt Lp154
	sbyt
	saa 6
	ldx ,b -126
	sta ,x 6
	sax 3
	lda ,x i Lp134
	ldx ,b -126
	sta ,x 7
	jpl i Lp152
	jpl i Lp136
	sax 0
	ldt Lp157
	lbyt
	sax 8
	ldt Lp154
	sbyt
	saa 9
	ldx ,b -126
	sta ,x 6
	sax 2
	lda ,x i Lp134
	ldx ,b -126
	sta ,x 7
	jpl i Lp152
	jpl i Lp136
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 64
	sta ,x 7
	saa 11
	sta ,x 8
	saa 10
	swap cld sa dd
	ldt Lp154
	stf ,b -120
	ldf ,b -120
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp158
	stf ,x 12
	jpl i Lp141
	jpl i Lp136
	lda i Lp160
	skp lst sa
	jmp Ll119
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 37
	sta ,x 7
	stz ,x 8
	saa 22
	swap cld sa dd
	ldt Lp162
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp163
	stf ,x 12
	jpl i Lp141
	jpl i Lp136
	jmp Ll118
Ll119:
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 37
	sta ,x 7
	stz ,x 8
	saa 22
	swap cld sa dd
	ldt Lp165
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp166
	stf ,x 12
	jpl i Lp141
	jpl i Lp136
Ll118:
	jpl i Lp167
	jpl i Lp136
	jpl i Lp168
Lp155:	.word Lr29
Lp156:	.word _5ERET
Lp157:	.word Lv18
Lp158:	.word Lt7
Lp160:	.word Lv4
Lp162:	.word Lt8
Lp163:	.word Lt9
Lp165:	.word Lt10
Lp166:	.word Lt11
Lp167:	.word Lr27
Lp168:	.word _5LEAV
Lt1:
Lt2:
	.word 0x4074
	.word 0x7275
	.word 0x6e6b
Lt3:
Lt4:
Lt5:
	.word 0x6865
	.word 0x7265
Lt6:
Lt7:
Lt8:
	.word 0x5343
	.word 0x524f
	.word 0x4c4c
	.word 0x4241
	.word 0x434b
	.word 0x202d
	.word 0x2050
	.word 0x4147
	.word 0x4520
	.word 0x444f
	.word 0x574e
	.word 0x2000
Lt9:
Lt10:
	.word 0x2f68
	.word 0x656c
	.word 0x7020
	.word 0x666f
	.word 0x7220
	.word 0x636f
	.word 0x6d6d
	.word 0x616e
	.word 0x6473
	.word 0x2020
	.word 0x2020
	.word 0x2000
Lt11:
Lr43:			# DRAWINPUT
Ll123:
	copy ad1 sl dx
	jpl i Lp169
	.word 4
	saa 21
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 4
	sta ,x 8
	saa 80
	sta ,x 9
	jpl i Lp170
	jpl i Lp171
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 2
	sta ,x 8
	saa 79
	sta ,x 9
	jpl i Lp172
	jpl i Lp171
	sta ,b -122
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	stz ,x 8
	saa 0
	swap cld sa dd
	ldt Lp173
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp174
	stf ,x 12
	jpl i Lp175
	jpl i Lp171
	lda i Lp176
	skp lst sa
	jmp Ll122
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 4
	sta ,x 7
	lda i Lp176
	sta ,x 8
	lda i Lp176
	aaa -1
	swap cld sa dd
	ldt Lp178
	stf ,b -121
	ldf ,b -121
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp179
	stf ,x 12
	jpl i Lp175
	jpl i Lp171
Ll122:
Ll121:
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 4
	add i Lp176
	sta ,x 7
	jpl i Lp180
	jpl i Lp171
	sta ,b -122
	jpl i Lp181
	jpl i Lp171
	jpl i Lp182
Lp169:	.word _5ENTR
Lp170:	.word Lr26
Lp171:	.word _5ERET
Lp172:	.word _VTCREC
Lp173:	.word Lt12
Lp174:	.word Lt13
Lp175:	.word _BYTDIS
Lp176:	.word Lv8
Lp178:	.word Lv7
Lp179:	.word Lt14
Lp180:	.word _VTPCUR
Lp181:	.word Lr27
Lp182:	.word _5LEAV
Lt12:
	.word 0x3e00
Lt13:
Lt14:
Lr44:			# DRAWBAR
Ll124:
	copy ad1 sl dx
	jpl i Lp183
	.word 0
	saa 21
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 4
	sta ,x 8
	saa 80
	sta ,x 9
	jpl i Lp184
	jpl i Lp185
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 4
	sta ,x 7
	stz ,x 8
	saa 60
	swap cld sa dd
	ldt Lp186
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp187
	stf ,x 12
	jpl i Lp188
	jpl i Lp185
	jpl i Lp189
	jpl i Lp185
	jpl i Lp190
Lp183:	.word _5ENTR
Lp184:	.word Lr26
Lp185:	.word _5ERET
Lp186:	.word Lt15
Lp187:	.word Lt16
Lp188:	.word _BYTDIS
Lp189:	.word Lr27
Lp190:	.word _5LEAV
Lt15:
	.word 0x3120
	.word 0x2373
	.word 0x696e
	.word 0x7472
	.word 0x616e
	.word 0x2d64
	.word 0x6576
	.word 0x2020
	.word 0x2032
	.word 0x2023
	.word 0x6f70
	.word 0x7320
	.word 0x3220
	.word 0x2020
	.word 0x3320
	.word 0x236e
	.word 0x642d
	.word 0x3530
	.word 0x3020
	.word 0x2020
	.word 0x3420
	.word 0x3d4b
	.word 0x4152
	.word 0x4920
	.word 0x312a
	.word 0x2020
	.word 0x2035
	.word 0x203d
	.word 0x5445
	.word 0x524a
	.word 0x4500
Lt16:
Lr45:			# DRAWALL
Ll125:
	copy ad1 sl dx
	jpl i Lp191
	.word 4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 24
	sta ,x 8
	saa 80
	sta ,x 9
	jpl i Lp192
	jpl i Lp193
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 24
	sta ,x 8
	saa 80
	sta ,x 9
	saa 9
	swap cld sa dd
	ldt Lp194
	stf ,x 10
	jpl i Lp195
	jpl i Lp209
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 1
	sta ,x 8
	saa 78
	sta ,x 9
	jpl i Lp196
	jpl i Lp209
	saa 21
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 1
	sta ,x 8
	saa 78
	sta ,x 9
	jpl i Lp196
	jpl i Lp209
	jpl i Lp197
	jpl i Lp209
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 4
	sta ,x 7
	stz ,x 8
	saa 11
	swap cld sa dd
	ldt Lp198
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp199
	stf ,x 12
	jpl i Lp200
	jpl i Lp209
	jpl i Lp201
	jpl i Lp209
	stz ,b -122
	ldx ,b -126
	stz ,x 6
	saa 13
	sta ,x 7
	saa 3
	swap cld sa dd
	ldt Lp202
	stf ,x 8
	jpl i Lp203
	jpl i Lp209
	add ,b -122
	sta ,b -122
	sax 0
	ldt Lp204
	lbyt
	ldx ,b -122
	ldt Lp205
	sbyt
	copy ad1 sx da
	sta ,b -122
	ldx ,b -126
	sta ,x 6
	saa 8
	sta ,x 7
	saa 3
	swap cld sa dd
	ldt Lp206
	stf ,x 8
	jpl i Lp203
	jpl i Lp209
	add ,b -122
	sta ,b -122
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 64
	sta ,x 7
	lda ,b -122
	sta ,x 8
	lda ,b -122
	aaa -1
	swap cld sa dd
	ldt Lp205
	stf ,b -121
	ldf ,b -121
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp207
	stf ,x 12
	jpl i Lp200
	jpl i Lp209
	jmp Lk20
Lp191:	.word _5ENTR
Lp192:	.word Lr26
Lp193:	.word _5ERET
Lp194:	.word Lt17
Lp195:	.word _FRAME
Lp196:	.word _FULLBAR
Lp197:	.word Lr27
Lp198:	.word Lt18
Lp199:	.word Lt19
Lp200:	.word _BYTDIS
Lp201:	.word Lr30
Lp202:	.word Lv24
Lp203:	.word Lr31
Lp204:	.word Lv20
Lp205:	.word Lv5
Lp206:	.word Lv25
Lp207:	.word Lt20
Lk20:
	jpl i Lp208
	jpl i Lp193
	jpl i Lp210
	jpl i Lp193
	jpl i Lp211
	jpl i Lp193
	jpl i Lp212
	jpl i Lp193
	jpl i Lp213
Lp208:	.word Lr42
Lp209:	.word _5ERET
Lp210:	.word Lr41
Lp211:	.word Lr44
Lp212:	.word Lr43
Lp213:	.word _5LEAV
Lt17:
	.word 0x5350
	.word 0x4143
	.word 0x452d
	.word 0x4649
	.word 0x4c4c
Lt18:
	.word 0x204e
	.word 0x4443
	.word 0x4841
	.word 0x5420
	.word 0x322e
	.word 0x3120
Lt19:
Lt20:
Lr46:			# ADDFAKE
Ll133:
	copy ad1 sl dx
	jpl i Lp214
	.word 1
	lda i Lp215
	aaa 1
	sta i Lp215
	ldt Lp216
	skp dt lst sa
	jmp Ll127
	stz i Lp215
Ll127:
Ll126:
	lda i Lp215
	.word 0154760
	sat 5
	rdiv st
	copy sd da
	sta ,b -122
	jaf Ll129
	saa 3
	swap cld sa dd
	ldt Lp219
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp220
	stf ,x 9
	saa 34
	swap cld sa dd
	ldt Lp221
	stf ,x 12
	jpl i Lp222
	jpl i Lp223
	jmp Ll128
Ll129:
	sat 1
	skp da eql st
	jmp Ll130
	saa 4
	swap cld sa dd
	ldt Lp226
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp227
	stf ,x 9
	saa 33
	swap cld sa dd
	ldt Lp228
	stf ,x 12
	jpl i Lp222
	jpl i Lp223
	jmp Ll128
Ll130:
	sat 2
	skp da eql st
	jmp Ll131
	saa 5
	swap cld sa dd
	ldt Lp230
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp231
	stf ,x 9
	saa 81
	swap cld sa dd
	ldt Lp232
	stf ,x 12
	jpl i Lp222
	jpl i Lp223
	jmp Ll128
Ll131:
	sat 3
	skp da eql st
	jmp Ll132
	saa 0
	swap cld sa dd
	ldt Lp234
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp235
	stf ,x 9
	saa 47
	swap cld sa dd
	ldt Lp236
	stf ,x 12
	jpl i Lp222
	jpl i Lp223
	jmp Ll128
Ll132:
	saa 4
	swap cld sa dd
	ldt Lp237
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp238
	stf ,x 9
	saa 44
	swap cld sa dd
	ldt Lp239
	stf ,x 12
	jpl i Lp222
	jpl i Lp223
Ll128:
	jpl i Lp240
Lp214:	.word _5ENTR
Lp215:	.word Lv15
Lp216:	.word 1000
Lp219:	.word Lt21
Lp220:	.word Lt22
Lp221:	.word Lt23
Lp222:	.word Lr40
Lp223:	.word _5ERET
Lp226:	.word Lt24
Lp227:	.word Lt25
Lp228:	.word Lt26
Lp230:	.word Lt27
Lp231:	.word Lt28
Lp232:	.word Lt29
Lp234:	.word Lt30
Lp235:	.word Lt31
Lp236:	.word Lt32
Lp237:	.word Lt33
Lp238:	.word Lt34
Lp239:	.word Lt35
Lp240:	.word _5LEAV
Lt21:
	.word 0x4b41
	.word 0x5249
Lt22:
	.word 0x4431
	.word 0x3032
Lt23:
	.word 0x7370
	.word 0x6f6f
	.word 0x6c65
	.word 0x7220
	.word 0x7175
	.word 0x6575
	.word 0x6520
	.word 0x6973
	.word 0x2073
	.word 0x7475
	.word 0x636b
	.word 0x206f
	.word 0x6e20
	.word 0x4c50
	.word 0x3220
	.word 0x6167
	.word 0x6169
	.word 0x6e00
Lt24:
	.word 0x5445
	.word 0x524a
	.word 0x4500
Lt25:
	.word 0x4431
	.word 0x3033
Lt26:
	.word 0x6920
	.word 0x6361
	.word 0x6e20
	.word 0x7265
	.word 0x7374
	.word 0x6172
	.word 0x7420
	.word 0x7468
	.word 0x6520
	.word 0x7370
	.word 0x6f6f
	.word 0x6c69
	.word 0x6e67
	.word 0x2070
	.word 0x726f
	.word 0x6772
	.word 0x616d
Lt27:
	.word 0x5349
	.word 0x4752
	.word 0x4944
Lt28:
	.word 0x4431
	.word 0x3033
Lt29:
	.word 0x7468
	.word 0x6520
	.word 0x4e44
	.word 0x2d35
	.word 0x3030
	.word 0x2070
	.word 0x726f
	.word 0x6365
	.word 0x7373
	.word 0x2074
	.word 0x6162
	.word 0x6c65
	.word 0x2069
	.word 0x7320
	.word 0x6174
	.word 0x2034
	.word 0x3820
	.word 0x6f66
	.word 0x2031
	.word 0x3531
	.word 0x2c20
	.word 0x7468
	.word 0x6520
	.word 0x636f
	.word 0x6e66
	.word 0x6967
	.word 0x7572
	.word 0x6564
	.word 0x206d
	.word 0x6178
	.word 0x696d
	.word 0x756d
	.word 0x2061
	.word 0x6e64
	.word 0x206e
	.word 0x6f74
	.word 0x2061
	.word 0x2063
	.word 0x6569
	.word 0x6c69
	.word 0x6e67
Lt30:
	.word 0x2a00
Lt31:
	.word 0x4431
	.word 0x3030
Lt32:
	.word 0x5445
	.word 0x524a
	.word 0x4540
	.word 0x464a
	.word 0x454c
	.word 0x4c20
	.word 0x6861
	.word 0x7320
	.word 0x6a6f
	.word 0x696e
	.word 0x6564
	.word 0x2028
	.word 0x7472
	.word 0x756e
	.word 0x6b20
	.word 0x4e4f
	.word 0x5244
	.word 0x2d46
	.word 0x4a45
	.word 0x4c4c
	.word 0x2c20
	.word 0x3120
	.word 0x686f
	.word 0x7029
Lt33:
	.word 0x424a
	.word 0x4f52
	.word 0x4e00
Lt34:
	.word 0x4431
	.word 0x3030
Lt35:
	.word 0x686f
	.word 0x6c64
	.word 0x206f
	.word 0x6e2c
	.word 0x2062
	.word 0x6174
	.word 0x6368
	.word 0x206a
	.word 0x6f62
	.word 0x206f
	.word 0x6e20
	.word 0x7072
	.word 0x6f63
	.word 0x6573
	.word 0x736f
	.word 0x7220
	.word 0x3320
	.word 0x756e
	.word 0x7469
	.word 0x6c20
	.word 0x3039
	.word 0x3a32
	.word 0x3000
Lr47:			# PAGEUP
Ll138:
	copy ad1 sl dx
	jpl i Lp241
	.word 1
	lda i Lp242
	aaa -17
	sta ,b -122
	jap Ll135
	stz ,b -122
Ll135:
Ll134:
	lda i Lp244
	aaa 17
	sta i Lp244
	ldt ,b -122
	skp dt lst sa
	jmp Ll137
	copy st da
	sta i Lp244
Ll137:
Ll136:
	jpl i Lp246
	jpl i Lp247
	jpl i Lp248
	jpl i Lp247
	jpl i Lp249
	jpl i Lp247
	jpl i Lp250
	jpl i Lp247
	jpl i Lp251
Lp241:	.word _5ENTR
Lp242:	.word Lv2
Lp244:	.word Lv4
Lp246:	.word Lr41
Lp247:	.word _5ERET
Lp248:	.word Lr42
Lp249:	.word Lr43
Lp250:	.word Lr28
Lp251:	.word _5LEAV
Lr48:			# PAGEDOWN
Ll141:
	copy ad1 sl dx
	jpl i Lp252
	.word 0
	lda i Lp253
	aaa -17
	sta i Lp253
	jap Ll140
	stz i Lp253
Ll140:
Ll139:
	jpl i Lp255
	jpl i Lp256
	jpl i Lp257
	jpl i Lp256
	jpl i Lp258
	jpl i Lp256
	jpl i Lp259
	jpl i Lp256
	jpl i Lp260
Lp252:	.word _5ENTR
Lp253:	.word Lv4
Lp255:	.word Lr41
Lp256:	.word _5ERET
Lp257:	.word Lr42
Lp258:	.word Lr43
Lp259:	.word Lr28
Lp260:	.word _5LEAV
Lr49:			# TYPEDIS
Ll156:
	copy ad1 sl dx
	jpl i Lp261
	.word 9
	lda ,b -120
	aaa 1
	sta ,b -118
	ldt i Lp262
	skp da ueq st
	jmp Ll143
	saa 0
	jpl i Lp264
Ll143:
Ll142:
	lda ,b -118
	jaf Ll145
	saa 0
	jpl i Lp264
Ll145:
Ll144:
	stz ,b -117
	lda ,b -118
	aaa -1
	sta ,b -114
	copy sa dt
	lda ,b -117
	skp dt gre sa
	jmp Ll149
Ll148:
	ldx ,b -117
	ldt Lp267
	lbyt
	sta ,b -116
	ldt ,b -122
	lbyt
	sta ,b -115
	lda ,b -116
	sat 97
	skp da gre st
	jmp Ll151
	sat 122
	skp dt gre sa
	jmp Ll151
	aaa -32
	sta ,b -116
Ll151:
Ll150:
	lda ,b -115
	sat 97
	skp da gre st
	jmp Ll153
	sat 122
	skp dt gre sa
	jmp Ll153
	aaa -32
	sta ,b -115
Ll153:
Ll152:
	copy sa dt
	lda ,b -116
	skp da ueq st
	jmp Ll155
	saa 0
	jpl i Lp264
Ll155:
Ll154:
	copy ad1 sx da
	sta ,b -117
	ldt ,b -114
	skp dx eql st
	jmp Ll148
Ll149:
Ll146:
Ll147:
	saa 1
	jpl i Lp264
Lp261:	.word _5ENTR
Lp262:	.word Lv8
Lp264:	.word _5LEAV
Lp267:	.word Lv7
Lr50:			# POLLKEY
Ll159:
	copy ad1 sl dx
	jpl i Lp271
	.word 8
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp272
	jpl i Lp273
	sta ,b -121
	skp gre sa
	jmp Ll158
	saa 0
	jpl i Lp275
Ll158:
Ll157:
	saa 1
	sta ,b -118
	saa 2
	sta ,b -117
	saa 3
	sta ,b -116
	stz ,b -120
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	lda ,b -116
	sta ,x 9
	jpl i Lp276
	jpl i Lp273
	sta ,b -115
	ldx ,b -126
	lda ,x 8
	sta ,b -120
	lda ,b -115
	sta ,b -119
	lda ,b -120
	jpl i Lp275
Lp271:	.word _5ENTR
Lp272:	.word _MON66
Lp273:	.word _5ERET
Lp275:	.word _5LEAV
Lp276:	.word _VTINBT
	.space 8
	.globl _MAINUI
	.stabs "_MAINUI",0x2a,0,0,0
_MAINUI:
	sax 0
	jpl i Lp277
	.word 10
	.word Lv0
	.word 1201
	.word 0
	.word 0
	jpl i Lp278
	jpl i Lp279
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp280
	jpl i Lp279
	.word 0154760
	std i Lp281
	copy sd dt
	copy sa dl
	ldd Lp282
	rand st dd
	rand sl da
	std i Lp283
	saa 1
	sta ,b -122
	ldd i Lp281
	copy sd dt
	copy sa dl
	ldd Lp284
	rand st dd
	rand sl da
	skp da ueq
	skp dd eql
	jmp Ll161
	stz ,b -122
Ll161:
Ll160:
	ldd i Lp281
	copy sd dt
	copy sa dl
	ldd Lp286
	rand st dd
	rand sl da
	skp da ueq
	skp dd eql
	jmp Ll163
	stz ,b -122
Ll163:
Ll162:
	lda ,b -122
	skp da ueq
	jmp i Lp288
	saa 1
	ldx ,b -126
	sta ,x 6
	saa -1
	sta ,x 7
	saa 127
	swap cld sa dd
	ldt Lp289
	stf ,x 8
	jpl i Lp290
	jpl i Lp279
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp291
	jpl i Lp279
Ll166:
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp292
	jpl i Lp279
	sta ,b -120
	skp lst sa
	jmp Ll167
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp294
	jpl i Lp279
	sta ,b -120
	jmp Ll166
Ll167:
	saa 1
	sta ,b -118
Ll170:
	jpl i Lp295
	jpl i Lp279
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	sat 24
	skp dx eql st
	jmp Ll170
Ll171:
Ll168:
Ll169:
	jpl i Lp296
	jpl i Lp279
	jpl i Lp297
	jpl i Lp279
	jpl i Lp298
	jpl i Lp279
	std i Lp299
Ll172:
	jpl i Lp300
	jpl i Lp279
	sta ,b -121
	jaf Ll175
	jpl i Lp298
	jpl i Lp279
	std i Lp302
	ldd i Lp299
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp302
	radd st dd
	radd adc sl da
	std ,b -117
	ldd i Lp303
	copy sd dt
	copy sa dl
	ldd ,b -117
	skp dl gre sa
	jmp Ll199
	skp da ueq sl
	skp dd mgre st
	jmp Ll177
Ll199:
	ldd i Lp302
	std i Lp299
	jpl i Lp295
	jpl i Lp279
	lda i Lp305
	jmp Lk27
Lp277:	.word _5INIT
Lp278:	.word _BLANKSC
Lp279:	.word _5ERET
Lp280:	.word _MON16
Lp281:	.word Lv22
Lp282:	.word 0
	.word 255
Lp283:	.word Lv23
Lp284:	.word 0
	.word 16384
Lp286:	.word 0
	.word 2048
Lp288:	.word Ll165
Lp289:	.word Lv21
Lp290:	.word _MON3
Lp291:	.word _MON71
Lp292:	.word _MON66
Lp294:	.word _MON1
Lp295:	.word Lr46
Lp296:	.word Lr45
Lp297:	.word Lr28
Lp298:	.word _MON11
Lp299:	.word Lv12
Lp300:	.word Lr50
Lp302:	.word Lv13
Lp303:	.word Lv14
Lp305:	.word Lv4
Lk27:
	jaf Ll179
	jpl i Lp307
	jpl i Lp279
Ll179:
Ll178:
	jpl i Lp309
	jpl i Lp279
	jpl i Lp310
	jpl i Lp279
	jpl i Lp297
	jpl i Lp279
Ll177:
Ll176:
	saa 5
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	jpl i Lp312
	jpl i Lp279
	jmp i Lp313
Ll175:
	ldt Lp314
	skp da eql st
	jmp Ll180
	jpl i Lp316
	jpl i Lp279
	jmp i Lp313
Ll180:
	ldt Lp317
	skp da eql st
	jmp Ll181
	jpl i Lp319
	jpl i Lp279
	jmp Ll174
Ll181:
	sat 27
	skp da eql st
	jmp Ll182
	jmp Ll183
	jmp Ll174
Ll182:
	sat 13
	skp da eql st
	jmp Ll184
	lda i Lp323
	skp lst sa
	jmp Ll186
	saa 4
	swap cld sa dd
	ldt Lp325
	ldx ,b -126
	stf ,x 6
	jpl i Lp326
	jpl i Lp279
	jaf Ll200
	saa 4
	swap cld sa dd
	ldt Lp328
	ldx ,b -126
	stf ,x 6
	jpl i Lp326
	jpl i Lp279
	jaz Ll188
Ll200:
	jmp Ll183
Ll188:
Ll187:
	saa 3
	swap cld sa dd
	ldt Lp330
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp331
	stf ,x 9
	lda i Lp323
	aaa -1
	swap cld sa dd
	ldt Lp332
	stf ,b -115
	ldf ,b -115
	stf ,x 12
	jpl i Lp333
	jpl i Lp279
	stz i Lp323
	stz i Lp305
	jpl i Lp307
	jpl i Lp279
	jpl i Lp309
	jpl i Lp279
	jpl i Lp310
	jpl i Lp279
	jpl i Lp297
	jpl i Lp279
Ll186:
Ll185:
	jmp Ll174
Ll184:
	sat 8
	skp da ueq st
	jmp Ll201
	sat 127
	skp da eql st
	jmp Ll189
Ll201:
	lda i Lp323
	skp lst sa
	jmp Ll191
	aaa -1
	sta i Lp323
	jpl i Lp310
	jpl i Lp279
	jpl i Lp297
	jpl i Lp279
Ll191:
Ll190:
	jmp Ll174
Ll189:
	sat 32
	skp da gre st
	jmp Ll192
	sat 127
	skp da lst st
	jmp Ll192
	lda i Lp323
	sat 76
	skp da lst st
	jmp Ll194
	lda ,b -121
	ldx i Lp323
	ldt Lp332
	sbyt
	copy ad1 sx da
	sta i Lp323
Ll194:
Ll193:
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk28
Lp307:	.word Lr41
Lp309:	.word Lr42
Lp310:	.word Lr43
Lp312:	.word _MN104
Lp313:	.word Ll174
Lp314:	.word 201
Lp316:	.word Lr47
Lp317:	.word 197
Lp319:	.word Lr48
Lp323:	.word Lv8
Lp325:	.word Lt36
Lp326:	.word Lr49
Lp328:	.word Lt37
Lp330:	.word Lv24
Lp331:	.word Lv25
Lp332:	.word Lv7
Lp333:	.word Lr40
Lk28:
	jpl i Lp339
	jpl i Lp340
	sta ,b -119
	skp gre sa
	jmp Ll196
	jpl i Lp310
	jpl i Lp340
	jpl i Lp343
	jpl i Lp340
Ll196:
Ll195:
Ll192:
Ll174:
	jmp i Lp344
Ll173:
Ll165:
Ll164:
Ll183:
	lda ,b -122
	jaz Ll198
	jpl i Lp346
	jpl i Lp340
	saa 1
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 127
	swap cld sa dd
	ldt Lp347
	stf ,x 8
	jpl i Lp348
	jpl i Lp340
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp349
	jpl i Lp340
	jpl i Lp350
	jpl i Lp340
	jmp Ll197
Ll198:
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp349
	jpl i Lp340
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp352
	stf ,x 7
	saa 31
	swap cld sa dd
	ldt Lp353
	stf ,x 10
	jpl i Lp354
	jpl i Lp340
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp355
	stf ,x 7
	saa 50
	swap cld sa dd
	ldt Lp356
	stf ,x 10
	jpl i Lp354
	jpl i Lp340
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp357
	stf ,x 7
	saa 40
	swap cld sa dd
	ldt Lp358
	stf ,x 10
	jpl i Lp354
	jpl i Lp340
Ll197:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp359
	stf ,x 7
	saa 20
	swap cld sa dd
	ldt Lp360
	stf ,x 10
	jpl i Lp354
	jpl i Lp340
	jpl i Lp361
Lp339:	.word _MON66
Lp340:	.word _5ERET
Lp343:	.word Lr28
Lp344:	.word Ll172
Lp346:	.word _BLANKSC
Lp347:	.word Lv21
Lp348:	.word _MON3
Lp349:	.word _MON72
Lp350:	.word _RESETSC
Lp352:	.word Lt38
Lp353:	.word Lt39
Lp354:	.word _5UTBY
Lp355:	.word Lt40
Lp356:	.word Lt41
Lp357:	.word Lt42
Lp358:	.word Lt43
Lp359:	.word Lt44
Lp360:	.word Lt45
Lp361:	.word _5QUIT
Lt36:
	.word 0x2f65
	.word 0x7869
	.word 0x7400
Lt37:
	.word 0x2f71
	.word 0x7569
	.word 0x7400
Lt38:
	.word 0x414c
Lt39:
	.word 0x4348
	.word 0x4154
	.word 0x5549
	.word 0x206e
	.word 0x6565
	.word 0x6473
	.word 0x2061
	.word 0x2073
	.word 0x6372
	.word 0x6565
	.word 0x6e20
	.word 0x7465
	.word 0x726d
	.word 0x696e
	.word 0x616c
	.word 0x2e24
Lt40:
	.word 0x414c
Lt41:
	.word 0x4354
	.word 0x5954
	.word 0x5020
	.word 0x7361
	.word 0x7973
	.word 0x2074
	.word 0x6869
	.word 0x7320
	.word 0x6c69
	.word 0x6e65
	.word 0x2069
	.word 0x7320
	.word 0x6861
	.word 0x7264
	.word 0x636f
	.word 0x7079
	.word 0x2c20
	.word 0x6f72
	.word 0x2068
	.word 0x6173
	.word 0x206e
	.word 0x6f20
	.word 0x6375
	.word 0x7273
	.word 0x6f72
	.word 0x2400
Lt42:
	.word 0x414c
Lt43:
	.word 0x706f
	.word 0x7369
	.word 0x7469
	.word 0x6f6e
	.word 0x696e
	.word 0x6720
	.word 0x2d20
	.word 0x736f
	.word 0x206e
	.word 0x6f74
	.word 0x6869
	.word 0x6e67
	.word 0x2068
	.word 0x6173
	.word 0x2062
	.word 0x6565
	.word 0x6e20
	.word 0x6472
	.word 0x6177
	.word 0x6e2e
	.word 0x2400
Lt44:
	.word 0x414c
Lt45:
	.word 0x2d20
	.word 0x4558
	.word 0x4954
	.word 0x2066
	.word 0x726f
	.word 0x6d20
	.word 0x4348
	.word 0x4154
	.word 0x5549
	.word 0x202d
	.word 0x2400
