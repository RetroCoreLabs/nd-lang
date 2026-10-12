# module CHATMON: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 601
Lv1:			# KADMSTAT
	.word 0x0020
Lv2:			# KADMREPL
	.word 0x0021
Lv3:			# KADMSTOP
	.word 0x0022
Lv4:			# KADMTRUNK
	.word 0x0023
Lv5:			# KADMUNTRNK
	.word 0x0024
Lv6:			# KADMTRUNKS
	.word 0x0025
Lv7:			# KADMINIT
	.word 0x0026
Lv8:			# KADMNAME
	.word 0x0027
Lv9:			# KADMLOCK
	.word 0x0028
Lv10:			# KADMOPEN
	.word 0x0029
Lv11:			# KADMDROP
	.word 0x002a
Lv12:			# KADMMBRS
	.word 0x002b
Lv13:			# ADMNAME
	.word 0x4348
	.word 0x4154
	.word 0x2d41
	.word 0x444d
	.word 0x494e
Lv14:			# LENADMNAME
	.word 0x000a
Lv15:			# OPERNAME
	.word 0x4f50
	.word 0x4552
Lv16:			# LENOPERNAME
	.word 0x0004
Lv17:			# MYPORT
	.space 1
Lv18:			# RETURNSTATUS
	.space 1
Lv19:			# HERESYSTEM
Lv20:			# OFFSET
	.space 1
Lv21:			# ULENGTH
	.space 1
Lv22:			# WLENGTH
	.space 1
Lv23:			# LENGTH
	.space 1
Lv24:			# MSGTYPE
	.space 1
Lv25:			# REMOTEPORTHASH
	.space 1
Lv26:			# NBYTES
	.space 1
Lv27:			# WAITFLAGS
	.space 1
Lv28:			# REPLYKIND
	.space 1
Lv29:			# REPLYTEXTLEN
	.space 1
Lv30:			# REPLYNAMELEN
	.space 1
Lv31:			# LEAVING
	.space 1
Lv32:			# VEXIT
	.word 0x4558
	.word 0x4954
Lv33:			# VHELP
	.word 0x3f00
Lv34:			# VHELPWORD
	.word 0x4845
	.word 0x4c50
Lv35:			# VSTATUS
	.word 0x5354
	.word 0x4154
	.word 0x5553
Lv36:			# VSTOP
	.word 0x5354
	.word 0x4f50
Lv37:			# VSTART
	.word 0x5354
	.word 0x4152
	.word 0x5400
Lv38:			# VRESTART
	.word 0x5245
	.word 0x5354
	.word 0x4152
	.word 0x5400
Lv39:			# VSTARTTRUNK
	.word 0x5354
	.word 0x4152
	.word 0x542d
	.word 0x5452
	.word 0x554e
	.word 0x4b00
Lv40:			# VSTOPTRUNK
	.word 0x5354
	.word 0x4f50
	.word 0x2d54
	.word 0x5255
	.word 0x4e4b
Lv41:			# VRESTTRUNK
	.word 0x5245
	.word 0x5354
	.word 0x4152
	.word 0x542d
	.word 0x5452
	.word 0x554e
	.word 0x4b00
Lv42:			# VLISTTRUNKS
	.word 0x4c49
	.word 0x5354
	.word 0x2d54
	.word 0x5255
	.word 0x4e4b
	.word 0x5300
Lv43:			# VINIT
	.word 0x494e
	.word 0x4954
	.word 0x4941
	.word 0x4c49
	.word 0x5a45
Lv44:			# VSETNAME
	.word 0x5345
	.word 0x542d
	.word 0x4e41
	.word 0x4d45
Lv45:			# VLOCKTRUNKS
	.word 0x4c4f
	.word 0x434b
	.word 0x2d54
	.word 0x5255
	.word 0x4e4b
	.word 0x5300
Lv46:			# VUNLOCKTRK
	.word 0x554e
	.word 0x4c4f
	.word 0x434b
	.word 0x2d54
	.word 0x5255
	.word 0x4e4b
	.word 0x5300
Lv47:			# VDROPMBR
	.word 0x4452
	.word 0x4f50
	.word 0x2d4d
	.word 0x454d
	.word 0x4245
	.word 0x5200
Lv48:			# VLISTMBR
	.word 0x4c49
	.word 0x5354
	.word 0x2d4d
	.word 0x454d
	.word 0x4245
	.word 0x5200
Lv49:			# I
	.space 1
Lv50:			# CNONE
	.word 0x0000
Lv51:			# CEXIT
	.word 0x0001
Lv52:			# CHELP
	.word 0x0002
Lv53:			# CSTATUS
	.word 0x0003
Lv54:			# CSTOP
	.word 0x0004
Lv55:			# CSTART
	.word 0x0005
Lv56:			# CRESTART
	.word 0x0006
Lv57:			# CSTARTTRUNK
	.word 0x0007
Lv58:			# CSTOPTRUNK
	.word 0x0008
Lv59:			# CRESTTRUNK
	.word 0x0009
Lv60:			# CLISTTRUNKS
	.word 0x000a
Lv61:			# CINIT
	.word 0x000b
Lv62:			# CSETNAME
	.word 0x000c
Lv63:			# CLOCKTRUNKS
	.word 0x000d
Lv64:			# CUNLOCKTRK
	.word 0x000e
Lv65:			# CDROPMBR
	.word 0x000f
Lv66:			# CLISTMBR
	.word 0x0010
Lv67:			# RTPROGNAME
	.word 0x4348
	.word 0x4154
	.word 0x5345
	.word 0x5200
Lv68:			# RTADDR
	.space 1
Lv69:			# CMDID
	.space 1
Lv70:			# CMDCOUNT
	.space 1
Lv71:			# CMDWORDLEN
	.space 1
Lv72:			# HYPHENCH
	.word 0x002d
Lv73:			# SPACECH
	.word 0x0020
Lv74:			# QUESTCH
	.word 0x003f
Lv75:			# AT
	.space 1
Lv76:			# CH
	.space 1
Lv77:			# MAXLINE
	.word 0x0050
Lv78:			# LINEREADY
	.space 1
Lv79:			# RAWCH
	.space 1
Lv80:			# OWNTERMINAL
	.word 0x0001
Lv81:			# PARITYMASK
	.word 0x007f
Lv82:			# CARRIAGERET
	.word 0x000d
Lv83:			# EMPTYINPUT
	.word 0x0003
Lv84:			# LETTERBUF
	.space 32
Lv85:			# OUTBUF
	.space 128
Lv86:			# INBUF
	.space 256
Lv87:			# LINEBUF
	.space 40
Lv88:			# ONEBYTE
	.word 0x2000
Lv89:			# LINEBREAK
	.word 0x000a
Lr55:			# SHOWSTATUS
Ll0:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1
	stf ,x 7
	ldf ,b -122
	stf ,x 10
	jpl i Lp2
	jpl i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	saa 5
	swap cld sa dd
	ldt Lp5
	stf ,x 10
	jpl i Lp2
	jpl i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp3
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp8
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp9
	stf ,x 10
	jpl i Lp2
	jpl i Lp3
	jpl i Lp10
Lp0:	.word _5ENTR
Lp1:	.word Lt0
Lp2:	.word _5UTBY
Lp3:	.word _5ERET
Lp4:	.word Lt1
Lp5:	.word Lt2
Lp6:	.word Lt3
Lp7:	.word _5UTI4
Lp8:	.word Lt4
Lp9:	.word Lt5
Lp10:	.word _5LEAV
Lt0:
	.word 0x414c
Lt1:
	.word 0x414c
	.word 0x3600
Lt2:
	.word 0x2073
	.word 0x7420
	.word 0x3d20
Lt3:
	.word 0x4936
Lt4:
	.word 0x414c
	.word 0x3100
Lt5:
	.word 0x2400
Lr56:			# BUILDADMIN
Ll5:
	copy ad1 sl dx
	jpl i Lp11
	.word 6
	lda ,b -122
	sax 0
	ldt Lp12
	sbyt
	lda i Lp13
	sax 1
	ldt Lp12
	sbyt
	stz ,b -120
	lda i Lp13
	aaa -1
	sta ,b -118
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll4
Ll3:
	saa 2
	add ,b -120
	sta ,b -117
	ldx ,b -120
	ldt Lp15
	lbyt
	ldx ,b -117
	ldt Lp12
	sbyt
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -118
	skp dx eql st
	jmp Ll3
Ll4:
Ll1:
Ll2:
	saa 2
	add i Lp13
	sta ,b -119
	copy sa dx
	ldt Lp12
	saa 0
	sbyt
	aax 1
	ldt Lp12
	saa 0
	sbyt
	lda ,b -119
	aaa 2
	jpl i Lp16
Lp11:	.word _5ENTR
Lp12:	.word Lv85
Lp13:	.word Lv16
Lp15:	.word Lv15
Lp16:	.word _5LEAV
Lr57:			# SENDADMIN
Ll12:
	copy ad1 sl dx
	jpl i Lp17
	.word 3
	saa 63
	swap cld sa dd
	ldt Lp18
	ldx ,b -126
	stf ,x 6
	saa 64
	sta ,x 9
	lda i Lp19
	sta ,x 10
	saa 123
	sta ,x 11
	saa -1
	swap cld sa dd
	ldt Lp20
	stf ,x 12
	saa 9
	swap cld sa dd
	ldt Lp21
	stf ,x 15
	jpl i Lp22
	jpl i Lp23
	sta ,b -120
	ldx ,b -126
	lda ,x 10
	sta i Lp19
	lda ,b -120
	sta i Lp24
	jaz Ll7
	saa 6
	swap cld sa dd
	ldt Lp26
	stf ,x 6
	lda i Lp24
	sta ,x 9
	jpl i Lp27
	jpl i Lp23
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp28
	stf ,x 7
	saa 43
	swap cld sa dd
	ldt Lp29
	stf ,x 10
	jpl i Lp30
	jpl i Lp44
	jpl i Lp48
Ll7:
Ll6:
	ldx ,b -126
	stz ,x 6
	lda Lp32
	sta ,x 7
	jpl i Lp33
	jpl i Lp44
	sta ,b -120
	ldx ,b -126
	lda ,x 8
	sta ,b -121
	lda ,b -120
	sta i Lp24
	jaz Ll9
	saa 6
	swap cld sa dd
	ldt Lp35
	stf ,x 6
	lda i Lp24
	sta ,x 9
	jpl i Lp47
	jpl i Lp44
	jpl i Lp48
Ll9:
Ll8:
	lda i Lp19
	sta i Lp36
	ldx ,b -126
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp18
	radd st da
	sta ,x 8
	stz ,x 9
	lda i Lp36
	sta ,x 10
	jpl i Lp37
	jpl i Lp44
	sta ,b -120
	ldx ,b -126
	lda ,x 11
	sta i Lp38
	lda ,b -120
	sta i Lp24
	lda ,b -122
	sta ,x 6
	jpl i Lp39
	jpl i Lp44
	sta i Lp40
	ldx ,b -126
	stz ,x 6
	lda i Lp38
	sta ,x 7
	sat 0
	sht shr 1
	lda Lp41
	radd st da
	sta ,x 8
	stz ,x 9
	lda i Lp40
	sta ,x 10
	jpl i Lp37
	jpl i Lp44
	sta ,b -120
	ldx ,b -126
	lda ,x 11
	sta i Lp19
	lda ,b -120
	sta i Lp24
	stz ,x 6
	lda ,b -121
	jmp Lk2
Lp17:	.word _5ENTR
Lp18:	.word Lv84
Lp19:	.word Lv20
Lp20:	.word Lv19
Lp21:	.word Lv13
Lp22:	.word _XMPBLET
Lp23:	.word _5ERET
Lp24:	.word Lv18
Lp26:	.word Lt6
Lp27:	.word Lr55
Lp28:	.word Lt7
Lp29:	.word Lt8
Lp30:	.word _5UTBY
Lp31:	.word _5LEAV
Lp32:	.word 200
Lp33:	.word _XMPFGET
Lp35:	.word Lt9
Lp36:	.word Lv21
Lp37:	.word _XMPFWRI
Lp38:	.word Lv22
Lp39:	.word Lr56
Lp40:	.word Lv23
Lp41:	.word Lv85
Lk2:
	sta ,x 7
	lda i Lp42
	sta ,x 8
	jpl i Lp43
	jpl i Lp23
	sta i Lp24
	jaz Ll11
	saa 6
	swap cld sa dd
	ldt Lp46
	ldx ,b -126
	stf ,x 6
	lda i Lp24
	sta ,x 9
	jpl i Lp27
	jpl i Lp23
Ll11:
Ll10:
	jpl i Lp31
Lp42:	.word Lv17
Lp43:	.word _XMPROUT
Lp44:	.word _5ERET
Lp46:	.word Lt10
Lp47:	.word Lr55
Lp48:	.word _5LEAV
Lt6:
	.word 0x786d
	.word 0x7062
	.word 0x6c65
	.word 0x7400
Lt7:
	.word 0x414c
	.word 0x3434
Lt8:
	.word 0x7468
	.word 0x6520
	.word 0x6368
	.word 0x6174
	.word 0x2073
	.word 0x6572
	.word 0x7665
	.word 0x7220
	.word 0x646f
	.word 0x6573
	.word 0x206e
	.word 0x6f74
	.word 0x2061
	.word 0x6e73
	.word 0x7765
	.word 0x7220
	.word 0x2d20
	.word 0x7472
	.word 0x7920
	.word 0x5354
	.word 0x4152
	.word 0x5424
Lt9:
	.word 0x786d
	.word 0x7066
	.word 0x6765
	.word 0x7400
Lt10:
	.word 0x786d
	.word 0x7072
	.word 0x6f75
	.word 0x7400
Lr58:			# BLDARGMSG
Ll23:
	copy ad1 sl dx
	jpl i Lp49
	.word 8
	lda ,b -122
	sax 0
	ldt Lp50
	sbyt
	lda i Lp51
	sax 1
	ldt Lp50
	sbyt
	stz ,b -120
	lda i Lp51
	aaa -1
	sta ,b -116
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll16
Ll15:
	saa 2
	add ,b -120
	sta ,b -115
	ldx ,b -120
	ldt Lp53
	lbyt
	ldx ,b -115
	ldt Lp50
	sbyt
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -116
	skp dx eql st
	jmp Ll15
Ll16:
Ll13:
Ll14:
	saa 2
	add i Lp51
	sta ,b -119
	lda i Lp54
	aaa 1
	sta ,b -118
	lda i Lp55
	sub ,b -118
	sta ,b -117
	jap Ll18
	stz ,b -117
Ll18:
Ll17:
	ldx ,b -119
	ldt Lp50
	saa 0
	sbyt
	aax 1
	lda ,b -117
	ldt Lp50
	sbyt
	lda ,b -119
	aaa 2
	sta ,b -119
	saa 1
	sta ,b -120
	ldt ,b -117
	skp dt gre sa
	jmp Ll22
Ll21:
	lda ,b -118
	add ,b -120
	aaa -1
	copy sa dx
	ldt Lp58
	lbyt
	ldx ,b -119
	ldt Lp50
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -117
	skp dx eql st
	jmp Ll21
Ll22:
Ll19:
Ll20:
	lda ,b -119
	jpl i Lp59
Lp49:	.word _5ENTR
Lp50:	.word Lv85
Lp51:	.word Lv16
Lp53:	.word Lv15
Lp54:	.word Lv71
Lp55:	.word Lv75
Lp58:	.word Lv87
Lp59:	.word _5LEAV
Lr59:			# SNDARGMSG
Ll30:
	copy ad1 sl dx
	jpl i Lp60
	.word 3
	saa 63
	swap cld sa dd
	ldt Lp61
	ldx ,b -126
	stf ,x 6
	saa 64
	sta ,x 9
	lda i Lp62
	sta ,x 10
	saa 123
	sta ,x 11
	saa -1
	swap cld sa dd
	ldt Lp63
	stf ,x 12
	saa 9
	swap cld sa dd
	ldt Lp64
	stf ,x 15
	jpl i Lp65
	jpl i Lp66
	sta ,b -120
	ldx ,b -126
	lda ,x 10
	sta i Lp62
	lda ,b -120
	sta i Lp67
	jaz Ll25
	saa 6
	swap cld sa dd
	ldt Lp69
	stf ,x 6
	lda i Lp67
	sta ,x 9
	jpl i Lp70
	jpl i Lp66
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp71
	stf ,x 7
	saa 43
	swap cld sa dd
	ldt Lp72
	stf ,x 10
	jpl i Lp73
	jpl i Lp87
	jpl i Lp91
Ll25:
Ll24:
	ldx ,b -126
	stz ,x 6
	lda Lp75
	sta ,x 7
	jpl i Lp76
	jpl i Lp87
	sta ,b -120
	ldx ,b -126
	lda ,x 8
	sta ,b -121
	lda ,b -120
	sta i Lp67
	jaz Ll27
	saa 6
	swap cld sa dd
	ldt Lp78
	stf ,x 6
	lda i Lp67
	sta ,x 9
	jpl i Lp90
	jpl i Lp87
	jpl i Lp91
Ll27:
Ll26:
	lda i Lp62
	sta i Lp79
	ldx ,b -126
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp61
	radd st da
	sta ,x 8
	stz ,x 9
	lda i Lp79
	sta ,x 10
	jpl i Lp80
	jpl i Lp87
	sta ,b -120
	ldx ,b -126
	lda ,x 11
	sta i Lp81
	lda ,b -120
	sta i Lp67
	lda ,b -122
	sta ,x 6
	jpl i Lp82
	jpl i Lp87
	sta i Lp83
	ldx ,b -126
	stz ,x 6
	lda i Lp81
	sta ,x 7
	sat 0
	sht shr 1
	lda Lp84
	radd st da
	sta ,x 8
	stz ,x 9
	lda i Lp83
	sta ,x 10
	jpl i Lp80
	jpl i Lp87
	sta ,b -120
	ldx ,b -126
	lda ,x 11
	sta i Lp62
	lda ,b -120
	sta i Lp67
	stz ,x 6
	lda ,b -121
	jmp Lk5
Lp60:	.word _5ENTR
Lp61:	.word Lv84
Lp62:	.word Lv20
Lp63:	.word Lv19
Lp64:	.word Lv13
Lp65:	.word _XMPBLET
Lp66:	.word _5ERET
Lp67:	.word Lv18
Lp69:	.word Lt11
Lp70:	.word Lr55
Lp71:	.word Lt12
Lp72:	.word Lt13
Lp73:	.word _5UTBY
Lp74:	.word _5LEAV
Lp75:	.word 200
Lp76:	.word _XMPFGET
Lp78:	.word Lt14
Lp79:	.word Lv21
Lp80:	.word _XMPFWRI
Lp81:	.word Lv22
Lp82:	.word Lr58
Lp83:	.word Lv23
Lp84:	.word Lv85
Lk5:
	sta ,x 7
	lda i Lp85
	sta ,x 8
	jpl i Lp86
	jpl i Lp66
	sta i Lp67
	jaz Ll29
	saa 6
	swap cld sa dd
	ldt Lp89
	ldx ,b -126
	stf ,x 6
	lda i Lp67
	sta ,x 9
	jpl i Lp70
	jpl i Lp66
Ll29:
Ll28:
	jpl i Lp74
Lp85:	.word Lv17
Lp86:	.word _XMPROUT
Lp87:	.word _5ERET
Lp89:	.word Lt15
Lp90:	.word Lr55
Lp91:	.word _5LEAV
Lt11:
	.word 0x786d
	.word 0x7062
	.word 0x6c65
	.word 0x7400
Lt12:
	.word 0x414c
	.word 0x3434
Lt13:
	.word 0x7468
	.word 0x6520
	.word 0x6368
	.word 0x6174
	.word 0x2073
	.word 0x6572
	.word 0x7665
	.word 0x7220
	.word 0x646f
	.word 0x6573
	.word 0x206e
	.word 0x6f74
	.word 0x2061
	.word 0x6e73
	.word 0x7765
	.word 0x7220
	.word 0x2d20
	.word 0x7472
	.word 0x7920
	.word 0x5354
	.word 0x4152
	.word 0x5424
Lt14:
	.word 0x786d
	.word 0x7066
	.word 0x6765
	.word 0x7400
Lt15:
	.word 0x786d
	.word 0x7072
	.word 0x6f75
	.word 0x7400
Lr60:			# SHOWANSWER
Ll43:
	copy ad1 sl dx
	jpl i Lp92
	.word 6
	lda i Lp93
	ldx ,b -126
	sta ,x 6
	lda i Lp94
	sta ,x 7
	jpl i Lp95
	jpl i Lp96
	sta ,b -120
	ldx ,b -126
	lda ,x 8
	sta i Lp97
	lda ,x 9
	sta i Lp98
	lda ,x 10
	sta ,b -122
	lda ,x 11
	sta i Lp99
	lda ,b -120
	sta i Lp100
	jaz Ll32
	sat 1
	skp da gre st
	jmp Ll44
	sat 6
	skp dt lst sa
	jmp Ll32
Ll44:
	saa 6
	swap cld sa dd
	ldt Lp103
	stf ,x 6
	lda i Lp100
	sta ,x 9
	jpl i Lp104
	jpl i Lp96
	jpl i Lp105
Ll32:
Ll31:
	ldx ,b -126
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp106
	radd st da
	sta ,x 8
	stz ,x 9
	lda i Lp99
	sta ,x 10
	jpl i Lp107
	jpl i Lp96
	sta ,b -120
	ldx ,b -126
	lda ,x 11
	sta i Lp108
	lda ,b -120
	sta i Lp100
	jaz Ll34
	saa 6
	swap cld sa dd
	ldt Lp110
	stf ,x 6
	lda i Lp100
	sta ,x 9
	jpl i Lp104
	jpl i Lp96
	jpl i Lp105
Ll34:
Ll33:
	sax 0
	ldt Lp106
	lbyt
	sta i Lp111
	ldt i Lp112
	skp da ueq st
	jmp Ll36
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp114
	stf ,x 7
	saa 16
	swap cld sa dd
	ldt Lp115
	stf ,x 10
	jpl i Lp116
	jpl i Lp96
	jpl i Lp105
Ll36:
Ll35:
	sax 1
	ldt Lp106
	lbyt
	sta i Lp117
	aaa 2
	sta ,b -121
	copy sa dx
	ldt Lp106
	lbyt
	sha 8
	aax 1
	ldt Lp106
	sta ,b -120
	lbyt
	add ,b -120
	sta i Lp118
	lda ,b -121
	aaa 2
	sta ,b -121
	stz i Lp119
	lda i Lp118
	aaa -1
	sta ,b -120
	copy sa dt
	lda i Lp119
	skp dt gre sa
	jmp Ll40
Ll39:
	lda ,b -121
	add i Lp119
	copy sa dx
	ldt Lp106
	lbyt
	ldt i Lp121
	jmp Lk7
Lp92:	.word _5ENTR
Lp93:	.word Lv27
Lp94:	.word Lv17
Lp95:	.word _XMPFRCV
Lp96:	.word _5ERET
Lp97:	.word Lv24
Lp98:	.word Lv25
Lp99:	.word Lv26
Lp100:	.word Lv18
Lp103:	.word Lt16
Lp104:	.word Lr55
Lp105:	.word _5LEAV
Lp106:	.word Lv86
Lp107:	.word _XMPFREA
Lp108:	.word Lv23
Lp110:	.word Lt17
Lp111:	.word Lv28
Lp112:	.word Lv2
Lp114:	.word Lt18
Lp115:	.word Lt19
Lp116:	.word _5UTBY
Lp117:	.word Lv30
Lp118:	.word Lv29
Lp119:	.word Lv49
Lp121:	.word Lv89
Lk7:
	skp da eql st
	jmp Ll42
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp123
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp124
	stf ,x 10
	jpl i Lp116
	jpl i Lp96
	jmp Ll41
Ll42:
	lda ,b -121
	add i Lp119
	copy sa dx
	ldt Lp106
	lbyt
	sta ,b -119
	stz ,b -118
Ll45:
	ldx ,b -118
	sat 0
	skp dt gre sx
	jmp Ll46
	lda ,b -119
	ldt Lp129
	sbyt
	copy ad1 sx da
	sta ,b -118
	jmp Ll45
Ll46:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp130
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp129
	stf ,x 10
	jpl i Lp116
	jpl i Lp96
Ll41:
	ldx i Lp119
	copy ad1 sx da
	sta i Lp119
	ldt ,b -120
	skp dx eql st
	jmp Ll39
Ll40:
Ll37:
Ll38:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp131
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp132
	stf ,x 10
	jpl i Lp116
	jpl i Lp96
	jpl i Lp105
Lp123:	.word Lt20
Lp124:	.word Lt21
Lp129:	.word Lv88
Lp130:	.word Lt22
Lp131:	.word Lt23
Lp132:	.word Lt24
Lt16:
	.word 0x786d
	.word 0x7066
	.word 0x7263
	.word 0x7600
Lt17:
	.word 0x786d
	.word 0x7066
	.word 0x7265
	.word 0x6100
Lt18:
	.word 0x414c
	.word 0x3137
Lt19:
	.word 0x756e
	.word 0x6578
	.word 0x7065
	.word 0x6374
	.word 0x6564
	.word 0x206b
	.word 0x696e
	.word 0x6420
	.word 0x2400
Lt20:
	.word 0x414c
	.word 0x3100
Lt21:
	.word 0x2400
Lt22:
	.word 0x414c
	.word 0x3100
Lt23:
	.word 0x414c
	.word 0x3100
Lt24:
	.word 0x2400
Lr61:			# READLINE
Ll59:
	copy ad1 sl dx
	jpl i Lp134
	.word 1
	stz i Lp135
	stz i Lp136
Ll47:
	stz i Lp137
	jmp Ll49
Ll50:
	copy sl dx
	stx ,b -122
	sta ,b -123
	ldt i Lp139
	skp da ueq st
	jmp Ll52
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp141
	stf ,x 7
	saa 11
	swap cld sa dd
	ldt Lp142
	stf ,x 10
	jpl i Lp143
	jpl i Lp144
Ll52:
Ll51:
	stz i Lp145
	jmp i ,b -122
Ll49:
	lda i Lp146
	ldx ,b -126
	sta ,x 6
	jpl i Lp147
	jpl Ll50
	sta i Lp145
	sta i Lp137
	and i Lp148
	sta i Lp137
	ldt i Lp149
	skp da eql st
	jmp Ll54
	saa 1
	sta i Lp136
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp151
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp152
	stf ,x 10
	jpl i Lp143
	jpl Ll50
Ll54:
Ll53:
	lda i Lp137
	jaz Ll48
	lda i Lp136
	jaf Ll48
	lda i Lp137
	sat 31
	skp dt lst sa
	jmp Ll56
	lda i Lp135
	ldt i Lp155
	skp da lst st
	jmp Ll58
	lda i Lp137
	ldx i Lp135
	ldt Lp157
	sbyt
	copy ad1 sx da
	sta i Lp135
Ll58:
Ll57:
Ll56:
Ll55:
	jmp Ll47
Ll48:
	jpl i Lp158
Lp134:	.word _5ENTR
Lp135:	.word Lv75
Lp136:	.word Lv78
Lp137:	.word Lv76
Lp139:	.word Lv83
Lp141:	.word Lt25
Lp142:	.word Lt26
Lp143:	.word _5UTBY
Lp144:	.word _5ERET
Lp145:	.word Lv79
Lp146:	.word Lv80
Lp147:	.word _MON1
Lp148:	.word Lv81
Lp149:	.word Lv82
Lp151:	.word Lt27
Lp152:	.word Lt28
Lp155:	.word Lv77
Lp157:	.word Lv87
Lp158:	.word _5LEAV
Lt25:
	.word 0x414c
	.word 0x3132
Lt26:
	.word 0x7265
	.word 0x6164
	.word 0x2066
	.word 0x6169
	.word 0x6c65
	.word 0x6424
Lt27:
	.word 0x414c
	.word 0x3100
Lt28:
	.word 0x2400
Lr62:			# SHOWHELP
Ll60:
	copy ad1 sl dx
	jpl i Lp159
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp160
	stf ,x 7
	saa 18
	swap cld sa dd
	ldt Lp161
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp164
	stf ,x 7
	saa 37
	swap cld sa dd
	ldt Lp165
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp166
	stf ,x 7
	saa 39
	swap cld sa dd
	ldt Lp167
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp168
	stf ,x 7
	saa 28
	swap cld sa dd
	ldt Lp169
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp170
	stf ,x 7
	saa 29
	swap cld sa dd
	ldt Lp171
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp172
	stf ,x 7
	saa 39
	swap cld sa dd
	ldt Lp173
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp174
	stf ,x 7
	saa 37
	swap cld sa dd
	ldt Lp175
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp176
	stf ,x 7
	saa 39
	swap cld sa dd
	ldt Lp177
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp178
	stf ,x 7
	saa 40
	swap cld sa dd
	ldt Lp179
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	jmp Lk10
Lp159:	.word _5ENTR
Lp160:	.word Lt29
Lp161:	.word Lt30
Lp162:	.word _5UTBY
Lp163:	.word _5ERET
Lp164:	.word Lt31
Lp165:	.word Lt32
Lp166:	.word Lt33
Lp167:	.word Lt34
Lp168:	.word Lt35
Lp169:	.word Lt36
Lp170:	.word Lt37
Lp171:	.word Lt38
Lp172:	.word Lt39
Lp173:	.word Lt40
Lp174:	.word Lt41
Lp175:	.word Lt42
Lp176:	.word Lt43
Lp177:	.word Lt44
Lp178:	.word Lt45
Lp179:	.word Lt46
Lk10:
	ldt Lp180
	stf ,x 7
	saa 42
	swap cld sa dd
	ldt Lp181
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp184
	stf ,x 7
	saa 40
	swap cld sa dd
	ldt Lp185
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp186
	stf ,x 7
	saa 48
	swap cld sa dd
	ldt Lp187
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp188
	stf ,x 7
	saa 50
	swap cld sa dd
	ldt Lp189
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp190
	stf ,x 7
	saa 44
	swap cld sa dd
	ldt Lp191
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp192
	stf ,x 7
	saa 54
	swap cld sa dd
	ldt Lp193
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp194
	stf ,x 7
	saa 52
	swap cld sa dd
	ldt Lp195
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp196
	stf ,x 7
	saa 46
	swap cld sa dd
	ldt Lp197
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp198
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp199
	stf ,x 10
	jpl i Lp202
	jpl i Lp203
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp200
	stf ,x 7
	saa 60
	swap cld sa dd
	ldt Lp201
	stf ,x 10
	jmp Lk11
Lp180:	.word Lt47
Lp181:	.word Lt48
Lp182:	.word _5UTBY
Lp183:	.word _5ERET
Lp184:	.word Lt49
Lp185:	.word Lt50
Lp186:	.word Lt51
Lp187:	.word Lt52
Lp188:	.word Lt53
Lp189:	.word Lt54
Lp190:	.word Lt55
Lp191:	.word Lt56
Lp192:	.word Lt57
Lp193:	.word Lt58
Lp194:	.word Lt59
Lp195:	.word Lt60
Lp196:	.word Lt61
Lp197:	.word Lt62
Lp198:	.word Lt63
Lp199:	.word Lt64
Lp200:	.word Lt65
Lp201:	.word Lt66
Lk11:
	jpl i Lp182
	jpl i Lp183
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp204
	stf ,x 7
	saa 36
	swap cld sa dd
	ldt Lp205
	stf ,x 10
	jpl i Lp182
	jpl i Lp183
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp206
	stf ,x 7
	saa 52
	swap cld sa dd
	ldt Lp207
	stf ,x 10
	jpl i Lp182
	jpl i Lp183
	jpl i Lp208
Lp202:	.word _5UTBY
Lp203:	.word _5ERET
Lp204:	.word Lt67
Lp205:	.word Lt68
Lp206:	.word Lt69
Lp207:	.word Lt70
Lp208:	.word _5LEAV
Lt29:
	.word 0x414c
	.word 0x3139
Lt30:
	.word 0x4348
	.word 0x4154
	.word 0x2d4d
	.word 0x4f4e
	.word 0x2063
	.word 0x6f6d
	.word 0x6d61
	.word 0x6e64
	.word 0x733a
	.word 0x2400
Lt31:
	.word 0x414c
	.word 0x3338
Lt32:
	.word 0x2020
	.word 0x5354
	.word 0x4154
	.word 0x5553
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x686f
	.word 0x7720
	.word 0x6974
	.word 0x2073
	.word 0x7461
	.word 0x6e64
	.word 0x7324
Lt33:
	.word 0x414c
	.word 0x3430
Lt34:
	.word 0x2020
	.word 0x5354
	.word 0x4f50
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x7374
	.word 0x6f70
	.word 0x2074
	.word 0x6865
	.word 0x2073
	.word 0x6572
	.word 0x7665
	.word 0x7224
Lt35:
	.word 0x414c
	.word 0x3239
Lt36:
	.word 0x2020
	.word 0x3f20
	.word 0x6f72
	.word 0x2048
	.word 0x454c
	.word 0x5020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x7468
	.word 0x6973
	.word 0x2400
Lt37:
	.word 0x414c
	.word 0x3330
Lt38:
	.word 0x2020
	.word 0x4558
	.word 0x4954
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x6c65
	.word 0x6176
	.word 0x6524
Lt39:
	.word 0x414c
	.word 0x3430
Lt40:
	.word 0x2020
	.word 0x5354
	.word 0x4152
	.word 0x5420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x7573
	.word 0x6520
	.word 0x4052
	.word 0x5420
	.word 0x4348
	.word 0x4154
	.word 0x5345
	.word 0x5224
Lt41:
	.word 0x414c
	.word 0x3338
Lt42:
	.word 0x2020
	.word 0x5245
	.word 0x5354
	.word 0x4152
	.word 0x5420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x7374
	.word 0x6f70
	.word 0x7320
	.word 0x6974
	.word 0x206f
	.word 0x6e6c
	.word 0x7924
Lt43:
	.word 0x414c
	.word 0x3430
Lt44:
	.word 0x2020
	.word 0x5354
	.word 0x4152
	.word 0x542d
	.word 0x5452
	.word 0x554e
	.word 0x4b20
	.word 0x3c73
	.word 0x7973
	.word 0x3e20
	.word 0x2020
	.word 0x2020
	.word 0x7472
	.word 0x756e
	.word 0x6b20
	.word 0x746f
	.word 0x2061
	.word 0x2070
	.word 0x6565
	.word 0x7224
Lt45:
	.word 0x414c
	.word 0x3431
Lt46:
	.word 0x2020
	.word 0x5354
	.word 0x4f50
	.word 0x2d54
	.word 0x5255
	.word 0x4e4b
	.word 0x203c
	.word 0x7379
	.word 0x733e
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x666f
	.word 0x7267
	.word 0x6574
	.word 0x2074
	.word 0x6861
	.word 0x7420
	.word 0x7065
	.word 0x6572
	.word 0x2400
Lt47:
	.word 0x414c
	.word 0x3433
Lt48:
	.word 0x2020
	.word 0x5245
	.word 0x5354
	.word 0x4152
	.word 0x542d
	.word 0x5452
	.word 0x554e
	.word 0x4b20
	.word 0x3c73
	.word 0x7973
	.word 0x3e20
	.word 0x2020
	.word 0x7374
	.word 0x6f70
	.word 0x2074
	.word 0x6865
	.word 0x6e20
	.word 0x7374
	.word 0x6172
	.word 0x7420
	.word 0x6974
	.word 0x2400
Lt49:
	.word 0x414c
	.word 0x3431
Lt50:
	.word 0x2020
	.word 0x4c49
	.word 0x5354
	.word 0x2d54
	.word 0x5255
	.word 0x4e4b
	.word 0x5320
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x7065
	.word 0x6572
	.word 0x7320
	.word 0x616e
	.word 0x6420
	.word 0x7374
	.word 0x6174
	.word 0x6573
	.word 0x2400
Lt51:
	.word 0x414c
	.word 0x3439
Lt52:
	.word 0x2020
	.word 0x494e
	.word 0x4954
	.word 0x4941
	.word 0x4c49
	.word 0x5a45
	.word 0x203c
	.word 0x726f
	.word 0x6f6d
	.word 0x3e20
	.word 0x3c6e
	.word 0x3e20
	.word 0x686f
	.word 0x7720
	.word 0x6d75
	.word 0x6368
	.word 0x2074
	.word 0x6861
	.word 0x7420
	.word 0x726f
	.word 0x6f6d
	.word 0x206b
	.word 0x6565
	.word 0x7073
	.word 0x2400
Lt53:
	.word 0x414c
Lt54:
	.word 0x2020
	.word 0x5345
	.word 0x542d
	.word 0x4e41
	.word 0x4d45
	.word 0x203c
	.word 0x6e61
	.word 0x6d65
	.word 0x3e20
	.word 0x2020
	.word 0x2020
	.word 0x2077
	.word 0x6861
	.word 0x7420
	.word 0x7468
	.word 0x6973
	.word 0x206d
	.word 0x6163
	.word 0x6869
	.word 0x6e65
	.word 0x2069
	.word 0x7320
	.word 0x6361
	.word 0x6c6c
	.word 0x6564
	.word 0x2400
Lt55:
	.word 0x414c
Lt56:
	.word 0x2020
	.word 0x4c4f
	.word 0x434b
	.word 0x2d54
	.word 0x5255
	.word 0x4e4b
	.word 0x5320
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x206c
	.word 0x6561
	.word 0x726e
	.word 0x206e
	.word 0x6f20
	.word 0x4e45
	.word 0x5720
	.word 0x6d61
	.word 0x6368
	.word 0x696e
	.word 0x6573
	.word 0x2400
Lt57:
	.word 0x414c
Lt58:
	.word 0x2020
	.word 0x4452
	.word 0x4f50
	.word 0x2d4d
	.word 0x454d
	.word 0x4245
	.word 0x5220
	.word 0x3c6e
	.word 0x616d
	.word 0x653e
	.word 0x2020
	.word 0x2066
	.word 0x7265
	.word 0x6520
	.word 0x6120
	.word 0x7365
	.word 0x6174
	.word 0x2c20
	.word 0x7465
	.word 0x6c6c
	.word 0x204e
	.word 0x4f42
	.word 0x4f44
	.word 0x5920
	.word 0x2874
	.word 0x6573
	.word 0x7429
	.word 0x2400
Lt59:
	.word 0x414c
Lt60:
	.word 0x2020
	.word 0x4c49
	.word 0x5354
	.word 0x2d4d
	.word 0x454d
	.word 0x4245
	.word 0x5220
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2077
	.word 0x686f
	.word 0x2069
	.word 0x7320
	.word 0x7365
	.word 0x6174
	.word 0x6564
	.word 0x2c20
	.word 0x616e
	.word 0x6420
	.word 0x7768
	.word 0x6963
	.word 0x6820
	.word 0x726f
	.word 0x6f6d
	.word 0x2400
Lt61:
	.word 0x414c
Lt62:
	.word 0x2020
	.word 0x554e
	.word 0x4c4f
	.word 0x434b
	.word 0x2d54
	.word 0x5255
	.word 0x4e4b
	.word 0x5320
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x206c
	.word 0x6561
	.word 0x726e
	.word 0x2061
	.word 0x6e79
	.word 0x206d
	.word 0x6163
	.word 0x6869
	.word 0x6e65
	.word 0x2061
	.word 0x6761
	.word 0x696e
	.word 0x2400
Lt63:
	.word 0x414c
	.word 0x3100
Lt64:
	.word 0x2400
Lt65:
	.word 0x414c
Lt66:
	.word 0x5368
	.word 0x6f72
	.word 0x7465
	.word 0x6e20
	.word 0x6561
	.word 0x6368
	.word 0x2070
	.word 0x6172
	.word 0x743a
	.word 0x204c
	.word 0x492d
	.word 0x5420
	.word 0x6973
	.word 0x204c
	.word 0x4953
	.word 0x542d
	.word 0x5452
	.word 0x554e
	.word 0x4b53
	.word 0x2c20
	.word 0x4c4f
	.word 0x2d54
	.word 0x2069
	.word 0x7320
	.word 0x4c4f
	.word 0x434b
	.word 0x2d54
	.word 0x5255
	.word 0x4e4b
	.word 0x532e
	.word 0x2400
Lt67:
	.word 0x414c
	.word 0x3337
Lt68:
	.word 0x5570
	.word 0x7065
	.word 0x7220
	.word 0x6f72
	.word 0x206c
	.word 0x6f77
	.word 0x6572
	.word 0x2063
	.word 0x6173
	.word 0x652c
	.word 0x2065
	.word 0x6974
	.word 0x6865
	.word 0x7220
	.word 0x6973
	.word 0x2066
	.word 0x696e
	.word 0x652e
	.word 0x2400
Lt69:
	.word 0x414c
	.word 0x3533
Lt70:
	.word 0x4120
	.word 0x7472
	.word 0x756e
	.word 0x6b20
	.word 0x6973
	.word 0x2061
	.word 0x2042
	.word 0x454c
	.word 0x4945
	.word 0x4620
	.word 0x6120
	.word 0x7065
	.word 0x6572
	.word 0x2069
	.word 0x7320
	.word 0x7265
	.word 0x6163
	.word 0x6861
	.word 0x626c
	.word 0x652c
	.word 0x206e
	.word 0x6f74
	.word 0x2061
	.word 0x206c
	.word 0x696e
	.word 0x6b2e
	.word 0x2400
Lr63:			# NOTYET
Ll61:
	copy ad1 sl dx
	jpl i Lp209
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp210
	stf ,x 7
	saa 20
	swap cld sa dd
	ldt Lp211
	stf ,x 10
	jpl i Lp212
	jpl i Lp213
	jpl i Lp214
Lp209:	.word _5ENTR
Lp210:	.word Lt71
Lp211:	.word Lt72
Lp212:	.word _5UTBY
Lp213:	.word _5ERET
Lp214:	.word _5LEAV
Lt71:
	.word 0x414c
	.word 0x3231
Lt72:
	.word 0x6b6e
	.word 0x6f77
	.word 0x6e2c
	.word 0x206e
	.word 0x6f74
	.word 0x2062
	.word 0x7569
	.word 0x6c74
	.word 0x2079
	.word 0x6574
	.word 0x2400
Lr64:			# UPPER
Ll64:
	copy ad1 sl dx
	jpl i Lp215
	.word 2
	lda ,b -122
	sat 97
	skp da gre st
	jmp Ll63
	sat 122
	skp dt gre sa
	jmp Ll63
	aaa -32
	jpl i Lp217
Ll63:
Ll62:
	lda ,b -122
	jpl i Lp217
Lp215:	.word _5ENTR
Lp217:	.word _5LEAV
Lr65:			# VERBLENGTH
Ll67:
	copy ad1 sl dx
	jpl i Lp218
	.word 2
	stz ,b -121
Ll65:
	lda ,b -121
	ldt i Lp219
	skp da lst st
	jmp Ll66
	copy sa dx
	ldt Lp221
	lbyt
	ldt i Lp222
	skp da ueq st
	jmp Ll66
	copy ad1 sx da
	sta ,b -121
	jmp Ll65
Ll66:
	lda ,b -121
	jpl i Lp223
Lp218:	.word _5ENTR
Lp219:	.word Lv75
Lp221:	.word Lv87
Lp222:	.word Lv73
Lp223:	.word _5LEAV
Lr66:			# ABBREVMATCH
Ll92:
	copy ad1 sl dx
	jpl i Lp224
	.word 11
	stz ,b -117
	stz ,b -116
	stz ,b -114
	stz ,b -113
Ll68:
	lda ,b -114
	jaf Ll69
	lda ,b -113
	jaf Ll69
	stz ,b -115
Ll70:
	lda ,b -114
	jaf Ll71
	lda ,b -117
	ldt i Lp227
	skp da lst st
	jmp Ll71
	copy sa dx
	ldt Lp228
	lbyt
	ldt i Lp229
	skp da ueq st
	jmp Ll71
	lda ,b -116
	ldt ,b -119
	skp da gre st
	jmp Ll73
	saa 1
	sta ,b -114
	jmp Ll72
Ll73:
	copy sa dx
	ldt ,b -122
	lbyt
	ldt i Lp229
	skp da eql st
	jmp Ll75
	saa 1
	sta ,b -114
	jmp Ll74
Ll75:
	ldx ,b -117
	ldt Lp228
	lbyt
	ldx ,b -126
	sta ,x 6
	jpl i Lp234
	jpl i Lp235
	ldx ,b -116
	ldt ,b -122
	sta ,b -112
	lbyt
	copy sa dt
	lda ,b -112
	skp da ueq st
	jmp Ll77
	saa 1
	sta ,b -114
	jmp Ll76
Ll77:
	lda ,b -117
	aaa 1
	sta ,b -117
	copy ad1 sx da
	sta ,b -116
	lda ,b -115
	aaa 1
	sta ,b -115
Ll76:
Ll74:
Ll72:
	jmp Ll70
Ll71:
	lda ,b -114
	jaf Ll79
	lda ,b -115
	jaf Ll79
	saa 1
	sta ,b -114
Ll79:
Ll78:
	lda ,b -114
	jaf Ll81
Ll82:
	lda ,b -116
	ldt ,b -119
	skp da lst st
	jmp Ll83
	copy sa dx
	ldt ,b -122
	lbyt
	ldt i Lp229
	skp da ueq st
	jmp Ll83
	copy ad1 sx da
	sta ,b -116
	jmp Ll82
Ll83:
	lda ,b -117
	ldt i Lp227
	skp da gre st
	jmp Ll85
	lda ,b -116
	ldt ,b -119
	skp da lst st
	jmp Ll87
	saa 1
	sta ,b -114
Ll87:
Ll86:
	saa 1
	sta ,b -113
	jmp Ll84
Ll85:
	lda ,b -116
	ldt ,b -119
	skp da gre st
	jmp Ll89
	saa 1
	sta ,b -114
	jmp Ll88
Ll89:
	lda ,b -117
	aaa 1
	sta ,b -117
	lda ,b -116
	aaa 1
	sta ,b -116
Ll88:
Ll84:
Ll81:
Ll80:
	jmp Ll68
Ll69:
	lda ,b -114
	jaz Ll91
	saa 0
	jmp Lk16
Lp224:	.word _5ENTR
Lp227:	.word Lv71
Lp228:	.word Lv87
Lp229:	.word Lv72
Lp234:	.word Lr64
Lp235:	.word _5ERET
Lk16:
	jpl i Lp247
Ll91:
Ll90:
	saa 1
	jpl i Lp247
Lp247:	.word _5LEAV
Lr67:			# TRYCMD
Ll95:
	copy ad1 sl dx
	jpl i Lp248
	.word 5
	lda ,b -120
	aaa 1
	sta ,b -118
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	lda ,b -118
	sta ,x 9
	jpl i Lp249
	jpl i Lp250
	jaz Ll94
	lda i Lp252
	aaa 1
	sta i Lp252
	lda ,b -119
	sta i Lp253
Ll94:
Ll93:
	jpl i Lp254
Lp248:	.word _5ENTR
Lp249:	.word Lr66
Lp250:	.word _5ERET
Lp252:	.word Lv70
Lp253:	.word Lv69
Lp254:	.word _5LEAV
Lr68:			# SHOWIFMATCH
Ll98:
	copy ad1 sl dx
	jpl i Lp255
	.word 4
	lda ,b -120
	aaa 1
	sta ,b -119
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp256
	jpl i Lp257
	jaz Ll97
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp259
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp260
	stf ,x 10
	jpl i Lp261
	jpl i Lp257
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp262
	stf ,x 7
	ldf ,b -122
	stf ,x 10
	jpl i Lp261
	jpl i Lp257
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp263
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp264
	stf ,x 10
	jpl i Lp261
	jpl i Lp257
Ll97:
Ll96:
	jpl i Lp265
Lp255:	.word _5ENTR
Lp256:	.word Lr66
Lp257:	.word _5ERET
Lp259:	.word Lt73
Lp260:	.word Lt74
Lp261:	.word _5UTBY
Lp262:	.word Lt75
Lp263:	.word Lt76
Lp264:	.word Lt77
Lp265:	.word _5LEAV
Lt73:
	.word 0x414c
	.word 0x3200
Lt74:
	.word 0x2020
Lt75:
	.word 0x414c
Lt76:
	.word 0x414c
	.word 0x3100
Lt77:
	.word 0x2400
Lr69:			# MATCHALL
Ll99:
	copy ad1 sl dx
	jpl i Lp266
	.word 0
	stz i Lp267
	lda i Lp268
	sta i Lp269
	saa 3
	swap cld sa dd
	ldt Lp270
	ldx ,b -126
	stf ,x 6
	lda i Lp271
	sta ,x 9
	jpl i Lp272
	jpl i Lp273
	saa 3
	swap cld sa dd
	ldt Lp274
	ldx ,b -126
	stf ,x 6
	lda i Lp275
	sta ,x 9
	jpl i Lp272
	jpl i Lp273
	saa 5
	swap cld sa dd
	ldt Lp276
	ldx ,b -126
	stf ,x 6
	lda i Lp277
	sta ,x 9
	jpl i Lp272
	jpl i Lp273
	saa 3
	swap cld sa dd
	ldt Lp278
	ldx ,b -126
	stf ,x 6
	lda i Lp279
	sta ,x 9
	jpl i Lp272
	jpl i Lp273
	saa 4
	swap cld sa dd
	ldt Lp280
	ldx ,b -126
	stf ,x 6
	lda i Lp281
	sta ,x 9
	jpl i Lp272
	jpl i Lp273
	saa 6
	swap cld sa dd
	ldt Lp282
	ldx ,b -126
	stf ,x 6
	lda i Lp283
	sta ,x 9
	jpl i Lp272
	jpl i Lp273
	saa 10
	swap cld sa dd
	ldt Lp284
	ldx ,b -126
	stf ,x 6
	lda i Lp285
	sta ,x 9
	jpl i Lp300
	jpl i Lp301
	saa 9
	swap cld sa dd
	ldt Lp286
	ldx ,b -126
	stf ,x 6
	lda i Lp287
	sta ,x 9
	jpl i Lp300
	jpl i Lp301
	saa 12
	swap cld sa dd
	ldt Lp288
	ldx ,b -126
	stf ,x 6
	lda i Lp289
	sta ,x 9
	jpl i Lp300
	jpl i Lp301
	saa 10
	swap cld sa dd
	ldt Lp290
	ldx ,b -126
	stf ,x 6
	lda i Lp291
	sta ,x 9
	jpl i Lp300
	jpl i Lp301
	saa 9
	swap cld sa dd
	ldt Lp292
	ldx ,b -126
	stf ,x 6
	lda i Lp293
	sta ,x 9
	jpl i Lp300
	jpl i Lp301
	saa 7
	swap cld sa dd
	ldt Lp294
	ldx ,b -126
	stf ,x 6
	lda i Lp295
	sta ,x 9
	jpl i Lp300
	jpl i Lp301
	saa 10
	swap cld sa dd
	ldt Lp296
	ldx ,b -126
	stf ,x 6
	lda i Lp297
	sta ,x 9
	jpl i Lp300
	jpl i Lp301
	saa 12
	swap cld sa dd
	jmp Lk20
Lp266:	.word _5ENTR
Lp267:	.word Lv70
Lp268:	.word Lv50
Lp269:	.word Lv69
Lp270:	.word Lv32
Lp271:	.word Lv51
Lp272:	.word Lr67
Lp273:	.word _5ERET
Lp274:	.word Lv34
Lp275:	.word Lv52
Lp276:	.word Lv35
Lp277:	.word Lv53
Lp278:	.word Lv36
Lp279:	.word Lv54
Lp280:	.word Lv37
Lp281:	.word Lv55
Lp282:	.word Lv38
Lp283:	.word Lv56
Lp284:	.word Lv39
Lp285:	.word Lv57
Lp286:	.word Lv40
Lp287:	.word Lv58
Lp288:	.word Lv41
Lp289:	.word Lv59
Lp290:	.word Lv42
Lp291:	.word Lv60
Lp292:	.word Lv43
Lp293:	.word Lv61
Lp294:	.word Lv44
Lp295:	.word Lv62
Lp296:	.word Lv45
Lp297:	.word Lv63
Lk20:
	ldt Lp298
	ldx ,b -126
	stf ,x 6
	lda i Lp299
	sta ,x 9
	jpl i Lp272
	jpl i Lp273
	saa 10
	swap cld sa dd
	ldt Lp302
	ldx ,b -126
	stf ,x 6
	lda i Lp303
	sta ,x 9
	jpl i Lp272
	jpl i Lp273
	saa 10
	swap cld sa dd
	ldt Lp304
	ldx ,b -126
	stf ,x 6
	lda i Lp305
	sta ,x 9
	jpl i Lp272
	jpl i Lp273
	jpl i Lp306
Lp298:	.word Lv46
Lp299:	.word Lv64
Lp300:	.word Lr67
Lp301:	.word _5ERET
Lp302:	.word Lv47
Lp303:	.word Lv65
Lp304:	.word Lv48
Lp305:	.word Lv66
Lp306:	.word _5LEAV
Lr70:			# SHOWAMBIGUOUS
Ll100:
	copy ad1 sl dx
	jpl i Lp307
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp308
	stf ,x 7
	saa 21
	swap cld sa dd
	ldt Lp309
	stf ,x 10
	jpl i Lp310
	jpl i Lp311
	saa 3
	swap cld sa dd
	ldt Lp312
	ldx ,b -126
	stf ,x 6
	jpl i Lp313
	jpl i Lp311
	saa 3
	swap cld sa dd
	ldt Lp314
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 5
	swap cld sa dd
	ldt Lp315
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 3
	swap cld sa dd
	ldt Lp316
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 4
	swap cld sa dd
	ldt Lp317
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 6
	swap cld sa dd
	ldt Lp318
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 10
	swap cld sa dd
	ldt Lp319
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 9
	swap cld sa dd
	ldt Lp320
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 12
	swap cld sa dd
	ldt Lp321
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 10
	swap cld sa dd
	ldt Lp322
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 9
	swap cld sa dd
	ldt Lp323
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 7
	swap cld sa dd
	ldt Lp324
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 10
	swap cld sa dd
	ldt Lp325
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 12
	swap cld sa dd
	ldt Lp326
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 10
	swap cld sa dd
	ldt Lp327
	ldx ,b -126
	stf ,x 6
	jpl i Lp329
	jpl i Lp330
	saa 10
	swap cld sa dd
	ldt Lp328
	ldx ,b -126
	jmp Lk22
Lp307:	.word _5ENTR
Lp308:	.word Lt78
Lp309:	.word Lt79
Lp310:	.word _5UTBY
Lp311:	.word _5ERET
Lp312:	.word Lv32
Lp313:	.word Lr68
Lp314:	.word Lv34
Lp315:	.word Lv35
Lp316:	.word Lv36
Lp317:	.word Lv37
Lp318:	.word Lv38
Lp319:	.word Lv39
Lp320:	.word Lv40
Lp321:	.word Lv41
Lp322:	.word Lv42
Lp323:	.word Lv43
Lp324:	.word Lv44
Lp325:	.word Lv45
Lp326:	.word Lv46
Lp327:	.word Lv47
Lp328:	.word Lv48
Lk22:
	stf ,x 6
	jpl i Lp313
	jpl i Lp311
	jpl i Lp331
Lp329:	.word Lr68
Lp330:	.word _5ERET
Lp331:	.word _5LEAV
Lt78:
	.word 0x414c
	.word 0x3232
Lt79:
	.word 0x616d
	.word 0x6269
	.word 0x6775
	.word 0x6f75
	.word 0x7320
	.word 0x2d20
	.word 0x636f
	.word 0x756c
	.word 0x6420
	.word 0x6265
	.word 0x3a24
Lr71:			# STARTSERVER
Ll113:
	copy ad1 sl dx
	jpl i Lp332
	.word 6
	stz i Lp333
	jmp Ll101
Ll102:
	copy sl dx
	stx ,b -120
	sta ,b -123
	saa 1
	sta ,b -121
	jmp i ,b -120
Ll101:
	stz ,b -121
	saa 105
	sta ,b -119
	copy sb da
	aaa -119
	ldx ,b -126
	sta ,x 6
	saa 6
	swap cld sa dd
	ldt Lp335
	stf ,x 7
	lda Lp333
	sta ,x 10
	jpl i Lp336
	jpl Ll102
	jmp Ll103
Ll104:
	copy sl dx
	stx ,b -119
	sta ,b -123
	jmp i ,b -119
Ll103:
	lda ,b -121
	jaf Ll114
	lda i Lp333
	jaf Ll106
Ll114:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp340
	stf ,x 7
	saa 30
	swap cld sa dd
	ldt Lp341
	stf ,x 10
	jpl i Lp342
	jpl Ll104
	saa 0
	jpl i Lp343
Ll106:
Ll105:
	jmp Ll107
Ll108:
	copy sl dx
	stx ,b -118
	sta ,b -123
	saa 1
	sta ,b -121
	jmp i ,b -118
Ll107:
	stz ,b -121
	saa 64
	sta ,b -117
	copy sb da
	aaa -117
	ldx ,b -126
	sta ,x 6
	lda Lp333
	sta ,x 7
	jpl i Lp336
	jpl Ll108
	jmp Ll109
Ll110:
	copy sl dx
	stx ,b -117
	sta ,b -123
	jmp i ,b -117
Ll109:
	lda ,b -121
	jaz Ll112
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp347
	stf ,x 7
	saa 23
	swap cld sa dd
	ldt Lp348
	stf ,x 10
	jpl i Lp342
	jpl Ll110
	saa 0
	jpl i Lp343
Ll112:
Ll111:
	saa 1
	jpl i Lp343
Lp332:	.word _5ENTR
Lp333:	.word Lv68
Lp335:	.word Lv67
Lp336:	.word _5MON_P
Lp340:	.word Lt80
Lp341:	.word Lt81
Lp342:	.word _5UTBY
Lp343:	.word _5LEAV
Lp347:	.word Lt82
Lp348:	.word Lt83
Lt80:
	.word 0x414c
	.word 0x3331
Lt81:
	.word 0x6361
	.word 0x6e6e
	.word 0x6f74
	.word 0x2066
	.word 0x696e
	.word 0x6420
	.word 0x5254
	.word 0x2070
	.word 0x726f
	.word 0x6772
	.word 0x616d
	.word 0x2043
	.word 0x4841
	.word 0x5453
	.word 0x4552
	.word 0x2400
Lt82:
	.word 0x414c
	.word 0x3234
Lt83:
	.word 0x636f
	.word 0x756c
	.word 0x6420
	.word 0x6e6f
	.word 0x7420
	.word 0x7374
	.word 0x6172
	.word 0x7420
	.word 0x4348
	.word 0x4154
	.word 0x5345
	.word 0x5224
Lr72:			# DISPATCH
Ll157:
	copy ad1 sl dx
	jpl i Lp349
	.word 0
	lda i Lp350
	jaf Ll116
	jpl i Lp352
Ll116:
Ll115:
	jpl i Lp353
	jpl i Lp354
	sta i Lp355
	jaf Ll118
	jpl i Lp352
Ll118:
Ll117:
	sat 1
	skp da eql st
	jmp Ll120
	sax 0
	ldt Lp358
	lbyt
	ldt i Lp359
	skp da eql st
	jmp Ll120
	jpl i Lp360
	jpl i Lp354
	jpl i Lp352
Ll120:
Ll119:
	jpl i Lp361
	jpl i Lp354
	lda i Lp362
	jaf Ll122
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp364
	stf ,x 7
	saa 15
	swap cld sa dd
	ldt Lp365
	stf ,x 10
	jpl i Lp366
	jpl i Lp354
	jpl i Lp352
Ll122:
Ll121:
	lda i Lp362
	sat 1
	skp dt lst sa
	jmp Ll124
	jpl i Lp368
	jpl i Lp354
	jpl i Lp352
Ll124:
Ll123:
	lda i Lp369
	ldt i Lp370
	skp da eql st
	jmp Ll126
	saa 1
	sta i Lp372
	jpl i Lp352
Ll126:
Ll125:
	lda i Lp369
	ldt i Lp373
	skp da eql st
	jmp Ll128
	jpl i Lp360
	jpl i Lp354
	jpl i Lp352
Ll128:
Ll127:
	lda i Lp369
	ldt i Lp375
	skp da eql st
	jmp Ll130
	lda i Lp377
	ldx ,b -126
	sta ,x 6
	jpl i Lp378
	jpl i Lp354
	jpl i Lp379
	jpl i Lp354
	jpl i Lp352
Ll130:
Ll129:
	lda i Lp369
	ldt i Lp380
	skp da eql st
	jmp Ll132
	lda i Lp382
	ldx ,b -126
	sta ,x 6
	jpl i Lp378
	jpl i Lp354
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp383
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp384
	stf ,x 10
	jpl i Lp366
	jpl i Lp354
	jpl i Lp352
Ll132:
Ll131:
	lda i Lp369
	ldt i Lp385
	skp da eql st
	jmp Ll134
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp387
	stf ,x 7
	saa 31
	swap cld sa dd
	ldt Lp388
	stf ,x 10
	jpl i Lp366
	jpl i Lp354
	jpl i Lp352
Ll134:
Ll133:
	lda i Lp369
	ldt i Lp389
	skp da eql st
	jmp Ll136
	lda i Lp382
	ldx ,b -126
	sta ,x 6
	jmp Lk25
Lp349:	.word _5ENTR
Lp350:	.word Lv75
Lp352:	.word _5LEAV
Lp353:	.word Lr65
Lp354:	.word _5ERET
Lp355:	.word Lv71
Lp358:	.word Lv87
Lp359:	.word Lv74
Lp360:	.word Lr62
Lp361:	.word Lr69
Lp362:	.word Lv70
Lp364:	.word Lt84
Lp365:	.word Lt85
Lp366:	.word _5UTBY
Lp368:	.word Lr70
Lp369:	.word Lv69
Lp370:	.word Lv51
Lp372:	.word Lv31
Lp373:	.word Lv52
Lp375:	.word Lv53
Lp377:	.word Lv1
Lp378:	.word Lr57
Lp379:	.word Lr60
Lp380:	.word Lv54
Lp382:	.word Lv3
Lp383:	.word Lt86
Lp384:	.word Lt87
Lp385:	.word Lv55
Lp387:	.word Lt88
Lp388:	.word Lt89
Lp389:	.word Lv56
Lk25:
	jpl i Lp378
	jpl i Lp354
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp393
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp394
	stf ,x 10
	jpl i Lp366
	jpl i Lp354
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp396
	stf ,x 7
	saa 30
	swap cld sa dd
	ldt Lp397
	stf ,x 10
	jpl i Lp366
	jpl i Lp354
	jpl i Lp352
Ll136:
Ll135:
	lda i Lp369
	ldt i Lp399
	skp da eql st
	jmp Ll138
	lda i Lp401
	ldx ,b -126
	sta ,x 6
	jpl i Lp402
	jpl i Lp354
	jpl i Lp379
	jpl i Lp354
	jpl i Lp352
Ll138:
Ll137:
	lda i Lp369
	ldt i Lp404
	skp da eql st
	jmp Ll140
	lda i Lp406
	ldx ,b -126
	sta ,x 6
	jpl i Lp402
	jpl i Lp354
	jpl i Lp379
	jpl i Lp354
	jpl i Lp352
Ll140:
Ll139:
	lda i Lp369
	ldt i Lp407
	skp da eql st
	jmp Ll142
	lda i Lp409
	ldx ,b -126
	sta ,x 6
	jpl i Lp402
	jpl i Lp354
	jpl i Lp379
	jpl i Lp354
	jpl i Lp352
Ll142:
Ll141:
	lda i Lp369
	ldt i Lp410
	skp da eql st
	jmp Ll144
	lda i Lp412
	ldx ,b -126
	sta ,x 6
	jpl i Lp435
	jpl i Lp354
	jpl i Lp379
	jpl i Lp354
	jpl i Lp352
Ll144:
Ll143:
	lda i Lp369
	ldt i Lp413
	skp da eql st
	jmp Ll146
	lda i Lp415
	ldx ,b -126
	sta ,x 6
	jpl i Lp378
	jpl i Lp354
	jpl i Lp379
	jpl i Lp354
	jpl i Lp352
Ll146:
Ll145:
	lda i Lp369
	ldt i Lp416
	skp da eql st
	jmp Ll148
	lda i Lp418
	ldx ,b -126
	sta ,x 6
	jpl i Lp378
	jpl i Lp354
	jpl i Lp379
	jpl i Lp354
	jpl i Lp428
Ll148:
Ll147:
	lda i Lp369
	ldt i Lp419
	skp da eql st
	jmp Ll150
	lda i Lp421
	ldx ,b -126
	sta ,x 6
	jpl i Lp435
	jpl i Lp427
	jpl i Lp379
	jpl i Lp427
	jpl i Lp428
Ll150:
Ll149:
	lda i Lp422
	ldt i Lp423
	skp da eql st
	jmp Ll152
	lda i Lp425
	ldx ,b -126
	sta ,x 6
	jpl i Lp432
	jpl i Lp427
	jmp Lk26
Lp391:	.word Lr57
Lp392:	.word _5ERET
Lp393:	.word Lt90
Lp394:	.word Lt91
Lp396:	.word Lt92
Lp397:	.word Lt93
Lp398:	.word _5LEAV
Lp399:	.word Lv57
Lp401:	.word Lv4
Lp402:	.word Lr59
Lp404:	.word Lv61
Lp406:	.word Lv7
Lp407:	.word Lv65
Lp409:	.word Lv11
Lp410:	.word Lv62
Lp412:	.word Lv8
Lp413:	.word Lv63
Lp415:	.word Lv9
Lp416:	.word Lv64
Lp418:	.word Lv10
Lp419:	.word Lv58
Lp421:	.word Lv5
Lp422:	.word Lv69
Lp423:	.word Lv60
Lp425:	.word Lv6
Lk26:
	jpl i Lp426
	jpl i Lp392
	jpl i Lp398
Ll152:
Ll151:
	lda i Lp422
	ldt i Lp429
	skp da eql st
	jmp Ll154
	lda i Lp431
	ldx ,b -126
	sta ,x 6
	jpl i Lp391
	jpl i Lp392
	jpl i Lp426
	jpl i Lp392
	jpl i Lp398
Ll154:
Ll153:
	lda i Lp422
	ldt i Lp433
	skp da eql st
	jmp Ll156
	lda i Lp421
	ldx ,b -126
	sta ,x 6
	jpl i Lp402
	jpl i Lp392
	jpl i Lp426
	jpl i Lp392
	lda i Lp401
	ldx ,b -126
	sta ,x 6
	jpl i Lp402
	jpl i Lp392
	jpl i Lp426
	jpl i Lp392
	jpl i Lp398
Ll156:
Ll155:
	jpl i Lp436
	jpl i Lp392
	jpl i Lp398
Lp426:	.word Lr60
Lp427:	.word _5ERET
Lp428:	.word _5LEAV
Lp429:	.word Lv66
Lp431:	.word Lv12
Lp432:	.word Lr57
Lp433:	.word Lv59
Lp435:	.word Lr59
Lp436:	.word Lr63
Lt84:
	.word 0x414c
	.word 0x3136
Lt85:
	.word 0x6e6f
	.word 0x2073
	.word 0x7563
	.word 0x6820
	.word 0x636f
	.word 0x6d6d
	.word 0x616e
	.word 0x6424
Lt86:
	.word 0x414c
	.word 0x3130
Lt87:
	.word 0x7374
	.word 0x6f70
	.word 0x2073
	.word 0x656e
	.word 0x7424
Lt88:
	.word 0x414c
	.word 0x3332
Lt89:
	.word 0x5349
	.word 0x4e54
	.word 0x5241
	.word 0x4e20
	.word 0x6f6e
	.word 0x6c79
	.word 0x202d
	.word 0x2074
	.word 0x7970
	.word 0x6520
	.word 0x4052
	.word 0x5420
	.word 0x4348
	.word 0x4154
	.word 0x5345
	.word 0x5224
Lt90:
	.word 0x414c
	.word 0x3130
Lt91:
	.word 0x7374
	.word 0x6f70
	.word 0x2073
	.word 0x656e
	.word 0x7424
Lt92:
	.word 0x414c
	.word 0x3331
Lt93:
	.word 0x7374
	.word 0x6172
	.word 0x7420
	.word 0x6974
	.word 0x2079
	.word 0x6f75
	.word 0x7273
	.word 0x656c
	.word 0x663a
	.word 0x2040
	.word 0x5254
	.word 0x2043
	.word 0x4841
	.word 0x5453
	.word 0x4552
	.word 0x2400
	.space 8
	.globl _CHATMON
	.stabs "_CHATMON",0x2a,0,0,0
_CHATMON:
	sax 0
	jpl i Lp437
	.word 1
	.word Lv0
	.word 601
	.word 0
	.word 0
	lda Lp438
	sta i Lp439
	ldx ,b -126
	stz ,x 6
	jpl i Lp440
	jpl i Lp441
	sta ,b -122
	ldx ,b -126
	lda ,x 7
	sta i Lp442
	lda ,b -122
	sta i Lp443
	jaz Ll159
	saa 6
	swap cld sa dd
	ldt Lp445
	stf ,x 6
	lda i Lp443
	sta ,x 9
	jpl i Lp446
	jpl i Lp441
	jpl i Lp447
Ll159:
Ll158:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp448
	stf ,x 7
	saa 30
	swap cld sa dd
	ldt Lp449
	stf ,x 10
	jpl i Lp450
	jpl i Lp441
	stz i Lp451
Ll160:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp452
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp453
	stf ,x 10
	jpl i Lp450
	jpl i Lp441
	jpl i Lp454
	jpl i Lp441
	jpl i Lp455
	jpl i Lp441
	lda i Lp451
	jaf Ll161
	jmp Ll160
Ll161:
	jpl i Lp447
Lp437:	.word _5INIT
Lp438:	.word 32768
Lp439:	.word Lv27
Lp440:	.word _XMPFOPN
Lp441:	.word _5ERET
Lp442:	.word Lv17
Lp443:	.word Lv18
Lp445:	.word Lt94
Lp446:	.word Lr55
Lp447:	.word _5QUIT
Lp448:	.word Lt95
Lp449:	.word Lt96
Lp450:	.word _5UTBY
Lp451:	.word Lv31
Lp452:	.word Lt97
Lp453:	.word Lt98
Lp454:	.word Lr61
Lp455:	.word Lr72
Lt94:
	.word 0x786d
	.word 0x7066
	.word 0x6f70
	.word 0x6e00
Lt95:
	.word 0x414c
	.word 0x3331
Lt96:
	.word 0x4348
	.word 0x4154
	.word 0x2d4d
	.word 0x4f4e
	.word 0x202d
	.word 0x2074
	.word 0x7970
	.word 0x6520
	.word 0x3f20
	.word 0x666f
	.word 0x7220
	.word 0x636f
	.word 0x6d6d
	.word 0x616e
	.word 0x6473
	.word 0x2400
Lt97:
	.word 0x414c
	.word 0x3500
Lt98:
	.word 0x432d
	.word 0x4d3a
	.word 0x2000
