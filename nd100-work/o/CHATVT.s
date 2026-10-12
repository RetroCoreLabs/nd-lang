# module CHATVT: ND-100 code for nd100-as, written by plancc
	.text
Lv11:			# STACK
	.space 1001
Lv12:			# TSTIN
	.space 128
Lv13:			# NMANNA
	.word 0x414e
	.word 0x4e41
Lv14:			# NMBERT
	.word 0x4245
	.word 0x5254
Lv15:			# NMCARL
	.word 0x4341
	.word 0x524c
Lv16:			# RMLOBBY
	.word 0x4c4f
	.word 0x4242
	.word 0x5900
Lv17:			# RMDEN
	.word 0x4445
	.word 0x4e00
Lv18:			# TXTRED
	.word 0x7265
	.word 0x6472
	.word 0x6564
	.word 0x7265
	.word 0x6400
Lv19:			# TXTBLUE
	.word 0x626c
	.word 0x7565
	.word 0x626c
	.word 0x7565
Lv20:			# TXTGREEN
	.word 0x6772
	.word 0x6565
	.word 0x6e00
Lv21:			# ZBYTE
	.word 0x5a00
Lv22:			# MYMAGIC
	.space 2
Lv23:			# RCVST
	.space 1
Lv24:			# REAST
	.space 1
Lv25:			# RELST
	.space 1
Lv26:			# MSGTYPE
	.space 1
Lv27:			# REMOTEPORTHASH
	.space 1
Lv28:			# NBYTES
	.space 1
Lv29:			# READAMOUNT
	.space 1
Lv30:			# READLENGTH
	.space 1
Lv31:			# PASSED
	.word 0x0000
Lv32:			# FAILED
	.word 0x0000
Lr61:			# CHECK
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 5
	lda ,b -119
	ldt ,b -118
	skp da eql st
	jmp Ll1
	lda i Lp2
	aaa 1
	sta i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp3
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp4
	stf ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp7
	stf ,x 7
	ldf ,b -122
	stf ,x 10
	jpl i Lp5
	jpl i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp9
	stf ,x 10
	jpl i Lp26
	jpl i Lp23
	jpl i Lp27
Ll1:
Ll0:
	lda i Lp11
	aaa 1
	sta i Lp11
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp13
	stf ,x 10
	jpl i Lp26
	jpl i Lp23
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp14
	stf ,x 7
	ldf ,b -122
	stf ,x 10
	jpl i Lp26
	jpl i Lp23
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	saa 5
	swap cld sa dd
	ldt Lp16
	stf ,x 10
	jpl i Lp26
	jpl i Lp23
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp17
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp22
	jpl i Lp23
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp19
	stf ,x 7
	saa 6
	swap cld sa dd
	ldt Lp20
	stf ,x 10
	jpl i Lp26
	jpl i Lp23
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda ,b -118
	.word 0154760
	std ,x 10
	jmp Lk0
Lp0:	.word _5ENTR
Lp2:	.word Lv31
Lp3:	.word Lt0
Lp4:	.word Lt1
Lp5:	.word _5UTBY
Lp6:	.word _5ERET
Lp7:	.word Lt2
Lp8:	.word Lt3
Lp9:	.word Lt4
Lp10:	.word _5LEAV
Lp11:	.word Lv32
Lp12:	.word Lt5
Lp13:	.word Lt6
Lp14:	.word Lt7
Lp15:	.word Lt8
Lp16:	.word Lt9
Lp17:	.word Lt10
Lp18:	.word _5UTI4
Lp19:	.word Lt11
Lp20:	.word Lt12
Lp21:	.word Lt13
Lk0:
	jpl i Lp18
	jpl i Lp6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp24
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp25
	stf ,x 10
	jpl i Lp5
	jpl i Lp6
	jpl i Lp10
Lp22:	.word _5UTI4
Lp23:	.word _5ERET
Lp24:	.word Lt14
Lp25:	.word Lt15
Lp26:	.word _5UTBY
Lp27:	.word _5LEAV
Lt0:
	.word 0x414c
Lt1:
	.word 0x5041
	.word 0x5353
	.word 0x2000
Lt2:
	.word 0x414c
Lt3:
	.word 0x414c
Lt4:
	.word 0x2400
Lt5:
	.word 0x414c
Lt6:
	.word 0x4641
	.word 0x494c
	.word 0x2000
Lt7:
	.word 0x414c
Lt8:
	.word 0x414c
Lt9:
	.word 0x2020
	.word 0x676f
	.word 0x7420
Lt10:
	.word 0x4900
Lt11:
	.word 0x414c
Lt12:
	.word 0x2020
	.word 0x7761
	.word 0x6e74
	.word 0x2000
Lt13:
	.word 0x4900
Lt14:
	.word 0x414c
Lt15:
	.word 0x2400
Lr62:			# PLANT
Ll11:
	copy ad1 sl dx
	jpl i Lp28
	.word 10
	saa 1
	ldx ,b -122
	sta ,x i Lp29
	copy sx da
	sha 1
	sta ,b -113
	ldd i Lp30
	ldx ,b -113
	std ,x i Lp31
	lda ,b -119
	aaa 1
	sta ,b -114
	saa 1
	sta ,b -115
	ldt ,b -114
	skp dt gre sa
	jmp Ll6
Ll5:
	ldx ,b -115
	aax -1
	lda ,b -122
	sha 4
	add ,b -115
	sta ,b -113
	ldt ,b -121
	lbyt
	ldx ,b -113
	ldt Lp33
	sbyt
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -114
	skp dx eql st
	jmp Ll5
Ll6:
Ll3:
Ll4:
	lda ,b -114
	ldx ,b -122
	sta ,x i Lp34
	lda ,b -116
	aaa 1
	sta ,b -114
	saa 1
	sta ,b -115
	ldt ,b -114
	skp dt gre sa
	jmp Ll10
Ll9:
	ldx ,b -115
	aax -1
	lda ,b -122
	sha 4
	add ,b -115
	sta ,b -113
	ldt ,b -118
	lbyt
	ldx ,b -113
	ldt Lp36
	sbyt
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -114
	skp dx eql st
	jmp Ll9
Ll10:
Ll7:
Ll8:
	lda ,b -114
	ldx ,b -122
	sta ,x i Lp37
	jpl i Lp38
Lp28:	.word _5ENTR
Lp29:	.word _MEMBERU
Lp30:	.word Lv22
Lp31:	.word _MEMBERM
Lp33:	.word _MEMBERN
Lp34:	.word _MEMBERL
Lp36:	.word _MBRROOM
Lp37:	.word _LENMBRR
Lp38:	.word _5LEAV
Lr63:			# PUTTEXT
Ll16:
	copy ad1 sl dx
	jpl i Lp39
	.word 8
	lda ,b -120
	aaa 1
	sta ,b -116
	saa 1
	sta ,b -117
	ldt ,b -116
	skp dt gre sa
	jmp Ll15
Ll14:
	ldx ,b -117
	aax -1
	lda ,b -119
	add ,b -117
	aaa -1
	sta ,b -115
	ldt ,b -122
	lbyt
	ldx ,b -115
	ldt Lp41
	sbyt
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -116
	skp dx eql st
	jmp Ll14
Ll15:
Ll12:
Ll13:
	lda ,b -116
	jpl i Lp42
Lp39:	.word _5ENTR
Lp41:	.word _INBUF
Lp42:	.word _5LEAV
Lr64:			# DUMPFRAME
Ll17:
	copy ad1 sl dx
	jpl i Lp43
	.word 4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp44
	stf ,x 7
	saa 13
	swap cld sa dd
	ldt Lp45
	stf ,x 10
	jpl i Lp46
	jpl i Lp47
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp48
	jpl i Lp47
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp50
	jpl i Lp47
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp51
	stf ,x 7
	saa 6
	swap cld sa dd
	ldt Lp52
	stf ,x 10
	jpl i Lp46
	jpl i Lp47
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp53
	jpl i Lp47
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp54
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp50
	jpl i Lp47
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp55
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp56
	stf ,x 10
	jpl i Lp66
	jpl i Lp63
	sax 2
	ldt ,b -122
	lbyt
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp57
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp62
	jpl i Lp63
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp58
	stf ,x 7
	saa 6
	swap cld sa dd
	ldt Lp59
	stf ,x 10
	jpl i Lp66
	jpl i Lp63
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp60
	jpl i Lp63
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp61
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jmp Lk4
Lp43:	.word _5ENTR
Lp44:	.word Lt16
Lp45:	.word Lt17
Lp46:	.word _5UTBY
Lp47:	.word _5ERET
Lp48:	.word _CMKIND
Lp49:	.word Lt18
Lp50:	.word _5UTI4
Lp51:	.word Lt19
Lp52:	.word Lt20
Lp53:	.word _CMNMLEN
Lp54:	.word Lt21
Lp55:	.word Lt22
Lp56:	.word Lt23
Lp57:	.word Lt24
Lp58:	.word Lt25
Lp59:	.word Lt26
Lp60:	.word _CMTXLEN
Lp61:	.word Lt27
Lk4:
	jpl i Lp50
	jpl i Lp47
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp65
	stf ,x 10
	jpl i Lp46
	jpl i Lp47
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp67
	jpl i Lp47
	sta ,b -119
	copy sa dx
	ldt ,b -122
	lbyt
	sta ,b -119
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp68
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp50
	jpl i Lp47
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp69
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp70
	stf ,x 10
	jpl i Lp46
	jpl i Lp47
	jpl i Lp71
Lp62:	.word _5UTI4
Lp63:	.word _5ERET
Lp64:	.word Lt28
Lp65:	.word Lt29
Lp66:	.word _5UTBY
Lp67:	.word _CMTXAT
Lp68:	.word Lt30
Lp69:	.word Lt31
Lp70:	.word Lt32
Lp71:	.word _5LEAV
Lt16:
	.word 0x414c
Lt17:
	.word 0x2020
	.word 0x6672
	.word 0x616d
	.word 0x653a
	.word 0x206b
	.word 0x696e
	.word 0x643d
Lt18:
	.word 0x4900
Lt19:
	.word 0x414c
Lt20:
	.word 0x206e
	.word 0x6d4c
	.word 0x656e
	.word 0x3d00
Lt21:
	.word 0x4900
Lt22:
	.word 0x414c
Lt23:
	.word 0x206e
	.word 0x6d30
	.word 0x3d00
Lt24:
	.word 0x4900
Lt25:
	.word 0x414c
Lt26:
	.word 0x2074
	.word 0x784c
	.word 0x656e
	.word 0x3d00
Lt27:
	.word 0x4900
Lt28:
	.word 0x414c
Lt29:
	.word 0x2074
	.word 0x7830
	.word 0x3d00
Lt30:
	.word 0x4900
Lt31:
	.word 0x414c
Lt32:
	.word 0x2400
Lr65:			# CHECKFRAME
Ll18:
	copy ad1 sl dx
	jpl i Lp72
	.word 12
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp73
	jpl i Lp74
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp75
	jpl i Lp74
	sta ,b -113
	saa 14
	swap cld sa dd
	ldt Lp76
	ldx ,b -126
	stf ,x 6
	lda ,b -113
	sta ,x 9
	lda i Lp77
	sta ,x 10
	jpl i Lp78
	jpl i Lp74
	sax 2
	ldt ,b -122
	lbyt
	sta ,b -113
	sax 0
	ldt ,b -119
	lbyt
	sta ,b -112
	saa 14
	swap cld sa dd
	ldt Lp79
	ldx ,b -126
	stf ,x 6
	lda ,b -113
	sta ,x 9
	lda ,b -112
	sta ,x 10
	jpl i Lp78
	jpl i Lp74
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp80
	jpl i Lp74
	sta ,b -113
	lda ,b -114
	aaa 1
	sta ,b -112
	saa 14
	swap cld sa dd
	ldt Lp81
	ldx ,b -126
	stf ,x 6
	lda ,b -113
	sta ,x 9
	lda ,b -112
	sta ,x 10
	jpl i Lp78
	jpl i Lp74
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp82
	jpl i Lp74
	sta ,b -111
	copy sa dx
	ldt ,b -122
	lbyt
	sta ,b -113
	sax 0
	ldt ,b -116
	lbyt
	sta ,b -112
	saa 14
	swap cld sa dd
	ldt Lp83
	ldx ,b -126
	stf ,x 6
	lda ,b -113
	sta ,x 9
	lda ,b -112
	sta ,x 10
	jpl i Lp78
	jpl i Lp74
	jpl i Lp84
Lp72:	.word _5ENTR
Lp73:	.word Lr64
Lp74:	.word _5ERET
Lp75:	.word _CMKIND
Lp76:	.word Lt33
Lp77:	.word _KSAID
Lp78:	.word Lr61
Lp79:	.word Lt34
Lp80:	.word _CMTXLEN
Lp81:	.word Lt35
Lp82:	.word _CMTXAT
Lp83:	.word Lt36
Lp84:	.word _5LEAV
Lt33:
	.word 0x2020
	.word 0x6b69
	.word 0x6e64
	.word 0x2069
	.word 0x7320
	.word 0x6b53
	.word 0x6169
	.word 0x6400
Lt34:
	.word 0x2020
	.word 0x6e61
	.word 0x6d65
	.word 0x2031
	.word 0x7374
	.word 0x2062
	.word 0x7974
	.word 0x6500
Lt35:
	.word 0x2020
	.word 0x7465
	.word 0x7874
	.word 0x206c
	.word 0x656e
	.word 0x6774
	.word 0x6820
	.word 0x2000
Lt36:
	.word 0x2020
	.word 0x7465
	.word 0x7874
	.word 0x2031
	.word 0x7374
	.word 0x2062
	.word 0x7974
	.word 0x6500
Lr66:			# RECVONE
Ll31:
	copy ad1 sl dx
	jpl i Lp85
	.word 5
	stz ,b -121
Ll21:
	sax 0
	ldt Lp86
	lbyt
	ldx ,b -121
	ldt Lp87
	sbyt
	copy ad1 sx da
	sta ,b -121
	ldt Lp88
	skp dx eql st
	jmp Ll21
Ll22:
Ll19:
Ll20:
	ldx ,b -126
	stz ,x 6
	lda i Lp89
	sta ,x 7
	jpl i Lp90
	jpl i Lp91
	sta ,b -118
	ldx ,b -126
	lda ,x 8
	sta i Lp92
	lda ,x 9
	sta i Lp93
	lda ,x 10
	sta ,b -119
	lda ,x 11
	sta i Lp94
	lda ,b -118
	sta i Lp95
	stz ,b -120
	jaf Ll24
	saa 1
	sta ,b -120
Ll24:
Ll23:
	lda i Lp95
	sat 1
	skp da gre st
	jmp Ll26
	sat 6
	skp dt gre sa
	jmp Ll26
	saa 1
	sta ,b -120
Ll26:
Ll25:
	lda ,b -120
	jaf Ll28
	lda i Lp95
	jpl i Lp99
Ll28:
Ll27:
	lda i Lp94
	sta i Lp100
	ldt Lp101
	skp dt lst sa
	jmp Ll30
	lda Lp103
	sta i Lp100
Ll30:
Ll29:
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp87
	radd st da
	sta ,x 8
	stz ,x 9
	lda i Lp100
	sta ,x 10
	jpl i Lp104
	jpl i Lp91
	sta ,b -118
	ldx ,b -126
	lda ,x 11
	sta i Lp105
	lda ,b -118
	sta i Lp106
	stz ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp107
	jpl i Lp91
	sta i Lp108
	saa 0
	jpl i Lp99
Lp85:	.word _5ENTR
Lp86:	.word Lv21
Lp87:	.word Lv12
Lp88:	.word 255
Lp89:	.word _MYPORT
Lp90:	.word _XMPFRCV
Lp91:	.word _5ERET
Lp92:	.word Lv26
Lp93:	.word Lv27
Lp94:	.word Lv28
Lp95:	.word Lv23
Lp99:	.word _5LEAV
Lp100:	.word Lv29
Lp101:	.word 256
Lp103:	.word 256
Lp104:	.word _XMPFREA
Lp105:	.word Lv30
Lp106:	.word Lv24
Lp107:	.word _XMPFREL
Lp108:	.word Lv25
Lr67:			# DRAINALL
Ll34:
	copy ad1 sl dx
	jpl i Lp109
	.word 2
	stz ,b -121
Ll32:
	jpl i Lp110
	jpl i Lp111
	jaf Ll33
	lda ,b -121
	aaa 1
	sta ,b -121
	jmp Ll32
Ll33:
	lda ,b -121
	jpl i Lp113
Lp109:	.word _5ENTR
Lp110:	.word Lr66
Lp111:	.word _5ERET
Lp113:	.word _5LEAV
	.space 8
	.globl _CHATVTE
	.stabs "_CHATVTE",0x2a,0,0,0
_CHATVTE:
	sax 0
	jpl i Lp114
	.word 5
	.word Lv11
	.word 1001
	.word 0
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp115
	stf ,x 7
	saa 38
	swap cld sa dd
	ldt Lp116
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	ldx ,b -126
	stz ,x 6
	jpl i Lp119
	jpl i Lp118
	sta ,b -118
	ldx ,b -126
	lda ,x 7
	sta i Lp120
	lda ,b -118
	sta ,b -122
	saa 8
	swap cld sa dd
	ldt Lp121
	stf ,x 6
	lda ,b -122
	sta ,x 9
	stz ,x 10
	jpl i Lp122
	jpl i Lp118
	ldx ,b -126
	stz ,x 6
	lda i Lp120
	sta ,x 7
	jpl i Lp123
	jpl i Lp118
	sta ,b -118
	ldx ,b -126
	ldd ,x 8
	std i Lp124
	lda ,b -118
	sta ,b -122
	saa 8
	swap cld sa dd
	ldt Lp125
	stf ,x 6
	lda ,b -122
	sta ,x 9
	stz ,x 10
	jpl i Lp122
	jpl i Lp118
	lda Lp126
	sta i Lp127
	saa 1
	sta ,b -121
Ll37:
	ldx ,b -121
	stz ,x i Lp128
	copy ad1 sx da
	sta ,b -121
	sat 16
	skp dx eql st
	jmp Ll37
Ll38:
Ll35:
Ll36:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp129
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp130
	stf ,x 10
	jpl i Lp131
	jpl i Lp118
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp132
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp130
	stf ,x 10
	jpl i Lp131
	jpl i Lp118
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp133
	stf ,x 7
	saa 2
	swap cld sa dd
	ldt Lp134
	stf ,x 10
	jpl i Lp131
	jpl i Lp118
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp135
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp136
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	saa 1
	ldx ,b -126
	jmp Lk9
Lp114:	.word _5INIT
Lp115:	.word Lt37
Lp116:	.word Lt38
Lp117:	.word _5UTBY
Lp118:	.word _5ERET
Lp119:	.word _XMPFOPN
Lp120:	.word _MYPORT
Lp121:	.word Lt39
Lp122:	.word Lr61
Lp123:	.word _XMPFP2M
Lp124:	.word Lv22
Lp125:	.word Lt40
Lp126:	.word 512
Lp127:	.word _SENDFLA
Lp128:	.word _MEMBERU
Lp129:	.word Lv13
Lp130:	.word Lv16
Lp131:	.word Lr62
Lp132:	.word Lv14
Lp133:	.word Lv15
Lp134:	.word Lv17
Lp135:	.word Lt41
Lp136:	.word Lt42
Lk9:
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp137
	stf ,x 7
	saa 48
	swap cld sa dd
	ldt Lp138
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	saa 8
	swap cld sa dd
	ldt Lp141
	ldx ,b -126
	stf ,x 6
	saa 40
	sta ,x 9
	jpl i Lp142
	jpl i Lp118
	sta ,b -120
	lda i Lp143
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 40
	sta ,x 8
	lda ,b -120
	sta ,x 9
	jpl i Lp144
	jpl i Lp118
	sta ,b -120
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp145
	stf ,x 7
	saa 30
	swap cld sa dd
	ldt Lp146
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	saa 14
	swap cld sa dd
	ldt Lp147
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	saa 17
	sta ,x 10
	jpl i Lp122
	jpl i Lp118
	lda Lp149
	swap cld sa dd
	ldt Lp150
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp129
	stf ,x 9
	saa 8
	swap cld sa dd
	ldt Lp141
	stf ,x 12
	jpl i Lp151
	jpl i Lp118
	saa 7
	swap cld sa dd
	ldt Lp152
	ldx ,b -126
	stf ,x 6
	saa 60
	sta ,x 9
	jpl i Lp142
	jpl i Lp118
	sta ,b -120
	lda i Lp143
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 60
	sta ,x 8
	lda ,b -120
	sta ,x 9
	jpl i Lp144
	jpl i Lp118
	sta ,b -120
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp153
	stf ,x 7
	saa 29
	swap cld sa dd
	ldt Lp154
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	saa 14
	swap cld sa dd
	ldt Lp155
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	saa 16
	sta ,x 10
	jpl i Lp148
	jpl i Lp140
	lda Lp149
	swap cld sa dd
	ldt Lp150
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp156
	stf ,x 9
	jmp Lk10
Lp137:	.word Lt43
Lp138:	.word Lt44
Lp140:	.word _5ERET
Lp141:	.word Lv18
Lp142:	.word Lr63
Lp143:	.word _KSAID
Lp144:	.word _BUILDFR
Lp145:	.word Lt45
Lp146:	.word Lt46
Lp147:	.word Lt47
Lp148:	.word Lr61
Lp149:	.word 255
Lp150:	.word _OUTBUF
Lp151:	.word Lr65
Lp152:	.word Lv19
Lp153:	.word Lt48
Lp154:	.word Lt49
Lp155:	.word Lt50
Lp156:	.word Lv14
Lk10:
	saa 7
	swap cld sa dd
	ldt Lp152
	stf ,x 12
	jpl i Lp151
	jpl i Lp140
	saa 4
	swap cld sa dd
	ldt Lp159
	ldx ,b -126
	stf ,x 6
	saa 80
	sta ,x 9
	jpl i Lp142
	jpl i Lp140
	sta ,b -120
	lda i Lp143
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	saa 80
	sta ,x 8
	lda ,b -120
	sta ,x 9
	jpl i Lp144
	jpl i Lp140
	sta ,b -120
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp162
	stf ,x 7
	saa 26
	swap cld sa dd
	ldt Lp163
	stf ,x 10
	jpl i Lp164
	jpl i Lp140
	saa 14
	swap cld sa dd
	ldt Lp165
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	saa 13
	sta ,x 10
	jpl i Lp148
	jpl i Lp140
	lda Lp149
	swap cld sa dd
	ldt Lp150
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp167
	stf ,x 9
	saa 4
	swap cld sa dd
	ldt Lp159
	stf ,x 12
	jpl i Lp151
	jpl i Lp140
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp168
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp169
	stf ,x 10
	jpl i Lp164
	jpl i Lp140
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp170
	stf ,x 7
	saa 37
	swap cld sa dd
	ldt Lp171
	stf ,x 10
	jpl i Lp164
	jpl i Lp140
	saa 8
	swap cld sa dd
	ldt Lp141
	ldx ,b -126
	stf ,x 6
	saa 40
	sta ,x 9
	jpl i Lp142
	jpl i Lp140
	sta ,b -120
	lda i Lp143
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 40
	sta ,x 8
	lda ,b -120
	sta ,x 9
	jpl i Lp144
	jpl i Lp158
	sta ,b -120
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	stz ,x 8
	jpl i Lp172
	jpl i Lp158
	jpl i Lp173
	jpl i Lp158
	sta ,b -122
	saa 20
	swap cld sa dd
	ldt Lp174
	jmp Lk11
Lp158:	.word _5ERET
Lp159:	.word Lv20
Lp162:	.word Lt51
Lp163:	.word Lt52
Lp164:	.word _5UTBY
Lp165:	.word Lt53
Lp167:	.word Lv15
Lp168:	.word Lt54
Lp169:	.word Lt55
Lp170:	.word Lt56
Lp171:	.word Lt57
Lp172:	.word _BROADCA
Lp173:	.word Lr66
Lp174:	.word Lt58
Lk11:
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	stz ,x 10
	jpl i Lp175
	jpl i Lp158
	lda Lp177
	swap cld sa dd
	ldt Lp178
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp179
	stf ,x 9
	saa 8
	swap cld sa dd
	ldt Lp180
	stf ,x 12
	jpl i Lp181
	jpl i Lp158
	jpl i Lp173
	jpl i Lp158
	sta ,b -122
	saa 20
	swap cld sa dd
	ldt Lp183
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	stz ,x 10
	jpl i Lp175
	jpl i Lp158
	lda Lp177
	swap cld sa dd
	ldt Lp178
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp179
	stf ,x 9
	saa 8
	swap cld sa dd
	ldt Lp180
	stf ,x 12
	jpl i Lp181
	jpl i Lp158
	jpl i Lp184
	jpl i Lp158
	sta ,b -119
	saa 22
	swap cld sa dd
	ldt Lp185
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	stz ,x 10
	jpl i Lp175
	jpl i Lp158
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 1
	sta ,x 8
	jpl i Lp172
	jpl i Lp158
	jpl i Lp184
	jpl i Lp158
	sta ,b -119
	saa 24
	swap cld sa dd
	ldt Lp187
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp175
	jpl i Lp158
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	stz ,x 8
	jpl i Lp172
	jpl i Lp158
	jpl i Lp184
	jpl i Lp158
	sta ,b -119
	saa 23
	swap cld sa dd
	ldt Lp188
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp175
	jpl i Lp158
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp189
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp190
	stf ,x 10
	jpl i Lp191
	jpl i Lp176
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp192
	stf ,x 7
	saa 52
	jmp Lk12
Lp175:	.word Lr61
Lp176:	.word _5ERET
Lp177:	.word 255
Lp178:	.word Lv12
Lp179:	.word Lv13
Lp180:	.word Lv18
Lp181:	.word Lr65
Lp183:	.word Lt59
Lp184:	.word Lr67
Lp185:	.word Lt60
Lp187:	.word Lt61
Lp188:	.word Lt62
Lp189:	.word Lt63
Lp190:	.word Lt64
Lp191:	.word _5UTBY
Lp192:	.word Lt65
Lk12:
	swap cld sa dd
	ldt Lp193
	stf ,x 10
	jpl i Lp191
	jpl i Lp176
	saa 8
	swap cld sa dd
	ldt Lp180
	ldx ,b -126
	stf ,x 6
	saa 40
	sta ,x 9
	jpl i Lp196
	jpl i Lp176
	sta ,b -120
	lda i Lp197
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 40
	sta ,x 8
	lda ,b -120
	sta ,x 9
	jpl i Lp198
	jpl i Lp176
	sta ,b -120
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	stz ,x 8
	jpl i Lp199
	jpl i Lp176
	jpl i Lp200
	jpl i Lp176
	sta ,b -122
	saa 16
	swap cld sa dd
	ldt Lp201
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	stz ,x 10
	jpl i Lp175
	jpl i Lp176
	lda Lp177
	swap cld sa dd
	ldt Lp178
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp179
	stf ,x 9
	saa 8
	swap cld sa dd
	ldt Lp180
	stf ,x 12
	jpl i Lp181
	jpl i Lp176
	jpl i Lp184
	jpl i Lp176
	sta ,b -119
	saa 20
	swap cld sa dd
	ldt Lp205
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp175
	jpl i Lp176
	saa 7
	swap cld sa dd
	ldt Lp206
	ldx ,b -126
	stf ,x 6
	saa 60
	sta ,x 9
	jpl i Lp196
	jpl i Lp176
	sta ,b -120
	lda i Lp197
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 60
	sta ,x 8
	lda ,b -120
	sta ,x 9
	jpl i Lp198
	jpl i Lp176
	sta ,b -120
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	stz ,x 8
	jpl i Lp199
	jpl i Lp176
	jpl i Lp200
	jpl i Lp176
	sta ,b -122
	saa 16
	swap cld sa dd
	ldt Lp207
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	stz ,x 10
	jpl i Lp202
	jpl i Lp195
	lda Lp208
	swap cld sa dd
	ldt Lp209
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	jmp Lk13
Lp193:	.word Lt66
Lp195:	.word _5ERET
Lp196:	.word Lr63
Lp197:	.word _KSAID
Lp198:	.word _BUILDFR
Lp199:	.word _BROADCA
Lp200:	.word Lr66
Lp201:	.word Lt67
Lp202:	.word Lr61
Lp205:	.word Lt68
Lp206:	.word Lv19
Lp207:	.word Lt69
Lp208:	.word 255
Lp209:	.word Lv12
Lk13:
	ldt Lp210
	stf ,x 9
	saa 7
	swap cld sa dd
	ldt Lp206
	stf ,x 12
	jpl i Lp211
	jpl i Lp195
	jpl i Lp213
	jpl i Lp195
	sta ,b -119
	saa 20
	swap cld sa dd
	ldt Lp214
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp202
	jpl i Lp195
	saa 4
	swap cld sa dd
	ldt Lp216
	ldx ,b -126
	stf ,x 6
	saa 80
	sta ,x 9
	jpl i Lp196
	jpl i Lp195
	sta ,b -120
	lda i Lp197
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	saa 80
	sta ,x 8
	lda ,b -120
	sta ,x 9
	jpl i Lp198
	jpl i Lp195
	sta ,b -120
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	stz ,x 8
	jpl i Lp199
	jpl i Lp195
	jpl i Lp200
	jpl i Lp195
	sta ,b -122
	saa 16
	swap cld sa dd
	ldt Lp221
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	stz ,x 10
	jpl i Lp202
	jpl i Lp195
	lda Lp208
	swap cld sa dd
	ldt Lp209
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp222
	stf ,x 9
	saa 4
	swap cld sa dd
	ldt Lp216
	stf ,x 12
	jpl i Lp211
	jpl i Lp195
	jpl i Lp213
	jpl i Lp195
	sta ,b -119
	saa 23
	swap cld sa dd
	ldt Lp223
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	stz ,x 10
	jpl i Lp202
	jpl i Lp195
	ldx ,b -126
	stz ,x 6
	lda i Lp224
	sta ,x 7
	jpl i Lp225
	jpl i Lp195
	sta ,b -122
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp226
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp227
	stf ,x 10
	jpl i Lp231
	jpl i Lp195
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp229
	stf ,x 7
	saa 6
	swap cld sa dd
	ldt Lp230
	stf ,x 10
	jmp Lk14
Lp210:	.word Lv14
Lp211:	.word Lr65
Lp213:	.word Lr67
Lp214:	.word Lt70
Lp216:	.word Lv20
Lp221:	.word Lt71
Lp222:	.word Lv15
Lp223:	.word Lt72
Lp224:	.word _MYPORT
Lp225:	.word _XMPFCLS
Lp226:	.word Lt73
Lp227:	.word Lt74
Lp228:	.word _5UTBY
Lp229:	.word Lt75
Lp230:	.word Lt76
Lk14:
	jpl i Lp228
	jpl i Lp232
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp233
	stf ,x 7
	lda i Lp234
	.word 0154760
	std ,x 10
	jpl i Lp235
	jpl i Lp232
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp236
	stf ,x 7
	saa 8
	swap cld sa dd
	ldt Lp237
	stf ,x 10
	jpl i Lp228
	jpl i Lp232
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp238
	stf ,x 7
	lda i Lp239
	.word 0154760
	std ,x 10
	jpl i Lp235
	jpl i Lp232
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp240
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp241
	stf ,x 10
	jpl i Lp228
	jpl i Lp232
	lda i Lp239
	jaf Ll40
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp243
	stf ,x 7
	saa 24
	swap cld sa dd
	ldt Lp244
	stf ,x 10
	jpl i Lp228
	jpl i Lp232
	jmp Ll39
Ll40:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp246
	stf ,x 7
	saa 39
	swap cld sa dd
	ldt Lp247
	stf ,x 10
	jpl i Lp228
	jpl i Lp232
Ll39:
	jpl i Lp248
Lp231:	.word _5UTBY
Lp232:	.word _5ERET
Lp233:	.word Lt77
Lp234:	.word Lv31
Lp235:	.word _5UTI4
Lp236:	.word Lt78
Lp237:	.word Lt79
Lp238:	.word Lt80
Lp239:	.word Lv32
Lp240:	.word Lt81
Lp241:	.word Lt82
Lp243:	.word Lt83
Lp244:	.word Lt84
Lp246:	.word Lt85
Lp247:	.word Lt86
Lp248:	.word _5QUIT
Lt37:
	.word 0x414c
Lt38:
	.word 0x4348
	.word 0x4154
	.word 0x5654
	.word 0x202d
	.word 0x2074
	.word 0x6865
	.word 0x2053
	.word 0x4552
	.word 0x5645
	.word 0x5220
	.word 0x7365
	.word 0x6e64
	.word 0x2073
	.word 0x6964
	.word 0x652c
	.word 0x206f
	.word 0x6666
	.word 0x6c69
	.word 0x6e65
	.word 0x2400
Lt39:
	.word 0x6f70
	.word 0x656e
	.word 0x2070
	.word 0x6f72
	.word 0x7400
Lt40:
	.word 0x6f77
	.word 0x6e20
	.word 0x6d61
	.word 0x6769
	.word 0x6300
Lt41:
	.word 0x414c
Lt42:
	.word 0x2400
Lt43:
	.word 0x414c
Lt44:
	.word 0x7061
	.word 0x7274
	.word 0x2041
	.word 0x202d
	.word 0x2062
	.word 0x7569
	.word 0x6c64
	.word 0x4672
	.word 0x6f6d
	.word 0x536c
	.word 0x6f74
	.word 0x2c20
	.word 0x7468
	.word 0x7265
	.word 0x6520
	.word 0x736c
	.word 0x6f74
	.word 0x732c
	.word 0x2074
	.word 0x6872
	.word 0x6565
	.word 0x2074
	.word 0x6578
	.word 0x7473
	.word 0x2400
Lt45:
	.word 0x414c
Lt46:
	.word 0x2d2d
	.word 0x2062
	.word 0x7569
	.word 0x6c74
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x3120
	.word 0x414e
	.word 0x4e41
	.word 0x2f72
	.word 0x6564
	.word 0x7265
	.word 0x6472
	.word 0x6564
	.word 0x2400
Lt47:
	.word 0x2020
	.word 0x6672
	.word 0x616d
	.word 0x6520
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2000
Lt48:
	.word 0x414c
Lt49:
	.word 0x2d2d
	.word 0x2062
	.word 0x7569
	.word 0x6c74
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x3220
	.word 0x4245
	.word 0x5254
	.word 0x2f62
	.word 0x6c75
	.word 0x6562
	.word 0x6c75
	.word 0x6524
Lt50:
	.word 0x2020
	.word 0x6672
	.word 0x616d
	.word 0x6520
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2000
Lt51:
	.word 0x414c
Lt52:
	.word 0x2d2d
	.word 0x2062
	.word 0x7569
	.word 0x6c74
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x3320
	.word 0x4341
	.word 0x524c
	.word 0x2f67
	.word 0x7265
	.word 0x656e
	.word 0x2400
Lt53:
	.word 0x2020
	.word 0x6672
	.word 0x616d
	.word 0x6520
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2000
Lt54:
	.word 0x414c
Lt55:
	.word 0x2400
Lt56:
	.word 0x414c
Lt57:
	.word 0x7061
	.word 0x7274
	.word 0x2042
	.word 0x202d
	.word 0x2062
	.word 0x726f
	.word 0x6164
	.word 0x6361
	.word 0x7374
	.word 0x2061
	.word 0x7564
	.word 0x6965
	.word 0x6e63
	.word 0x6520
	.word 0x7365
	.word 0x6c65
	.word 0x6374
	.word 0x696f
	.word 0x6e24
Lt58:
	.word 0x4231
	.word 0x206c
	.word 0x6574
	.word 0x7465
	.word 0x7220
	.word 0x6f6e
	.word 0x6520
	.word 0x6172
	.word 0x7269
	.word 0x7665
	.word 0x6400
Lt59:
	.word 0x4231
	.word 0x206c
	.word 0x6574
	.word 0x7465
	.word 0x7220
	.word 0x7477
	.word 0x6f20
	.word 0x6172
	.word 0x7269
	.word 0x7665
	.word 0x6400
Lt60:
	.word 0x4231
	.word 0x2061
	.word 0x6e64
	.word 0x204e
	.word 0x4f20
	.word 0x6578
	.word 0x7472
	.word 0x6120
	.word 0x6c65
	.word 0x7474
	.word 0x6572
	.word 0x7300
Lt61:
	.word 0x4232
	.word 0x2073
	.word 0x6b69
	.word 0x7020
	.word 0x736c
	.word 0x6f74
	.word 0x2031
	.word 0x206c
	.word 0x6561
	.word 0x7665
	.word 0x7320
	.word 0x6f6e
	.word 0x6500
Lt62:
	.word 0x4233
	.word 0x2044
	.word 0x454e
	.word 0x2072
	.word 0x6561
	.word 0x6368
	.word 0x6573
	.word 0x206f
	.word 0x6e6c
	.word 0x7920
	.word 0x4341
	.word 0x524c
Lt63:
	.word 0x414c
Lt64:
	.word 0x2400
Lt65:
	.word 0x414c
Lt66:
	.word 0x7061
	.word 0x7274
	.word 0x2043
	.word 0x202d
	.word 0x2074
	.word 0x6872
	.word 0x6565
	.word 0x2072
	.word 0x6f75
	.word 0x6e64
	.word 0x732c
	.word 0x2063
	.word 0x6f6e
	.word 0x7465
	.word 0x6e74
	.word 0x206d
	.word 0x7573
	.word 0x7420
	.word 0x666f
	.word 0x6c6c
	.word 0x6f77
	.word 0x2074
	.word 0x6865
	.word 0x2072
	.word 0x6f75
	.word 0x6e64
	.word 0x2400
Lt67:
	.word 0x4320
	.word 0x726f
	.word 0x756e
	.word 0x6420
	.word 0x3120
	.word 0x6172
	.word 0x7269
	.word 0x7665
	.word 0x6400
Lt68:
	.word 0x4320
	.word 0x726f
	.word 0x756e
	.word 0x6420
	.word 0x3120
	.word 0x7365
	.word 0x636f
	.word 0x6e64
	.word 0x2063
	.word 0x6f70
	.word 0x7900
Lt69:
	.word 0x4320
	.word 0x726f
	.word 0x756e
	.word 0x6420
	.word 0x3220
	.word 0x6172
	.word 0x7269
	.word 0x7665
	.word 0x6400
Lt70:
	.word 0x4320
	.word 0x726f
	.word 0x756e
	.word 0x6420
	.word 0x3220
	.word 0x7365
	.word 0x636f
	.word 0x6e64
	.word 0x2063
	.word 0x6f70
	.word 0x7900
Lt71:
	.word 0x4320
	.word 0x726f
	.word 0x756e
	.word 0x6420
	.word 0x3320
	.word 0x6172
	.word 0x7269
	.word 0x7665
	.word 0x6400
Lt72:
	.word 0x4320
	.word 0x726f
	.word 0x756e
	.word 0x6420
	.word 0x3320
	.word 0x6e6f
	.word 0x2073
	.word 0x6563
	.word 0x6f6e
	.word 0x6420
	.word 0x636f
	.word 0x7079
Lt73:
	.word 0x414c
Lt74:
	.word 0x2400
Lt75:
	.word 0x414c
Lt76:
	.word 0x7061
	.word 0x7373
	.word 0x6564
	.word 0x2000
Lt77:
	.word 0x4900
Lt78:
	.word 0x414c
Lt79:
	.word 0x2020
	.word 0x6661
	.word 0x696c
	.word 0x6564
	.word 0x2000
Lt80:
	.word 0x4900
Lt81:
	.word 0x414c
Lt82:
	.word 0x2400
Lt83:
	.word 0x414c
Lt84:
	.word 0x7365
	.word 0x7276
	.word 0x6572
	.word 0x2073
	.word 0x656e
	.word 0x6420
	.word 0x7369
	.word 0x6465
	.word 0x2069
	.word 0x7320
	.word 0x676f
	.word 0x6f64
	.word 0x2400
Lt85:
	.word 0x414c
Lt86:
	.word 0x5345
	.word 0x5256
	.word 0x4552
	.word 0x2053
	.word 0x454e
	.word 0x4420
	.word 0x5349
	.word 0x4445
	.word 0x204d
	.word 0x4953
	.word 0x4245
	.word 0x4841
	.word 0x5645
	.word 0x5320
	.word 0x2d20
	.word 0x7365
	.word 0x6520
	.word 0x6162
	.word 0x6f76
	.word 0x6524
