# module CHATARR: ND-100 code for nd100-as, written by plancc
	.text
Lr30:			# UIARRIVEDINNER
Ll46:
	copy ad1 sl dx
	jpl i Lp0
	.word 6
	lda i Lp1
	jaf Ll1
	saa 0
	jpl i Lp3
Ll1:
Ll0:
	lda Lp4
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	jpl i Lp6
	jpl i Lp7
	sta ,b -120
	lda Lp4
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	jpl i Lp8
	jpl i Lp7
	sta ,b -119
	aaa 2
	aaa 1
	ldt i Lp9
	skp dt lst sa
	jmp Ll3
	saa 1
	jpl i Lp3
Ll3:
Ll2:
	lda Lp4
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	jpl i Lp11
	jpl i Lp7
	sta ,b -118
	lda Lp4
	swap cld sa dd
	ldt Lp5
	ldx ,b -126
	stf ,x 6
	jpl i Lp12
	jpl i Lp7
	sta ,b -117
	lda ,b -120
	ldt i Lp13
	skp da eql st
	jmp Ll5
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	lda ,b -117
	sta ,x 8
	lda ,b -118
	sta ,x 9
	jpl i Lp15
	jpl i Lp7
	saa 1
	jpl i Lp3
Ll5:
Ll4:
	lda ,b -120
	ldt i Lp16
	skp da eql st
	jmp Ll7
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	lda ,b -117
	sta ,x 8
	lda ,b -118
	sta ,x 9
	jpl i Lp15
	jpl i Lp7
	saa 1
	jpl i Lp3
Ll7:
Ll6:
	lda ,b -120
	ldt i Lp18
	skp da eql st
	jmp Ll9
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp20
	jpl i Lp7
	sta ,b -121
	skp lst sa
	jmp Ll11
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	lda ,b -119
	sta ,x 8
	lda ,b -117
	sta ,x 9
	lda ,b -118
	sta ,x 10
	jpl i Lp22
	jpl i Lp7
	jmp Ll10
Ll11:
	jpl i Lp24
	jpl i Lp7
	saa 1
	swap cld sa dd
	ldt Lp25
	ldx ,b -126
	stf ,x 6
	jpl i Lp26
	jpl i Lp7
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp27
	jpl i Lp7
	saa 1
	jmp Lk0
Lp0:	.word _5ENTR
Lp1:	.word _SCREENO
Lp3:	.word _5LEAV
Lp4:	.word 255
Lp5:	.word _INBUF
Lp6:	.word _CMKIND
Lp7:	.word _5ERET
Lp8:	.word _CMNMLEN
Lp9:	.word _READLEN
Lp11:	.word _CMTXLEN
Lp12:	.word _CMTXAT
Lp13:	.word _KSAID
Lp15:	.word _UISAID
Lp16:	.word _KHIST
Lp18:	.word _KDIRGOT
Lp20:	.word _WINFOR
Lp22:	.word _PUTINWI
Lp24:	.word _UICLEAR
Lp25:	.word Lt0
Lp26:	.word _UIWORD
Lp27:	.word _UIFROM
Lk0:
	swap cld sa dd
	ldt Lp28
	ldx ,b -126
	stf ,x 6
	jpl i Lp26
	jpl i Lp7
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp27
	jpl i Lp7
	jpl i Lp32
	jpl i Lp7
Ll10:
	saa 1
	jpl i Lp3
Ll9:
Ll8:
	lda ,b -120
	ldt i Lp34
	skp da eql st
	jmp Ll13
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp20
	jpl i Lp7
	sta ,b -121
	skp lst sa
	jmp Ll15
	ldx ,b -126
	sta ,x 6
	jpl i Lp38
	jpl i Lp7
	jmp Ll14
Ll15:
	jpl i Lp24
	jpl i Lp7
	saa 7
	swap cld sa dd
	ldt Lp41
	ldx ,b -126
	stf ,x 6
	jpl i Lp26
	jpl i Lp7
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp27
	jpl i Lp7
	jpl i Lp32
	jpl i Lp7
Ll14:
	saa 1
	jpl i Lp3
Ll13:
Ll12:
	lda ,b -120
	ldt i Lp42
	skp da eql st
	jmp Ll17
	jpl i Lp24
	jpl i Lp7
	saa 11
	swap cld sa dd
	ldt Lp44
	ldx ,b -126
	stf ,x 6
	jpl i Lp26
	jpl i Lp7
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp27
	jpl i Lp7
	saa 1
	swap cld sa dd
	ldt Lp45
	ldx ,b -126
	stf ,x 6
	jpl i Lp26
	jpl i Lp7
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp27
	jpl i Lp7
	jpl i Lp32
	jpl i Lp7
	saa 1
	jpl i Lp3
Ll17:
Ll16:
	lda ,b -120
	ldt i Lp46
	skp da eql st
	jmp Ll19
	ldd i Lp48
	rinc dd
	radd adc da
	std i Lp48
	jpl i Lp24
	jpl i Lp7
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp27
	jpl i Lp7
	saa 10
	swap cld sa dd
	ldt Lp49
	ldx ,b -126
	stf ,x 6
	jpl i Lp26
	jpl i Lp30
	jpl i Lp32
	jpl i Lp30
	saa 1
	jpl i Lp33
Ll19:
Ll18:
	lda ,b -120
	ldt i Lp50
	jmp Lk1
Lp28:	.word Lt1
Lp30:	.word _5ERET
Lp32:	.word _UINOTIC
Lp33:	.word _5LEAV
Lp34:	.word _KDIRSEN
Lp38:	.word _PUTSENT
Lp41:	.word Lt2
Lp42:	.word _KDIRBAD
Lp44:	.word Lt3
Lp45:	.word Lt4
Lp46:	.word _KJOINED
Lp48:	.word _HERECOU
Lp49:	.word Lt5
Lp50:	.word _KLEFT
Lk1:
	skp da eql st
	jmp Ll21
	ldd i Lp48
	skp gre sa
	jmp Ll47
	skp da ueq
	skp mlst sd
	jmp Ll23
Ll47:
	sat -1
	copy cm1 dl
	radd st dd
	radd adc sl da
	std i Lp48
Ll23:
Ll22:
	jpl i Lp53
	jpl i Lp30
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp55
	jpl i Lp30
	saa 8
	swap cld sa dd
	ldt Lp56
	ldx ,b -126
	stf ,x 6
	jpl i Lp57
	jpl i Lp30
	jpl i Lp32
	jpl i Lp30
	saa 1
	jpl i Lp33
Ll21:
Ll20:
	lda ,b -120
	ldt i Lp60
	skp da eql st
	jmp Ll25
	jpl i Lp53
	jpl i Lp30
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp55
	jpl i Lp30
	saa 7
	swap cld sa dd
	ldt Lp62
	ldx ,b -126
	stf ,x 6
	jpl i Lp57
	jpl i Lp30
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp55
	jpl i Lp30
	jpl i Lp32
	jpl i Lp30
	saa 1
	jpl i Lp33
Ll25:
Ll24:
	lda ,b -120
	ldt i Lp63
	skp da eql st
	jmp Ll27
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp65
	jpl i Lp30
	lda i Lp66
	jaz Ll29
	stz i Lp66
	lda ,b -118
	skp lst sa
	jmp Ll31
	saa 8
	swap cld sa dd
	ldt Lp69
	ldx ,b -126
	stf ,x 6
	lda ,b -117
	sta ,x 9
	lda ,b -118
	sta ,x 10
	jpl i Lp70
	jpl i Lp30
	jmp Ll30
Ll31:
	jpl i Lp72
	jpl i Lp30
	saa 8
	swap cld sa dd
	ldt Lp73
	ldx ,b -126
	stf ,x 6
	jpl i Lp74
	jpl i Lp30
	saa 0
	swap cld sa dd
	ldt Lp75
	ldx ,b -126
	stf ,x 6
	jpl i Lp74
	jpl i Lp30
	saa 9
	swap cld sa dd
	ldt Lp76
	ldx ,b -126
	stf ,x 6
	jpl i Lp74
	jpl i Lp54
	jpl i Lp77
	jpl i Lp54
Ll30:
	saa 1
	jpl i Lp59
Ll29:
Ll28:
	jpl i Lp53
	jpl i Lp54
	saa 6
	swap cld sa dd
	jmp Lk2
Lp53:	.word _UICLEAR
Lp54:	.word _5ERET
Lp55:	.word _UIFROM
Lp56:	.word Lt6
Lp57:	.word _UIWORD
Lp59:	.word _5LEAV
Lp60:	.word _KRENOK
Lp62:	.word Lt7
Lp63:	.word _KTOPIC
Lp65:	.word _SETTOPI
Lp66:	.word _ASKEDTO
Lp69:	.word Lt8
Lp70:	.word _PANELAN
Lp72:	.word _PANELCL
Lp73:	.word Lt9
Lp74:	.word _PANELAD
Lp75:	.word Lt10
Lp76:	.word Lt11
Lp77:	.word _DRAWPAN
Lk2:
	ldt Lp78
	ldx ,b -126
	stf ,x 6
	jpl i Lp57
	jpl i Lp54
	lda ,b -118
	skp lst sa
	jmp Ll33
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp55
	jpl i Lp54
	jmp Ll32
Ll33:
	saa 7
	swap cld sa dd
	ldt Lp84
	ldx ,b -126
	stf ,x 6
	jpl i Lp57
	jpl i Lp54
Ll32:
	jpl i Lp85
	jpl i Lp54
	saa 1
	jpl i Lp59
Ll27:
Ll26:
	lda ,b -120
	ldt i Lp87
	skp da eql st
	jmp Ll35
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp89
	jpl i Lp54
	.word 0154760
	std i Lp90
	lda i Lp91
	jaz Ll37
	stz i Lp91
	saa 10
	swap cld sa dd
	ldt Lp93
	ldx ,b -126
	stf ,x 6
	lda ,b -117
	sta ,x 9
	lda ,b -118
	sta ,x 10
	jpl i Lp70
	jpl i Lp54
Ll37:
Ll36:
	saa 1
	jpl i Lp59
Ll35:
Ll34:
	lda ,b -120
	ldt i Lp95
	skp da eql st
	jmp Ll39
	stz i Lp91
	saa 20
	swap cld sa dd
	ldt Lp97
	ldx ,b -126
	stf ,x 6
	lda ,b -117
	sta ,x 9
	lda ,b -118
	sta ,x 10
	jpl i Lp70
	jpl i Lp54
	saa 1
	jpl i Lp59
Ll39:
Ll38:
	lda ,b -120
	ldt i Lp98
	skp da eql st
	jmp Ll41
	saa 4
	swap cld sa dd
	ldt Lp100
	ldx ,b -126
	stf ,x 6
	lda ,b -117
	sta ,x 9
	lda ,b -118
	sta ,x 10
	jpl i Lp70
	jpl i Lp54
	saa 1
	jpl i Lp59
Ll41:
Ll40:
	lda ,b -120
	ldt i Lp101
	skp da eql st
	jmp Ll43
	saa 11
	swap cld sa dd
	ldt Lp103
	ldx ,b -126
	stf ,x 6
	lda ,b -117
	sta ,x 9
	lda ,b -118
	sta ,x 10
	jpl i Lp70
	jpl i Lp54
	saa 1
	jpl i Lp59
Ll43:
Ll42:
	lda ,b -120
	ldt i Lp104
	skp da eql st
	jmp Ll45
	jpl i Lp106
	jpl i Lp109
	saa 8
	swap cld sa dd
	ldt Lp107
	ldx ,b -126
	stf ,x 6
	jpl i Lp79
	jpl i Lp109
	lda ,b -117
	ldx ,b -126
	jmp Lk3
Lp78:	.word Lt12
Lp79:	.word _UIWORD
Lp80:	.word _5ERET
Lp84:	.word Lt13
Lp85:	.word _UINOTIC
Lp87:	.word _KWHO
Lp89:	.word _COUNTNA
Lp90:	.word _HERECOU
Lp91:	.word _ASKEDWH
Lp93:	.word Lt14
Lp95:	.word _KALLWHO
Lp97:	.word Lt15
Lp98:	.word _KROOMS
Lp100:	.word Lt16
Lp101:	.word _KMAP
Lp103:	.word Lt17
Lp104:	.word _KREJECT
Lp106:	.word _UICLEAR
Lp107:	.word Lt18
Lk3:
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp108
	jpl i Lp80
	jpl i Lp85
	jpl i Lp80
	saa 1
	jpl i Lp111
Ll45:
Ll44:
	saa 0
	jpl i Lp111
Lp108:	.word _UIFROM
Lp109:	.word _5ERET
Lp111:	.word _5LEAV
Lt0:
	.word 0x2a28
Lt1:
	.word 0x2920
Lt2:
	.word 0x7365
	.word 0x6e74
	.word 0x2074
	.word 0x6f20
Lt3:
	.word 0x4e4f
	.word 0x5420
	.word 0x7365
	.word 0x6e74
	.word 0x2074
	.word 0x6f20
Lt4:
	.word 0x3a20
Lt5:
	.word 0x2068
	.word 0x6173
	.word 0x206a
	.word 0x6f69
	.word 0x6e65
	.word 0x6400
Lt6:
	.word 0x2068
	.word 0x6173
	.word 0x206c
	.word 0x6566
	.word 0x7400
Lt7:
	.word 0x2069
	.word 0x7320
	.word 0x6e6f
	.word 0x7720
Lt8:
	.word 0x7468
	.word 0x6520
	.word 0x746f
	.word 0x7069
	.word 0x6300
Lt9:
	.word 0x7468
	.word 0x6520
	.word 0x746f
	.word 0x7069
	.word 0x6300
Lt10:
	.word 0x2000
Lt11:
	.word 0x2020
	.word 0x6e6f
	.word 0x6e65
	.word 0x2073
	.word 0x6574
Lt12:
	.word 0x746f
	.word 0x7069
	.word 0x633a
	.word 0x2000
Lt13:
	.word 0x6e6f
	.word 0x6e65
	.word 0x2073
	.word 0x6574
Lt14:
	.word 0x7768
	.word 0x6f20
	.word 0x6973
	.word 0x2068
	.word 0x6572
	.word 0x6500
Lt15:
	.word 0x6576
	.word 0x6572
	.word 0x7962
	.word 0x6f64
	.word 0x792c
	.word 0x2065
	.word 0x7665
	.word 0x7279
	.word 0x2072
	.word 0x6f6f
	.word 0x6d00
Lt16:
	.word 0x726f
	.word 0x6f6d
	.word 0x7300
Lt17:
	.word 0x7468
	.word 0x6520
	.word 0x6d61
	.word 0x6368
	.word 0x696e
	.word 0x6573
Lt18:
	.word 0x7265
	.word 0x6675
	.word 0x7365
	.word 0x643a
	.word 0x2000
Lr31:			# UIARRIVED
Ll54:
	copy ad1 sl dx
	jpl i Lp112
	.word 6
	lda Lp113
	swap cld sa dd
	ldt Lp114
	ldx ,b -126
	stf ,x 6
	jpl i Lp115
	jpl i Lp116
	sta ,b -118
	lda i Lp117
	sta ,b -121
	lda ,b -118
	ldt i Lp118
	skp da ueq st
	jmp Ll55
	ldt i Lp120
	skp da eql st
	jmp Ll49
Ll55:
	jpl i Lp122
	jpl i Lp116
	sta ,b -117
	jpl i Lp123
Ll49:
Ll48:
	lda ,b -121
	sat 1
	skp da eql st
	jmp Ll51
	jpl i Lp122
	jpl i Lp116
	sta ,b -117
	jpl i Lp123
Ll51:
Ll50:
	jpl i Lp125
	jpl i Lp116
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp126
	jpl i Lp116
	lda i Lp127
	sta ,b -120
	jpl i Lp122
	jpl i Lp116
	sta ,b -117
	lda i Lp127
	sub ,b -120
	sta ,b -119
	jpl i Lp125
	jpl i Lp116
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	jpl i Lp126
	jpl i Lp116
	lda ,b -119
	skp lst sa
	jmp Ll53
	sax 1
	add ,x i Lp129
	sax 1
	sta ,x i Lp129
Ll53:
Ll52:
	lda ,b -117
	jpl i Lp123
Lp112:	.word _5ENTR
Lp113:	.word 255
Lp114:	.word _INBUF
Lp115:	.word _CMKIND
Lp116:	.word _5ERET
Lp117:	.word _CURWIN
Lp118:	.word _KDIRGOT
Lp120:	.word _KDIRSEN
Lp122:	.word Lr30
Lp123:	.word _5LEAV
Lp125:	.word _WINSAVE
Lp126:	.word _WINUSE
Lp127:	.word _CACHECO
Lp129:	.word _WINUNRE
	.globl _SHOWARR
_SHOWARR:
Lr32:			# SHOWARRIVED
Ll220:
	copy ad1 sl dx
	jpl i Lp130
	.word 9
	jpl i Lp131
	jpl i Lp132
	jaz Ll57
	jpl i Lp134
Ll57:
Ll56:
	lda Lp135
	swap cld sa dd
	ldt Lp136
	ldx ,b -126
	stf ,x 6
	jpl i Lp137
	jpl i Lp132
	sta ,b -122
	lda Lp135
	swap cld sa dd
	ldt Lp136
	ldx ,b -126
	stf ,x 6
	jpl i Lp138
	jpl i Lp132
	sta ,b -121
	aaa 2
	aaa 1
	ldt i Lp139
	skp dt lst sa
	jmp Ll59
	jpl i Lp134
Ll59:
Ll58:
	lda Lp135
	swap cld sa dd
	ldt Lp136
	ldx ,b -126
	stf ,x 6
	jpl i Lp141
	jpl i Lp132
	sta ,b -120
	lda Lp135
	swap cld sa dd
	ldt Lp136
	ldx ,b -126
	stf ,x 6
	jpl i Lp142
	jpl i Lp132
	sta ,b -119
	add ,b -120
	ldt i Lp139
	skp dt lst sa
	jmp Ll61
	jpl i Lp134
Ll61:
Ll60:
	lda ,b -122
	ldt i Lp144
	skp da eql st
	jmp i Lp145
	ldd i Lp146
	std i Lp147
	saa 1
	sta i Lp148
	lda ,b -120
	skp lst sa
	jmp Ll65
	sta i Lp150
	sat 16
	skp dt lst sa
	jmp Ll67
	saa 16
	sta i Lp150
Ll67:
Ll66:
	saa 1
	sta ,b -118
	ldt i Lp150
	skp dt gre sa
	jmp Ll71
Ll70:
	lda ,b -119
	add ,b -118
	aaa -1
	ldx ,b -118
	aax -1
	stx ,b -114
	copy sa dx
	ldt Lp136
	lbyt
	ldx ,b -114
	ldt Lp153
	sbyt
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt i Lp150
	skp dx eql st
	jmp Ll70
Ll71:
Ll68:
Ll69:
	lda i Lp154
	jaz Ll73
	jpl i Lp156
	jpl i Lp132
	jpl i Lp157
	jpl i Lp132
Ll73:
Ll72:
Ll65:
Ll64:
	lda i Lp154
	jaz Ll75
	lda i Lp159
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	jpl i Lp160
	jpl i Lp132
	sta ,b -117
	ldx ,b -126
	sta ,x 6
	jpl i Lp161
	jpl i Lp132
Ll75:
Ll74:
	lda i Lp154
	jaz Ll77
	jpl i Lp163
	jpl i Lp132
	jaf Ll79
	jpl i Lp165
	jpl i Lp132
	jpl i Lp156
	jpl i Lp132
	jmp Lk6
Lp130:	.word _5ENTR
Lp131:	.word Lr31
Lp132:	.word _5ERET
Lp134:	.word _5LEAV
Lp135:	.word 255
Lp136:	.word _INBUF
Lp137:	.word _CMKIND
Lp138:	.word _CMNMLEN
Lp139:	.word _READLEN
Lp141:	.word _CMTXLEN
Lp142:	.word _CMTXAT
Lp144:	.word _KWELCOM
Lp145:	.word Ll63
Lp146:	.word _SENDERM
Lp147:	.word _SERVERM
Lp148:	.word _JOINED
Lp150:	.word _LENMYMA
Lp153:	.word _MYMACHI
Lp154:	.word _SCREENO
Lp156:	.word _DRAWALL
Lp157:	.word _FLUSH
Lp159:	.word _KWHO
Lp160:	.word _BUILDOW
Lp161:	.word _SENDTOS
Lp163:	.word _ANNOUNC
Lp165:	.word _CACHECL
Lk6:
	jpl i Lp157
	jpl i Lp132
Ll79:
Ll78:
	jmp Ll76
Ll77:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp169
	stf ,x 7
	saa 7
	swap cld sa dd
	ldt Lp170
	stf ,x 10
	jpl i Lp171
	jpl i Lp132
	jpl i Lp172
	jpl i Lp132
	lda i Lp150
	skp lst sa
	jmp Ll81
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp174
	stf ,x 7
	saa 3
	swap cld sa dd
	ldt Lp175
	stf ,x 10
	jpl i Lp171
	jpl i Lp132
	saa 1
	sta ,b -118
	ldt i Lp150
	skp dt gre sa
	jmp Ll85
Ll84:
	ldx ,b -118
	aax -1
	ldt Lp153
	lbyt
	sax 0
	ldt Lp177
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp178
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp177
	stf ,x 10
	jpl i Lp171
	jpl i Lp132
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt i Lp150
	skp dx eql st
	jmp Ll84
Ll85:
Ll82:
Ll83:
Ll81:
Ll80:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp179
	stf ,x 7
	saa 19
	swap cld sa dd
	ldt Lp180
	stf ,x 10
	jpl i Lp171
	jpl i Lp132
Ll76:
	jpl i Lp134
Ll63:
Ll62:
	lda ,b -122
	ldt i Lp182
	skp da eql st
	jmp Ll87
	lda ,b -120
	ldt i Lp184
	skp da eql st
	jmp Ll89
	saa 1
	sta ,b -116
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll93
Ll92:
	lda ,b -119
	add ,b -118
	aaa -1
	ldx ,b -118
	aax -1
	stx ,b -114
	copy sa dx
	ldt Lp136
	lbyt
	ldx ,b -114
	ldt Lp187
	sta ,b -114
	lbyt
	copy sa dt
	lda ,b -114
	skp da ueq st
	jmp Ll95
	stz ,b -116
Ll95:
Ll94:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll92
Ll93:
Ll90:
Ll91:
	lda ,b -116
	jaz Ll97
	lda ,b -121
	sta ,b -115
	ldt i Lp190
	jmp Lk7
Lp169:	.word Lt19
Lp170:	.word Lt20
Lp171:	.word _5UTBY
Lp172:	.word _SHOWMYN
Lp174:	.word Lt21
Lp175:	.word Lt22
Lp177:	.word _ONECHAR
Lp178:	.word Lt23
Lp179:	.word Lt24
Lp180:	.word Lt25
Lp182:	.word _KRENOK
Lp184:	.word _LENMYNA
Lp187:	.word _MYNAME
Lp190:	.word _MAXNAME
Lk7:
	skp dt lst sa
	jmp Ll99
	copy st da
	sta ,b -115
Ll99:
Ll98:
	saa 1
	sta ,b -118
	ldt ,b -115
	skp dt gre sa
	jmp Ll103
Ll102:
	saa 2
	add ,b -118
	aaa -1
	ldx ,b -118
	aax -1
	stx ,b -114
	copy sa dx
	ldt Lp193
	lbyt
	ldx ,b -114
	ldt Lp187
	sbyt
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -115
	skp dx eql st
	jmp Ll102
Ll103:
Ll100:
Ll101:
	lda ,b -115
	sta i Lp184
	jpl i Lp194
	jpl i Lp195
Ll97:
Ll96:
Ll89:
Ll88:
	jpl i Lp196
Ll87:
Ll86:
	lda ,b -122
	ldt i Lp197
	skp da eql st
	jmp Ll105
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp199
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp200
	stf ,x 10
	jpl i Lp171
	jpl i Lp195
	jpl i Lp202
	jpl i Lp195
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp203
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp204
	stf ,x 10
	jpl i Lp171
	jpl i Lp195
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll109
Ll108:
	lda ,b -119
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp193
	lbyt
	sax 0
	ldt Lp177
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp206
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp177
	stf ,x 10
	jpl i Lp171
	jpl i Lp195
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll108
Ll109:
Ll106:
Ll107:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp207
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp208
	stf ,x 10
	jpl i Lp171
	jpl i Lp195
	jpl i Lp196
Ll105:
Ll104:
	lda ,b -122
	ldt i Lp209
	skp da eql st
	jmp i Lp210
	lda ,b -119
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp211
	jpl i Lp195
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk8
Lp193:	.word _INBUF
Lp194:	.word _WRITECN
Lp195:	.word _5ERET
Lp196:	.word _5LEAV
Lp197:	.word _KWHO
Lp199:	.word Lt26
Lp200:	.word Lt27
Lp202:	.word _SHOWROO
Lp203:	.word Lt28
Lp204:	.word Lt29
Lp206:	.word Lt30
Lp207:	.word Lt31
Lp208:	.word Lt32
Lp209:	.word _KTOPIC
Lp210:	.word Ll111
Lp211:	.word _SETTOPI
Lk8:
	saa 3
	swap cld sa dd
	ldt Lp212
	stf ,x 7
	saa 12
	swap cld sa dd
	ldt Lp213
	stf ,x 10
	jpl i Lp214
	jpl i Lp195
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll115
Ll114:
	saa 2
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp193
	lbyt
	sax 0
	ldt Lp217
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp218
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp217
	stf ,x 10
	jpl i Lp214
	jpl i Lp195
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll114
Ll115:
Ll112:
Ll113:
	lda ,b -120
	jaf Ll117
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp220
	stf ,x 7
	saa 17
	swap cld sa dd
	ldt Lp221
	stf ,x 10
	jpl i Lp214
	jpl i Lp195
	jpl i Lp196
Ll117:
Ll116:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp223
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp224
	stf ,x 10
	jpl i Lp214
	jpl i Lp195
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll121
Ll120:
	lda ,b -119
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp193
	lbyt
	sax 0
	ldt Lp217
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp226
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp217
	stf ,x 10
	jpl i Lp214
	jpl i Lp195
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll120
Ll121:
Ll118:
Ll119:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp227
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp228
	stf ,x 10
	jpl i Lp214
	jpl i Lp215
	jpl i Lp222
Ll111:
Ll110:
	lda ,b -122
	ldt i Lp229
	skp da eql st
	jmp Ll123
	lda ,b -120
	jmp Lk9
Lp212:	.word Lt33
Lp213:	.word Lt34
Lp214:	.word _5UTBY
Lp215:	.word _5ERET
Lp217:	.word _ONECHAR
Lp218:	.word Lt35
Lp220:	.word Lt36
Lp221:	.word Lt37
Lp222:	.word _5LEAV
Lp223:	.word Lt38
Lp224:	.word Lt39
Lp226:	.word Lt40
Lp227:	.word Lt41
Lp228:	.word Lt42
Lp229:	.word _KALLWHO
Lk9:
	jaf Ll125
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp232
	stf ,x 7
	saa 28
	swap cld sa dd
	ldt Lp233
	stf ,x 10
	jpl i Lp214
	jpl i Lp215
	jpl i Lp222
Ll125:
Ll124:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp237
	stf ,x 7
	saa 15
	swap cld sa dd
	ldt Lp238
	stf ,x 10
	jpl i Lp214
	jpl i Lp215
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll129
Ll128:
	lda ,b -119
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp240
	lbyt
	sax 0
	ldt Lp217
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp241
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp217
	stf ,x 10
	jpl i Lp214
	jpl i Lp215
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll128
Ll129:
Ll126:
Ll127:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp242
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp243
	stf ,x 10
	jpl i Lp214
	jpl i Lp215
	jpl i Lp222
Ll123:
Ll122:
	lda ,b -122
	ldt i Lp244
	skp da eql st
	jmp Ll131
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp246
	stf ,x 7
	saa 2
	swap cld sa dd
	ldt Lp247
	stf ,x 10
	jpl i Lp214
	jpl i Lp215
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll135
Ll134:
	saa 2
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp240
	lbyt
	sax 0
	ldt Lp217
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp249
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp217
	stf ,x 10
	jpl i Lp234
	jpl i Lp235
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	jmp Lk10
Lp232:	.word Lt43
Lp233:	.word Lt44
Lp234:	.word _5UTBY
Lp235:	.word _5ERET
Lp237:	.word Lt45
Lp238:	.word Lt46
Lp240:	.word _INBUF
Lp241:	.word Lt47
Lp242:	.word Lt48
Lp243:	.word Lt49
Lp244:	.word _KHIST
Lp246:	.word Lt50
Lp247:	.word Lt51
Lp249:	.word Lt52
Lp250:	.word _ONECHAR
Lk10:
	skp dx eql st
	jmp Ll134
Ll135:
Ll132:
Ll133:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp251
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp252
	stf ,x 10
	jpl i Lp234
	jpl i Lp235
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll139
Ll138:
	lda ,b -119
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp240
	lbyt
	sax 0
	ldt Lp250
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp256
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp250
	stf ,x 10
	jpl i Lp234
	jpl i Lp235
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll138
Ll139:
Ll136:
Ll137:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp257
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp258
	stf ,x 10
	jpl i Lp234
	jpl i Lp235
	jpl i Lp259
Ll131:
Ll130:
	lda ,b -122
	ldt i Lp260
	skp da eql st
	jmp Ll141
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp262
	stf ,x 7
	saa 10
	swap cld sa dd
	ldt Lp263
	stf ,x 10
	jpl i Lp234
	jpl i Lp235
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll145
Ll144:
	lda ,b -119
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp240
	lbyt
	sax 0
	ldt Lp250
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp265
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp250
	stf ,x 10
	jpl i Lp234
	jpl i Lp235
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll144
Ll145:
Ll142:
Ll143:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp266
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp267
	stf ,x 10
	jpl i Lp253
	jpl i Lp254
	jpl i Lp259
Ll141:
Ll140:
	lda ,b -122
	ldt i Lp268
	skp da eql st
	jmp Ll147
	saa 1
	jmp Lk11
Lp251:	.word Lt53
Lp252:	.word Lt54
Lp253:	.word _5UTBY
Lp254:	.word _5ERET
Lp256:	.word Lt55
Lp257:	.word Lt56
Lp258:	.word Lt57
Lp259:	.word _5LEAV
Lp260:	.word _KMAP
Lp262:	.word Lt58
Lp263:	.word Lt59
Lp265:	.word Lt60
Lp266:	.word Lt61
Lp267:	.word Lt62
Lp268:	.word _KROOMS
Lk11:
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp270
	stf ,x 7
	saa 12
	swap cld sa dd
	ldt Lp271
	stf ,x 10
	jpl i Lp253
	jpl i Lp254
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll151
Ll150:
	lda ,b -119
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp275
	lbyt
	sax 0
	ldt Lp276
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp277
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp276
	stf ,x 10
	jpl i Lp253
	jpl i Lp254
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll150
Ll151:
Ll148:
Ll149:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp278
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp279
	stf ,x 10
	jpl i Lp253
	jpl i Lp254
	jpl i Lp259
Ll147:
Ll146:
	lda ,b -122
	ldt i Lp281
	skp da eql st
	jmp i Lp282
	lda i Lp283
	jaf Ll155
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp285
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp286
	stf ,x 10
	jpl i Lp253
	jpl i Lp254
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll159
Ll158:
	saa 2
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp275
	lbyt
	sax 0
	ldt Lp276
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp288
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp276
	stf ,x 10
	jpl i Lp253
	jpl i Lp254
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll158
Ll159:
Ll156:
Ll157:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp289
	stf ,x 7
	saa 36
	swap cld sa dd
	ldt Lp290
	stf ,x 10
	jpl i Lp272
	jpl i Lp273
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk12
Lp270:	.word Lt63
Lp271:	.word Lt64
Lp272:	.word _5UTBY
Lp273:	.word _5ERET
Lp275:	.word _INBUF
Lp276:	.word _ONECHAR
Lp277:	.word Lt65
Lp278:	.word Lt66
Lp279:	.word Lt67
Lp281:	.word _KREJECT
Lp282:	.word Ll153
Lp283:	.word _USERCHO
Lp285:	.word Lt68
Lp286:	.word Lt69
Lp288:	.word Lt70
Lp289:	.word Lt71
Lp290:	.word Lt72
Lk12:
	saa 3
	swap cld sa dd
	ldt Lp291
	stf ,x 7
	saa 38
	swap cld sa dd
	ldt Lp292
	stf ,x 10
	jpl i Lp272
	jpl i Lp273
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp295
	stf ,x 7
	saa 13
	swap cld sa dd
	ldt Lp296
	stf ,x 10
	jpl i Lp272
	jpl i Lp273
	jpl i Lp297
Ll155:
Ll154:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp298
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp299
	stf ,x 10
	jpl i Lp272
	jpl i Lp273
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp300
	stf ,x 7
	saa 14
	swap cld sa dd
	ldt Lp301
	stf ,x 10
	jpl i Lp272
	jpl i Lp273
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll163
Ll162:
	saa 2
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp275
	lbyt
	sax 0
	ldt Lp276
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp303
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp276
	stf ,x 10
	jpl i Lp272
	jpl i Lp273
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll162
Ll163:
Ll160:
Ll161:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp304
	stf ,x 7
	saa 2
	swap cld sa dd
	ldt Lp305
	stf ,x 10
	jpl i Lp272
	jpl i Lp273
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll167
Ll166:
	lda ,b -119
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp275
	lbyt
	sax 0
	ldt Lp276
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp307
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp308
	stf ,x 10
	jpl i Lp293
	jpl i Lp294
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	jmp Lk13
Lp291:	.word Lt73
Lp292:	.word Lt74
Lp293:	.word _5UTBY
Lp294:	.word _5ERET
Lp295:	.word Lt75
Lp296:	.word Lt76
Lp297:	.word _5LEAV
Lp298:	.word Lt77
Lp299:	.word Lt78
Lp300:	.word Lt79
Lp301:	.word Lt80
Lp303:	.word Lt81
Lp304:	.word Lt82
Lp305:	.word Lt83
Lp307:	.word Lt84
Lp308:	.word _ONECHAR
Lk13:
	ldt ,b -120
	skp dx eql st
	jmp Ll166
Ll167:
Ll164:
Ll165:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp309
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp310
	stf ,x 10
	jpl i Lp293
	jpl i Lp294
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp313
	stf ,x 7
	saa 32
	swap cld sa dd
	ldt Lp314
	stf ,x 10
	jpl i Lp293
	jpl i Lp294
	jpl i Lp297
Ll153:
Ll152:
	lda ,b -122
	ldt i Lp316
	skp da eql st
	jmp Ll169
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp318
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp319
	stf ,x 10
	jpl i Lp293
	jpl i Lp294
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll173
Ll172:
	saa 2
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp321
	lbyt
	sax 0
	ldt Lp308
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp322
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp308
	stf ,x 10
	jpl i Lp293
	jpl i Lp294
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll172
Ll173:
Ll170:
Ll171:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp323
	stf ,x 7
	saa 7
	swap cld sa dd
	ldt Lp324
	stf ,x 10
	jpl i Lp293
	jpl i Lp294
	jpl i Lp297
Ll169:
Ll168:
	lda ,b -122
	ldt i Lp325
	skp da eql st
	jmp Ll175
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp327
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp328
	stf ,x 10
	jpl i Lp293
	jpl i Lp294
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll179
Ll178:
	saa 2
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp321
	lbyt
	sax 0
	ldt Lp308
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp330
	stf ,x 7
	jmp Lk14
Lp309:	.word Lt85
Lp310:	.word Lt86
Lp313:	.word Lt87
Lp314:	.word Lt88
Lp316:	.word _KJOINED
Lp318:	.word Lt89
Lp319:	.word Lt90
Lp321:	.word _INBUF
Lp322:	.word Lt91
Lp323:	.word Lt92
Lp324:	.word Lt93
Lp325:	.word _KLEFT
Lp327:	.word Lt94
Lp328:	.word Lt95
Lp330:	.word Lt96
Lk14:
	saa 0
	swap cld sa dd
	ldt Lp331
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll178
Ll179:
Ll176:
Ll177:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp334
	stf ,x 7
	saa 5
	swap cld sa dd
	ldt Lp335
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	jpl i Lp336
Ll175:
Ll174:
	lda ,b -122
	ldt i Lp337
	skp da eql st
	jmp i Lp338
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp339
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp340
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp341
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp342
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll185
Ll184:
	saa 2
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp321
	lbyt
	sax 0
	ldt Lp331
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp344
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp331
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll184
Ll185:
Ll182:
Ll183:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp345
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp346
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll189
Ll188:
	lda ,b -119
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp321
	lbyt
	sax 0
	ldt Lp331
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp348
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp331
	jmp Lk15
Lp331:	.word _ONECHAR
Lp332:	.word _5UTBY
Lp333:	.word _5ERET
Lp334:	.word Lt97
Lp335:	.word Lt98
Lp336:	.word _5LEAV
Lp337:	.word _KDIRGOT
Lp338:	.word Ll181
Lp339:	.word Lt99
Lp340:	.word Lt100
Lp341:	.word Lt101
Lp342:	.word Lt102
Lp344:	.word Lt103
Lp345:	.word Lt104
Lp346:	.word Lt105
Lp348:	.word Lt106
Lk15:
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll188
Ll189:
Ll186:
Ll187:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp351
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp352
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	jpl i Lp336
Ll181:
Ll180:
	lda ,b -122
	ldt i Lp354
	skp da eql st
	jmp Ll191
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp356
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp357
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp358
	stf ,x 7
	saa 8
	swap cld sa dd
	ldt Lp359
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll195
Ll194:
	saa 2
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp361
	lbyt
	sax 0
	ldt Lp331
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp362
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp331
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll194
Ll195:
Ll192:
Ll193:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp363
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp364
	stf ,x 10
	jpl i Lp332
	jpl i Lp333
	jpl i Lp336
Ll191:
Ll190:
	lda ,b -122
	ldt i Lp365
	skp da eql st
	jmp i Lp366
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp367
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp368
	stf ,x 10
	jpl i Lp349
	jpl i Lp350
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp369
	stf ,x 7
	saa 11
	jmp Lk16
Lp349:	.word _5UTBY
Lp350:	.word _5ERET
Lp351:	.word Lt107
Lp352:	.word Lt108
Lp354:	.word _KDIRSEN
Lp356:	.word Lt109
Lp357:	.word Lt110
Lp358:	.word Lt111
Lp359:	.word Lt112
Lp361:	.word _INBUF
Lp362:	.word Lt113
Lp363:	.word Lt114
Lp364:	.word Lt115
Lp365:	.word _KDIRBAD
Lp366:	.word Ll197
Lp367:	.word Lt116
Lp368:	.word Lt117
Lp369:	.word Lt118
Lk16:
	swap cld sa dd
	ldt Lp370
	stf ,x 10
	jpl i Lp349
	jpl i Lp350
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll201
Ll200:
	saa 2
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp361
	lbyt
	sax 0
	ldt Lp374
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp375
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp374
	stf ,x 10
	jpl i Lp349
	jpl i Lp350
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll200
Ll201:
Ll198:
Ll199:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp376
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp377
	stf ,x 10
	jpl i Lp349
	jpl i Lp350
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll205
Ll204:
	lda ,b -119
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp361
	lbyt
	sax 0
	ldt Lp374
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp379
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp374
	stf ,x 10
	jpl i Lp349
	jpl i Lp350
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll204
Ll205:
Ll202:
Ll203:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp380
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp381
	stf ,x 10
	jpl i Lp349
	jpl i Lp350
	jpl i Lp382
Ll197:
Ll196:
	lda ,b -122
	ldt i Lp383
	skp da eql st
	jmp Ll207
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp385
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp386
	stf ,x 10
	jpl i Lp371
	jpl i Lp372
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll211
Ll210:
	saa 2
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp388
	jmp Lk17
Lp370:	.word Lt119
Lp371:	.word _5UTBY
Lp372:	.word _5ERET
Lp374:	.word _ONECHAR
Lp375:	.word Lt120
Lp376:	.word Lt121
Lp377:	.word Lt122
Lp379:	.word Lt123
Lp380:	.word Lt124
Lp381:	.word Lt125
Lp382:	.word _5LEAV
Lp383:	.word _KSAID
Lp385:	.word Lt126
Lp386:	.word Lt127
Lp388:	.word _INBUF
Lk17:
	lbyt
	sax 0
	ldt Lp374
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp389
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp374
	stf ,x 10
	jpl i Lp371
	jpl i Lp372
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll210
Ll211:
Ll208:
Ll209:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp392
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp393
	stf ,x 10
	jpl i Lp371
	jpl i Lp372
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll215
Ll214:
	lda ,b -119
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp388
	lbyt
	sax 0
	ldt Lp374
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp395
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp374
	stf ,x 10
	jpl i Lp371
	jpl i Lp372
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll214
Ll215:
Ll212:
Ll213:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp396
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp397
	stf ,x 10
	jpl i Lp371
	jpl i Lp372
	jpl i Lp382
Ll207:
Ll206:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp399
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp400
	stf ,x 10
	jpl i Lp371
	jpl i Lp372
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp401
	stf ,x 7
	saa 22
	swap cld sa dd
	ldt Lp402
	stf ,x 10
	jpl i Lp371
	jpl i Lp372
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp403
	stf ,x 7
	lda ,b -122
	.word 0154760
	std ,x 10
	jpl i Lp413
	jpl i Lp408
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp405
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp406
	stf ,x 10
	jmp Lk18
Lp389:	.word Lt128
Lp391:	.word _5ERET
Lp392:	.word Lt129
Lp393:	.word Lt130
Lp395:	.word Lt131
Lp396:	.word Lt132
Lp397:	.word Lt133
Lp399:	.word Lt134
Lp400:	.word Lt135
Lp401:	.word Lt136
Lp402:	.word Lt137
Lp403:	.word Lt138
Lp404:	.word _5UTI4
Lp405:	.word Lt139
Lp406:	.word Lt140
Lk18:
	jpl i Lp407
	jpl i Lp391
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp409
	stf ,x 7
	saa 11
	swap cld sa dd
	ldt Lp410
	stf ,x 10
	jpl i Lp407
	jpl i Lp391
	stz ,b -118
Ll218:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp411
	stf ,x 7
	ldx ,b -118
	ldt Lp412
	lbyt
	swap cld sa dd
	ldx ,b -126
	std ,x 10
	jpl i Lp404
	jpl i Lp391
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	sat 5
	skp dx eql st
	jmp Ll218
Ll219:
Ll216:
Ll217:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp414
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp415
	stf ,x 10
	jpl i Lp407
	jpl i Lp391
	jpl i Lp416
Lp407:	.word _5UTBY
Lp408:	.word _5ERET
Lp409:	.word Lt141
Lp410:	.word Lt142
Lp411:	.word Lt143
Lp412:	.word _INBUF
Lp413:	.word _5UTI4
Lp414:	.word Lt144
Lp415:	.word Lt145
Lp416:	.word _5LEAV
Lt19:
	.word 0x414c
	.word 0x3800
Lt20:
	.word 0x796f
	.word 0x7520
	.word 0x6172
	.word 0x6520
Lt21:
	.word 0x414c
Lt22:
	.word 0x206f
	.word 0x6e20
Lt23:
	.word 0x414c
	.word 0x3100
Lt24:
	.word 0x414c
	.word 0x3230
Lt25:
	.word 0x2020
	.word 0x282f
	.word 0x6e69
	.word 0x636b
	.word 0x2074
	.word 0x6f20
	.word 0x6368
	.word 0x616e
	.word 0x6765
	.word 0x2924
Lt26:
	.word 0x414c
	.word 0x3130
Lt27:
	.word 0x2443
	.word 0x4841
	.word 0x543a
	.word 0x2069
	.word 0x6e20
Lt28:
	.word 0x414c
	.word 0x3200
Lt29:
	.word 0x3a20
Lt30:
	.word 0x414c
	.word 0x3100
Lt31:
	.word 0x414c
	.word 0x3100
Lt32:
	.word 0x2400
Lt33:
	.word 0x414c
	.word 0x3133
Lt34:
	.word 0x2443
	.word 0x4841
	.word 0x543a
	.word 0x2074
	.word 0x6f70
	.word 0x6963
	.word 0x2000
Lt35:
	.word 0x414c
	.word 0x3100
Lt36:
	.word 0x414c
	.word 0x3138
Lt37:
	.word 0x2068
	.word 0x6173
	.word 0x206e
	.word 0x6f20
	.word 0x746f
	.word 0x7069
	.word 0x6320
	.word 0x7965
	.word 0x7424
Lt38:
	.word 0x414c
	.word 0x3200
Lt39:
	.word 0x3a20
Lt40:
	.word 0x414c
	.word 0x3100
Lt41:
	.word 0x414c
	.word 0x3100
Lt42:
	.word 0x2400
Lt43:
	.word 0x414c
	.word 0x3239
Lt44:
	.word 0x2443
	.word 0x4841
	.word 0x543a
	.word 0x206e
	.word 0x6f62
	.word 0x6f64
	.word 0x7920
	.word 0x6973
	.word 0x2069
	.word 0x6e20
	.word 0x616e
	.word 0x7920
	.word 0x726f
	.word 0x6f6d
	.word 0x2400
Lt45:
	.word 0x414c
	.word 0x3136
Lt46:
	.word 0x2443
	.word 0x4841
	.word 0x543a
	.word 0x2065
	.word 0x7665
	.word 0x7279
	.word 0x6f6e
	.word 0x6520
Lt47:
	.word 0x414c
	.word 0x3100
Lt48:
	.word 0x414c
	.word 0x3100
Lt49:
	.word 0x2400
Lt50:
	.word 0x414c
	.word 0x3300
Lt51:
	.word 0x247c
	.word 0x2000
Lt52:
	.word 0x414c
	.word 0x3100
Lt53:
	.word 0x414c
	.word 0x3200
Lt54:
	.word 0x3a20
Lt55:
	.word 0x414c
	.word 0x3100
Lt56:
	.word 0x414c
	.word 0x3100
Lt57:
	.word 0x2400
Lt58:
	.word 0x414c
	.word 0x3131
Lt59:
	.word 0x2443
	.word 0x4841
	.word 0x543a
	.word 0x206d
	.word 0x6170
	.word 0x2000
Lt60:
	.word 0x414c
	.word 0x3100
Lt61:
	.word 0x414c
	.word 0x3100
Lt62:
	.word 0x2400
Lt63:
	.word 0x414c
	.word 0x3133
Lt64:
	.word 0x2443
	.word 0x4841
	.word 0x543a
	.word 0x2072
	.word 0x6f6f
	.word 0x6d73
	.word 0x2000
Lt65:
	.word 0x414c
	.word 0x3100
Lt66:
	.word 0x414c
	.word 0x3100
Lt67:
	.word 0x2400
Lt68:
	.word 0x414c
	.word 0x3100
Lt69:
	.word 0x2400
Lt70:
	.word 0x414c
	.word 0x3100
Lt71:
	.word 0x414c
	.word 0x3337
Lt72:
	.word 0x2069
	.word 0x7320
	.word 0x616c
	.word 0x7265
	.word 0x6164
	.word 0x7920
	.word 0x696e
	.word 0x2074
	.word 0x6865
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x6672
	.word 0x6f6d
	.word 0x2061
	.word 0x6e6f
	.word 0x7468
	.word 0x6572
	.word 0x2400
Lt73:
	.word 0x414c
	.word 0x3339
Lt74:
	.word 0x7465
	.word 0x726d
	.word 0x696e
	.word 0x616c
	.word 0x202d
	.word 0x2075
	.word 0x7365
	.word 0x202f
	.word 0x6e69
	.word 0x636b
	.word 0x203c
	.word 0x6e61
	.word 0x6d65
	.word 0x3e20
	.word 0x746f
	.word 0x206a
	.word 0x6f69
	.word 0x6e20
	.word 0x6173
	.word 0x2400
Lt75:
	.word 0x414c
	.word 0x3134
Lt76:
	.word 0x736f
	.word 0x6d65
	.word 0x626f
	.word 0x6479
	.word 0x2065
	.word 0x6c73
	.word 0x6524
Lt77:
	.word 0x414c
	.word 0x3100
Lt78:
	.word 0x2400
Lt79:
	.word 0x414c
	.word 0x3135
Lt80:
	.word 0x6361
	.word 0x6e6e
	.word 0x6f74
	.word 0x206a
	.word 0x6f69
	.word 0x6e20
	.word 0x6173
	.word 0x2000
Lt81:
	.word 0x414c
	.word 0x3100
Lt82:
	.word 0x414c
	.word 0x3300
Lt83:
	.word 0x202d
	.word 0x2000
Lt84:
	.word 0x414c
	.word 0x3100
Lt85:
	.word 0x414c
	.word 0x3100
Lt86:
	.word 0x2400
Lt87:
	.word 0x414c
	.word 0x3333
Lt88:
	.word 0x7573
	.word 0x6520
	.word 0x2f6e
	.word 0x6963
	.word 0x6b20
	.word 0x3c6e
	.word 0x616d
	.word 0x653e
	.word 0x2074
	.word 0x6f20
	.word 0x7069
	.word 0x636b
	.word 0x2061
	.word 0x6e6f
	.word 0x7468
	.word 0x6572
	.word 0x2400
Lt89:
	.word 0x414c
	.word 0x3100
Lt90:
	.word 0x2400
Lt91:
	.word 0x414c
	.word 0x3100
Lt92:
	.word 0x414c
	.word 0x3800
Lt93:
	.word 0x206a
	.word 0x6f69
	.word 0x6e65
	.word 0x6424
Lt94:
	.word 0x414c
	.word 0x3100
Lt95:
	.word 0x2400
Lt96:
	.word 0x414c
	.word 0x3100
Lt97:
	.word 0x414c
	.word 0x3600
Lt98:
	.word 0x206c
	.word 0x6566
	.word 0x7424
Lt99:
	.word 0x414c
	.word 0x3100
Lt100:
	.word 0x2400
Lt101:
	.word 0x414c
	.word 0x3200
Lt102:
	.word 0x2a28
Lt103:
	.word 0x414c
	.word 0x3100
Lt104:
	.word 0x414c
	.word 0x3200
Lt105:
	.word 0x2920
Lt106:
	.word 0x414c
	.word 0x3100
Lt107:
	.word 0x414c
	.word 0x3100
Lt108:
	.word 0x2400
Lt109:
	.word 0x414c
	.word 0x3100
Lt110:
	.word 0x2400
Lt111:
	.word 0x414c
Lt112:
	.word 0x7365
	.word 0x6e74
	.word 0x2074
	.word 0x6f3a
	.word 0x2000
Lt113:
	.word 0x414c
	.word 0x3100
Lt114:
	.word 0x414c
	.word 0x3100
Lt115:
	.word 0x2400
Lt116:
	.word 0x414c
	.word 0x3100
Lt117:
	.word 0x2400
Lt118:
	.word 0x414c
Lt119:
	.word 0x6e6f
	.word 0x7420
	.word 0x7365
	.word 0x6e74
	.word 0x2074
	.word 0x6f20
Lt120:
	.word 0x414c
	.word 0x3100
Lt121:
	.word 0x414c
	.word 0x3200
Lt122:
	.word 0x3a20
Lt123:
	.word 0x414c
	.word 0x3100
Lt124:
	.word 0x414c
	.word 0x3100
Lt125:
	.word 0x2400
Lt126:
	.word 0x414c
	.word 0x3100
Lt127:
	.word 0x2400
Lt128:
	.word 0x414c
	.word 0x3100
Lt129:
	.word 0x414c
	.word 0x3200
Lt130:
	.word 0x3a20
Lt131:
	.word 0x414c
	.word 0x3100
Lt132:
	.word 0x414c
	.word 0x3100
Lt133:
	.word 0x2400
Lt134:
	.word 0x414c
	.word 0x3100
Lt135:
	.word 0x2400
Lt136:
	.word 0x414c
	.word 0x3233
Lt137:
	.word 0x756e
	.word 0x6b6e
	.word 0x6f77
	.word 0x6e20
	.word 0x6d65
	.word 0x7373
	.word 0x6167
	.word 0x6520
	.word 0x6b69
	.word 0x6e64
	.word 0x3a20
	.word 0x2400
Lt138:
	.word 0x4936
Lt139:
	.word 0x414c
	.word 0x3100
Lt140:
	.word 0x2400
Lt141:
	.word 0x414c
	.word 0x3132
Lt142:
	.word 0x6669
	.word 0x7273
	.word 0x7420
	.word 0x7369
	.word 0x783a
	.word 0x2024
Lt143:
	.word 0x4935
Lt144:
	.word 0x414c
	.word 0x3100
Lt145:
	.word 0x2400
