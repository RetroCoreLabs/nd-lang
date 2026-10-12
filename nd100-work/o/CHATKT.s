# module CHATKT: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 1001
Lv1:			# OUTB
	.space 128
Lv2:			# INB
	.space 128
Lv3:			# ABC
	.word 0x4142
	.word 0x4344
	.word 0x4546
Lv4:			# ZBYTE
	.word 0x5a00
Lv5:			# MYPORT
	.space 1
Lv6:			# MYMAGIC
	.space 2
Lv7:			# SENDFLAGS
	.space 1
Lv8:			# GETST
	.space 1
Lv9:			# WRIST
	.space 1
Lv10:			# SNDST
	.space 1
Lv11:			# RCVST
	.space 1
Lv12:			# REAST
	.space 1
Lv13:			# RELST
	.space 1
Lv14:			# MSGTYPE
	.space 1
Lv15:			# REMOTEPORTHASH
	.space 1
Lv16:			# NBYTES
	.space 1
Lv17:			# READAMOUNT
	.space 1
Lv18:			# READLENGTH
	.space 1
Lv19:			# WRITTENLENGTH
	.space 1
Lv20:			# RCVIDENT
	.space 1
Lv21:			# PASSED
	.word 0x0000
Lv22:			# FAILED
	.word 0x0000
Lr54:			# CHECK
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
Lp2:	.word Lv21
Lp3:	.word Lt0
Lp4:	.word Lt1
Lp5:	.word _5UTBY
Lp6:	.word _5ERET
Lp7:	.word Lt2
Lp8:	.word Lt3
Lp9:	.word Lt4
Lp10:	.word _5LEAV
Lp11:	.word Lv22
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
Lr55:			# FILLOUT
Ll7:
	copy ad1 sl dx
	jpl i Lp28
	.word 4
	stz ,b -120
	lda ,b -121
	aaa -1
	sta ,b -119
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll6
Ll5:
	ldx ,b -122
	ldt Lp30
	lbyt
	ldx ,b -120
	ldt Lp31
	sbyt
	copy ad1 sx da
	sta ,b -120
	ldt ,b -119
	skp dx eql st
	jmp Ll5
Ll6:
Ll3:
Ll4:
	jpl i Lp32
Lp28:	.word _5ENTR
Lp30:	.word Lv3
Lp31:	.word Lv1
Lp32:	.word _5LEAV
Lr56:			# SCRUBIN
Ll12:
	copy ad1 sl dx
	jpl i Lp33
	.word 1
	stz ,b -122
Ll10:
	sax 0
	ldt Lp34
	lbyt
	ldx ,b -122
	ldt Lp35
	sbyt
	copy ad1 sx da
	sta ,b -122
	ldt Lp36
	skp dx eql st
	jmp Ll10
Ll11:
Ll8:
Ll9:
	jpl i Lp37
Lp33:	.word _5ENTR
Lp34:	.word Lv4
Lp35:	.word Lv2
Lp36:	.word 255
Lp37:	.word _5LEAV
Lr57:			# SENDLIKESV
Ll13:
	copy ad1 sl dx
	jpl i Lp38
	.word 3
	ldx ,b -126
	stz ,x 6
	lda ,b -122
	sta ,x 7
	jpl i Lp39
	jpl i Lp40
	sta ,b -120
	ldx ,b -126
	lda ,x 8
	sta ,b -121
	lda ,b -120
	sta i Lp41
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp42
	radd st da
	sta ,x 8
	stz ,x 9
	lda ,b -122
	sta ,x 10
	jpl i Lp43
	jpl i Lp40
	sta ,b -120
	ldx ,b -126
	lda ,x 11
	sta i Lp44
	lda ,b -120
	sta i Lp45
	lda i Lp46
	sta ,x 6
	lda ,b -121
	sta ,x 7
	lda i Lp47
	sta ,x 8
	ldd i Lp48
	std ,x 9
	jpl i Lp49
	jpl i Lp40
	sta i Lp50
	jpl i Lp51
Lp38:	.word _5ENTR
Lp39:	.word _XMPFGET
Lp40:	.word _5ERET
Lp41:	.word Lv8
Lp42:	.word Lv1
Lp43:	.word _XMPFWRI
Lp44:	.word Lv19
Lp45:	.word Lv9
Lp46:	.word Lv7
Lp47:	.word Lv5
Lp48:	.word Lv6
Lp49:	.word _XMPSEND
Lp50:	.word Lv10
Lp51:	.word _5LEAV
Lr58:			# RECVLIKECL
Ll18:
	copy ad1 sl dx
	jpl i Lp52
	.word 2
	jpl i Lp53
	jpl i Lp54
	ldx ,b -126
	stz ,x 6
	lda i Lp55
	sta ,x 7
	jpl i Lp56
	jpl i Lp54
	sta ,b -121
	ldx ,b -126
	lda ,x 8
	sta i Lp57
	lda ,x 9
	sta i Lp58
	lda ,x 10
	sta i Lp59
	lda ,x 11
	sta i Lp60
	lda ,b -121
	sta i Lp61
	lda i Lp60
	sta i Lp62
	ldt Lp63
	skp dt lst sa
	jmp Ll15
	lda Lp65
	sta i Lp62
Ll15:
Ll14:
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp66
	radd st da
	sta ,x 8
	stz ,x 9
	lda i Lp62
	sta ,x 10
	jpl i Lp67
	jpl i Lp54
	sta ,b -121
	ldx ,b -126
	lda ,x 11
	sta i Lp68
	lda ,b -121
	sta i Lp69
	lda ,b -122
	jaf Ll17
	stz ,x 6
	lda i Lp59
	sta ,x 7
	jpl i Lp71
	jpl i Lp54
	sta i Lp72
Ll17:
Ll16:
	jpl i Lp73
Lp52:	.word _5ENTR
Lp53:	.word Lr56
Lp54:	.word _5ERET
Lp55:	.word Lv5
Lp56:	.word _XMPFRCV
Lp57:	.word Lv14
Lp58:	.word Lv15
Lp59:	.word Lv20
Lp60:	.word Lv16
Lp61:	.word Lv11
Lp62:	.word Lv17
Lp63:	.word 256
Lp65:	.word 256
Lp66:	.word Lv2
Lp67:	.word _XMPFREA
Lp68:	.word Lv18
Lp69:	.word Lv12
Lp71:	.word _XMPFREL
Lp72:	.word Lv13
Lp73:	.word _5LEAV
Lr59:			# RCVOK
Ll23:
	copy ad1 sl dx
	jpl i Lp74
	.word 1
	lda i Lp75
	jaf Ll20
	saa 0
	jpl i Lp77
Ll20:
Ll19:
	lda i Lp75
	sat 1
	skp da gre st
	jmp Ll22
	sat 6
	skp dt gre sa
	jmp Ll22
	saa 0
	jpl i Lp77
Ll22:
Ll21:
	lda i Lp75
	jpl i Lp77
Lp74:	.word _5ENTR
Lp75:	.word Lv11
Lp77:	.word _5LEAV
Lr60:			# CHECKMSG
Ll24:
	copy ad1 sl dx
	jpl i Lp79
	.word 9
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp80
	stf ,x 7
	saa 2
	swap cld sa dd
	ldt Lp81
	stf ,x 10
	jpl i Lp82
	jpl i Lp83
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp84
	stf ,x 7
	ldf ,b -120
	stf ,x 10
	jpl i Lp82
	jpl i Lp83
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp85
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp86
	stf ,x 10
	jpl i Lp82
	jpl i Lp83
	saa 14
	swap cld sa dd
	ldt Lp87
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	jpl i Lp88
	jpl i Lp83
	sta ,b -114
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -114
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp89
	jpl i Lp83
	saa 14
	swap cld sa dd
	ldt Lp90
	ldx ,b -126
	stf ,x 6
	lda i Lp91
	sta ,x 9
	stz ,x 10
	jpl i Lp89
	jpl i Lp83
	saa 15
	swap cld sa dd
	ldt Lp92
	ldx ,b -126
	stf ,x 6
	lda i Lp93
	sta ,x 9
	lda ,b -121
	sta ,x 10
	jpl i Lp89
	jpl i Lp83
	sax 0
	ldt Lp94
	lbyt
	sta ,b -117
	ldx ,b -121
	aax -1
	ldt Lp94
	lbyt
	sta ,b -116
	ldx ,b -122
	ldt Lp95
	lbyt
	sta ,b -115
	saa 11
	swap cld sa dd
	ldt Lp96
	ldx ,b -126
	stf ,x 6
	lda ,b -117
	sta ,x 9
	lda ,b -115
	sta ,x 10
	jpl i Lp89
	jpl i Lp83
	saa 11
	swap cld sa dd
	ldt Lp97
	ldx ,b -126
	stf ,x 6
	lda ,b -116
	sta ,x 9
	lda ,b -115
	sta ,x 10
	jpl i Lp89
	jpl i Lp83
	jpl i Lp98
Lp79:	.word _5ENTR
Lp80:	.word Lt16
Lp81:	.word Lt17
Lp82:	.word _5UTBY
Lp83:	.word _5ERET
Lp84:	.word Lt18
Lp85:	.word Lt19
Lp86:	.word Lt20
Lp87:	.word Lt21
Lp88:	.word Lr59
Lp89:	.word Lr54
Lp90:	.word Lt22
Lp91:	.word Lv12
Lp92:	.word Lt23
Lp93:	.word Lv16
Lp94:	.word Lv2
Lp95:	.word Lv3
Lp96:	.word Lt24
Lp97:	.word Lt25
Lp98:	.word _5LEAV
Lt16:
	.word 0x414c
Lt17:
	.word 0x2d2d
	.word 0x2000
Lt18:
	.word 0x414c
Lt19:
	.word 0x414c
Lt20:
	.word 0x2400
Lt21:
	.word 0x2020
	.word 0x7263
	.word 0x7620
	.word 0x7374
	.word 0x6174
	.word 0x7573
	.word 0x206f
	.word 0x6b00
Lt22:
	.word 0x2020
	.word 0x7265
	.word 0x6120
	.word 0x7374
	.word 0x6174
	.word 0x7573
	.word 0x206f
	.word 0x6b00
Lt23:
	.word 0x2020
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2061
	.word 0x7320
	.word 0x7365
	.word 0x6e74
Lt24:
	.word 0x2020
	.word 0x6669
	.word 0x7273
	.word 0x7420
	.word 0x6279
	.word 0x7465
Lt25:
	.word 0x2020
	.word 0x6c61
	.word 0x7374
	.word 0x2062
	.word 0x7974
	.word 0x6520
	.space 8
	.globl _CHATKTE
	.stabs "_CHATKTE",0x2a,0,0,0
_CHATKTE:
	sax 0
	jpl i Lp99
	.word 2
	.word Lv0
	.word 1001
	.word 0
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp100
	stf ,x 7
	saa 50
	swap cld sa dd
	ldt Lp101
	stf ,x 10
	jpl i Lp102
	jpl i Lp103
	lda Lp104
	sta i Lp105
	ldx ,b -126
	stz ,x 6
	jpl i Lp106
	jpl i Lp103
	sta ,b -121
	ldx ,b -126
	lda ,x 7
	sta i Lp107
	lda ,b -121
	sta ,b -122
	saa 8
	swap cld sa dd
	ldt Lp108
	stf ,x 6
	lda ,b -122
	sta ,x 9
	stz ,x 10
	jpl i Lp109
	jpl i Lp103
	ldx ,b -126
	stz ,x 6
	lda i Lp107
	sta ,x 7
	jpl i Lp110
	jpl i Lp103
	sta ,b -121
	ldx ,b -126
	ldd ,x 8
	std i Lp111
	lda ,b -121
	sta ,b -122
	saa 8
	swap cld sa dd
	ldt Lp112
	stf ,x 6
	lda ,b -122
	sta ,x 9
	stz ,x 10
	jpl i Lp109
	jpl i Lp103
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp113
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp114
	stf ,x 10
	jpl i Lp102
	jpl i Lp103
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp115
	stf ,x 7
	saa 32
	swap cld sa dd
	ldt Lp116
	stf ,x 10
	jpl i Lp102
	jpl i Lp103
	ldx ,b -126
	stz ,x 6
	saa 20
	sta ,x 7
	jpl i Lp117
	jpl i Lp103
	saa 20
	ldx ,b -126
	sta ,x 6
	jpl i Lp118
	jpl i Lp103
	saa 7
	swap cld sa dd
	ldt Lp119
	ldx ,b -126
	stf ,x 6
	lda i Lp120
	sta ,x 9
	stz ,x 10
	jpl i Lp109
	jpl i Lp103
	saa 7
	swap cld sa dd
	ldt Lp121
	ldx ,b -126
	stf ,x 6
	lda i Lp122
	sta ,x 9
	stz ,x 10
	jpl i Lp109
	jpl i Lp103
	saa 7
	swap cld sa dd
	ldt Lp123
	ldx ,b -126
	stf ,x 6
	lda i Lp124
	jmp Lk8
Lp99:	.word _5INIT
Lp100:	.word Lt26
Lp101:	.word Lt27
Lp102:	.word _5UTBY
Lp103:	.word _5ERET
Lp104:	.word 512
Lp105:	.word Lv7
Lp106:	.word _XMPFOPN
Lp107:	.word Lv5
Lp108:	.word Lt28
Lp109:	.word Lr54
Lp110:	.word _XMPFP2M
Lp111:	.word Lv6
Lp112:	.word Lt29
Lp113:	.word Lt30
Lp114:	.word Lt31
Lp115:	.word Lt32
Lp116:	.word Lt33
Lp117:	.word Lr55
Lp118:	.word Lr57
Lp119:	.word Lt34
Lp120:	.word Lv8
Lp121:	.word Lt35
Lp122:	.word Lv9
Lp123:	.word Lt36
Lp124:	.word Lv10
Lk8:
	sta ,x 9
	stz ,x 10
	jpl i Lp109
	jpl i Lp103
	ldx ,b -126
	stz ,x 6
	jpl i Lp127
	jpl i Lp103
	ldx ,b -126
	stz ,x 6
	saa 20
	sta ,x 7
	saa 14
	swap cld sa dd
	ldt Lp128
	stf ,x 8
	jpl i Lp129
	jpl i Lp103
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 24
	sta ,x 7
	jpl i Lp117
	jpl i Lp103
	saa 24
	ldx ,b -126
	sta ,x 6
	jpl i Lp118
	jpl i Lp103
	ldx ,b -126
	stz ,x 6
	jpl i Lp127
	jpl i Lp103
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 24
	sta ,x 7
	saa 14
	swap cld sa dd
	ldt Lp132
	stf ,x 8
	jpl i Lp129
	jpl i Lp103
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 28
	sta ,x 7
	jpl i Lp117
	jpl i Lp103
	saa 28
	ldx ,b -126
	sta ,x 6
	jpl i Lp118
	jpl i Lp103
	ldx ,b -126
	stz ,x 6
	jpl i Lp127
	jpl i Lp103
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 28
	sta ,x 7
	saa 14
	swap cld sa dd
	ldt Lp133
	stf ,x 8
	jpl i Lp129
	jpl i Lp103
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp134
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp135
	stf ,x 10
	jpl i Lp102
	jpl i Lp103
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp137
	stf ,x 7
	saa 35
	swap cld sa dd
	ldt Lp138
	stf ,x 10
	jpl i Lp102
	jpl i Lp103
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 32
	sta ,x 7
	jpl i Lp117
	jpl i Lp103
	saa 32
	ldx ,b -126
	sta ,x 6
	jpl i Lp118
	jpl i Lp126
	saa 4
	ldx ,b -126
	sta ,x 6
	saa 36
	sta ,x 7
	jpl i Lp117
	jpl i Lp126
	saa 36
	ldx ,b -126
	sta ,x 6
	jpl i Lp118
	jpl i Lp126
	ldx ,b -126
	stz ,x 6
	jmp Lk9
Lp126:	.word _5ERET
Lp127:	.word Lr58
Lp128:	.word Lt37
Lp129:	.word Lr60
Lp132:	.word Lt38
Lp133:	.word Lt39
Lp134:	.word Lt40
Lp135:	.word Lt41
Lp137:	.word Lt42
Lp138:	.word Lt43
Lk9:
	jpl i Lp127
	jpl i Lp126
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 32
	sta ,x 7
	saa 23
	swap cld sa dd
	ldt Lp141
	stf ,x 8
	jpl i Lp129
	jpl i Lp126
	ldx ,b -126
	stz ,x 6
	jpl i Lp127
	jpl i Lp126
	saa 4
	ldx ,b -126
	sta ,x 6
	saa 36
	sta ,x 7
	saa 24
	swap cld sa dd
	ldt Lp143
	stf ,x 8
	jpl i Lp129
	jpl i Lp126
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp144
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp145
	stf ,x 10
	jpl i Lp146
	jpl i Lp126
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp147
	stf ,x 7
	saa 46
	swap cld sa dd
	ldt Lp148
	stf ,x 10
	jpl i Lp146
	jpl i Lp126
	saa 5
	ldx ,b -126
	sta ,x 6
	saa 40
	sta ,x 7
	jpl i Lp149
	jpl i Lp126
	saa 40
	ldx ,b -126
	sta ,x 6
	jpl i Lp150
	jpl i Lp126
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp127
	jpl i Lp126
	saa 5
	ldx ,b -126
	sta ,x 6
	saa 40
	sta ,x 7
	saa 23
	swap cld sa dd
	ldt Lp151
	stf ,x 8
	jpl i Lp129
	jpl i Lp126
	ldx ,b -126
	stz ,x 6
	saa 44
	sta ,x 7
	jpl i Lp149
	jpl i Lp126
	saa 44
	ldx ,b -126
	sta ,x 6
	jpl i Lp150
	jpl i Lp126
	saa 13
	swap cld sa dd
	ldt Lp152
	ldx ,b -126
	stf ,x 6
	lda i Lp153
	sta ,x 9
	stz ,x 10
	jpl i Lp154
	jpl i Lp126
	saa 13
	swap cld sa dd
	ldt Lp155
	ldx ,b -126
	stf ,x 6
	lda i Lp156
	sta ,x 9
	stz ,x 10
	jpl i Lp154
	jpl i Lp126
	saa 13
	swap cld sa dd
	ldt Lp157
	ldx ,b -126
	stf ,x 6
	lda i Lp158
	sta ,x 9
	stz ,x 10
	jpl i Lp154
	jpl i Lp140
	saa 1
	jmp Lk10
Lp140:	.word _5ERET
Lp141:	.word Lt44
Lp143:	.word Lt45
Lp144:	.word Lt46
Lp145:	.word Lt47
Lp146:	.word _5UTBY
Lp147:	.word Lt48
Lp148:	.word Lt49
Lp149:	.word Lr55
Lp150:	.word Lr57
Lp151:	.word Lt50
Lp152:	.word Lt51
Lp153:	.word Lv8
Lp154:	.word Lr54
Lp155:	.word Lt52
Lp156:	.word Lv9
Lp157:	.word Lt53
Lp158:	.word Lv10
Lk10:
	ldx ,b -126
	sta ,x 6
	saa 48
	sta ,x 7
	jpl i Lp149
	jpl i Lp140
	saa 48
	ldx ,b -126
	sta ,x 6
	jpl i Lp150
	jpl i Lp140
	ldx ,b -126
	stz ,x 6
	lda i Lp162
	sta ,x 7
	jpl i Lp163
	jpl i Lp140
	sta i Lp164
	saa 11
	swap cld sa dd
	ldt Lp165
	ldx ,b -126
	stf ,x 6
	lda i Lp164
	sta ,x 9
	stz ,x 10
	jpl i Lp154
	jpl i Lp140
	ldx ,b -126
	stz ,x 6
	jpl i Lp167
	jpl i Lp140
	ldx ,b -126
	stz ,x 6
	saa 44
	sta ,x 7
	saa 23
	swap cld sa dd
	ldt Lp168
	stf ,x 8
	jpl i Lp169
	jpl i Lp140
	ldx ,b -126
	stz ,x 6
	jpl i Lp167
	jpl i Lp140
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 48
	sta ,x 7
	saa 23
	swap cld sa dd
	ldt Lp170
	stf ,x 8
	jpl i Lp169
	jpl i Lp140
	ldx ,b -126
	stz ,x 6
	lda i Lp171
	sta ,x 7
	jpl i Lp172
	jpl i Lp140
	sta ,b -122
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp173
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp174
	stf ,x 10
	jpl i Lp146
	jpl i Lp140
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp176
	stf ,x 7
	saa 6
	swap cld sa dd
	ldt Lp177
	stf ,x 10
	jpl i Lp146
	jpl i Lp140
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp178
	stf ,x 7
	lda i Lp179
	.word 0154760
	std ,x 10
	jpl i Lp180
	jpl i Lp140
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp181
	stf ,x 7
	saa 8
	swap cld sa dd
	ldt Lp182
	stf ,x 10
	jpl i Lp146
	jpl i Lp188
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp183
	stf ,x 7
	lda i Lp184
	.word 0154760
	std ,x 10
	jpl i Lp180
	jpl i Lp188
	saa 1
	jmp Lk11
Lp160:	.word _5ERET
Lp162:	.word Lv20
Lp163:	.word _XMPFREL
Lp164:	.word Lv13
Lp165:	.word Lt54
Lp167:	.word Lr58
Lp168:	.word Lt55
Lp169:	.word Lr60
Lp170:	.word Lt56
Lp171:	.word Lv5
Lp172:	.word _XMPFCLS
Lp173:	.word Lt57
Lp174:	.word Lt58
Lp176:	.word Lt59
Lp177:	.word Lt60
Lp178:	.word Lt61
Lp179:	.word Lv21
Lp180:	.word _5UTI4
Lp181:	.word Lt62
Lp182:	.word Lt63
Lp183:	.word Lt64
Lp184:	.word Lv22
Lk11:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp185
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp186
	stf ,x 10
	jpl i Lp187
	jpl i Lp160
	lda i Lp184
	jaf Ll26
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp190
	stf ,x 7
	saa 42
	swap cld sa dd
	ldt Lp191
	stf ,x 10
	jpl i Lp187
	jpl i Lp160
	jmp Ll25
Ll26:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp193
	stf ,x 7
	saa 41
	swap cld sa dd
	ldt Lp194
	stf ,x 10
	jpl i Lp187
	jpl i Lp160
Ll25:
	jpl i Lp195
Lp185:	.word Lt65
Lp186:	.word Lt66
Lp187:	.word _5UTBY
Lp188:	.word _5ERET
Lp190:	.word Lt67
Lp191:	.word Lt68
Lp193:	.word Lt69
Lp194:	.word Lt70
Lp195:	.word _5QUIT
Lt26:
	.word 0x414c
Lt27:
	.word 0x4348
	.word 0x4154
	.word 0x4b54
	.word 0x202d
	.word 0x2074
	.word 0x6865
	.word 0x206b
	.word 0x6572
	.word 0x6e65
	.word 0x6c20
	.word 0x7365
	.word 0x6e64
	.word 0x2f72
	.word 0x6563
	.word 0x6569
	.word 0x7665
	.word 0x2070
	.word 0x6174
	.word 0x682c
	.word 0x2062
	.word 0x7920
	.word 0x6c6f
	.word 0x6f70
	.word 0x6261
	.word 0x636b
	.word 0x2400
Lt28:
	.word 0x6f70
	.word 0x656e
	.word 0x2070
	.word 0x6f72
	.word 0x7400
Lt29:
	.word 0x6f77
	.word 0x6e20
	.word 0x6d61
	.word 0x6769
	.word 0x6300
Lt30:
	.word 0x414c
Lt31:
	.word 0x2400
Lt32:
	.word 0x414c
Lt33:
	.word 0x7068
	.word 0x6173
	.word 0x6520
	.word 0x3120
	.word 0x2d20
	.word 0x7365
	.word 0x7175
	.word 0x656e
	.word 0x7469
	.word 0x616c
	.word 0x2c20
	.word 0x706f
	.word 0x7274
	.word 0x2071
	.word 0x7569
	.word 0x6574
	.word 0x2400
Lt34:
	.word 0x7031
	.word 0x2041
	.word 0x2067
	.word 0x6574
Lt35:
	.word 0x7031
	.word 0x2041
	.word 0x2077
	.word 0x7269
Lt36:
	.word 0x7031
	.word 0x2041
	.word 0x2073
	.word 0x6e64
Lt37:
	.word 0x7031
	.word 0x206d
	.word 0x7367
	.word 0x2041
	.word 0x206c
	.word 0x656e
	.word 0x2032
	.word 0x3000
Lt38:
	.word 0x7031
	.word 0x206d
	.word 0x7367
	.word 0x2042
	.word 0x206c
	.word 0x656e
	.word 0x2032
	.word 0x3400
Lt39:
	.word 0x7031
	.word 0x206d
	.word 0x7367
	.word 0x2043
	.word 0x206c
	.word 0x656e
	.word 0x2032
	.word 0x3800
Lt40:
	.word 0x414c
Lt41:
	.word 0x2400
Lt42:
	.word 0x414c
Lt43:
	.word 0x7068
	.word 0x6173
	.word 0x6520
	.word 0x3220
	.word 0x2d20
	.word 0x7477
	.word 0x6f20
	.word 0x7175
	.word 0x6575
	.word 0x6564
	.word 0x2062
	.word 0x6566
	.word 0x6f72
	.word 0x6520
	.word 0x7265
	.word 0x6164
	.word 0x696e
	.word 0x6724
Lt44:
	.word 0x7032
	.word 0x2066
	.word 0x6972
	.word 0x7374
	.word 0x206f
	.word 0x7574
	.word 0x2069
	.word 0x7320
	.word 0x4420
	.word 0x6c65
	.word 0x6e20
	.word 0x3332
Lt45:
	.word 0x7032
	.word 0x2073
	.word 0x6563
	.word 0x6f6e
	.word 0x6420
	.word 0x6f75
	.word 0x7420
	.word 0x6973
	.word 0x2045
	.word 0x206c
	.word 0x656e
	.word 0x2033
	.word 0x3600
Lt46:
	.word 0x414c
Lt47:
	.word 0x2400
Lt48:
	.word 0x414c
Lt49:
	.word 0x7068
	.word 0x6173
	.word 0x6520
	.word 0x3320
	.word 0x2d20
	.word 0x7265
	.word 0x706c
	.word 0x7920
	.word 0x6275
	.word 0x696c
	.word 0x7420
	.word 0x7768
	.word 0x696c
	.word 0x6520
	.word 0x616e
	.word 0x2061
	.word 0x7272
	.word 0x6976
	.word 0x616c
	.word 0x2069
	.word 0x7320
	.word 0x4845
	.word 0x4c44
	.word 0x2400
Lt50:
	.word 0x7033
	.word 0x2061
	.word 0x7272
	.word 0x6976
	.word 0x616c
	.word 0x2046
	.word 0x206c
	.word 0x656e
	.word 0x2034
	.word 0x3020
	.word 0x6865
	.word 0x6c64
Lt51:
	.word 0x7033
	.word 0x2072
	.word 0x6570
	.word 0x6c79
	.word 0x2041
	.word 0x2067
	.word 0x6574
Lt52:
	.word 0x7033
	.word 0x2072
	.word 0x6570
	.word 0x6c79
	.word 0x2041
	.word 0x2077
	.word 0x7269
Lt53:
	.word 0x7033
	.word 0x2072
	.word 0x6570
	.word 0x6c79
	.word 0x2041
	.word 0x2073
	.word 0x6e64
Lt54:
	.word 0x7033
	.word 0x2072
	.word 0x656c
	.word 0x6561
	.word 0x7365
	.word 0x2046
Lt55:
	.word 0x7033
	.word 0x2072
	.word 0x6570
	.word 0x6c79
	.word 0x2041
	.word 0x206c
	.word 0x656e
	.word 0x2034
	.word 0x3420
	.word 0x696e
	.word 0x7461
	.word 0x6374
Lt56:
	.word 0x7033
	.word 0x2072
	.word 0x6570
	.word 0x6c79
	.word 0x2042
	.word 0x206c
	.word 0x656e
	.word 0x2034
	.word 0x3820
	.word 0x696e
	.word 0x7461
	.word 0x6374
Lt57:
	.word 0x414c
Lt58:
	.word 0x2400
Lt59:
	.word 0x414c
Lt60:
	.word 0x7061
	.word 0x7373
	.word 0x6564
	.word 0x2000
Lt61:
	.word 0x4900
Lt62:
	.word 0x414c
Lt63:
	.word 0x2020
	.word 0x6661
	.word 0x696c
	.word 0x6564
	.word 0x2000
Lt64:
	.word 0x4900
Lt65:
	.word 0x414c
Lt66:
	.word 0x2400
Lt67:
	.word 0x414c
Lt68:
	.word 0x6b65
	.word 0x726e
	.word 0x656c
	.word 0x2070
	.word 0x6174
	.word 0x6820
	.word 0x6973
	.word 0x2067
	.word 0x6f6f
	.word 0x6420
	.word 0x2d20
	.word 0x7468
	.word 0x6520
	.word 0x6275
	.word 0x6720
	.word 0x6973
	.word 0x2065
	.word 0x6c73
	.word 0x6577
	.word 0x6865
	.word 0x7265
	.word 0x2400
Lt69:
	.word 0x414c
Lt70:
	.word 0x4b45
	.word 0x524e
	.word 0x454c
	.word 0x2050
	.word 0x4154
	.word 0x4820
	.word 0x4d49
	.word 0x5342
	.word 0x4548
	.word 0x4156
	.word 0x4553
	.word 0x202d
	.word 0x2072
	.word 0x6561
	.word 0x6420
	.word 0x7768
	.word 0x6963
	.word 0x6820
	.word 0x7068
	.word 0x6173
	.word 0x6524
