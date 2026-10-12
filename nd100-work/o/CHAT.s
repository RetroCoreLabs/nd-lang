# module CHAT: ND-100 code for nd100-as, written by plancc
	.text
Lv20:			# OWNTERMINAL
	.word 0x0001
Lv21:			# MYLDN
	.word 0x0001
Lv22:			# INPUTFLAG
	.word 0x0000
Lv23:			# NOWAITON
	.word 0x0001
Lv24:			# NOWAITOFF
	.word 0x0000
Lv25:			# PARITYMASK
	.word 0x007f
Lv26:			# CARRIAGERET
	.word 0x000d
Lv27:			# EMPTYINPUT
	.word 0x0003
Lv28:			# MSGISHIST
	.word 0x0000
Lv29:			# TIMEKNOWN
	.word 0x0001
Lv30:			# HISTHOUR
	.word 0x0000
Lv31:			# HISTMIN
	.word 0x0000
Lv32:			# SLEEPUNITS
	.word 0x000a
Lv33:			# SLEEPKIND
	.word 0x0001
Lv34:			# SLEEPWHY
	.word 0x0000
Lv35:			# SLEEPSHORT
	.word 0x0001
Lv36:			# SLEEPLONG
	.word 0x000a
Lv37:			# IDLERUNS
	.word 0x0000
Lv38:			# IDLERUNSMAX
	.word 0x0019
Lv39:			# LASTDRAINCOUNT
	.word 0x0000
Lv40:			# FIRSTERR
	.word 0x0000
Lv41:			# MAXDRAIN
	.word 0x0020
Lv42:			# STACK
	.space 1001
Lv43:			# LETTERBUF
	.space 32
Lv44:			# OUTBUF
	.space 128
Lv45:			# INBUFSIZE
	.word 0x0100
	.globl _INBUF
_INBUF:
Lv46:			# INBUF
	.space 128
	.globl _MAXNAME
_MAXNAME:
Lv47:			# MAXNAMELEN
	.word 0x0010
Lv48:			# MAXTOPICLEN
	.word 0x0040
Lv49:			# MAXTYPED
	.word 0x0050
Lv50:			# TYPED
	.space 40
	.globl _ONECHAR
_ONECHAR:
Lv51:			# ONECHAR
	.space 1
Lv52:			# SPACEBYTE
	.word 0x2000
Lv53:			# SLASHBYTE
	.word 0x2f00
Lv54:			# ROOMNAME
	.space 11
Lv55:			# LENROOMNAME
	.word 0x000a
Lv56:			# CURTOPIC
	.space 32
Lv57:			# LENTOPIC
	.word 0x0000
Lv58:			# SERVNAME
	.word 0x2a43
	.word 0x4841
	.word 0x5400
Lv59:			# LENSERVNAME
	.word 0x0005
Lv60:			# HOMEROOM
	.word 0x4c4f
	.word 0x4242
	.word 0x5900
Lv61:			# LENHOMEROOM
	.word 0x0005
Lv62:			# HERESYSTEM
Lv63:			# LENHERESYSTEM
	.word 0x0000
	.globl _MYNAME
_MYNAME:
Lv64:			# MYNAME
	.space 8
	.globl _LENMYNA
_LENMYNA:
Lv65:			# LENMYNAME
	.word 0x0005
Lv66:			# DEFAULTNAME
	.word 0x5553
	.word 0x4552
Lv67:			# LENDEFAULT
	.word 0x0004
Lv68:			# CLIENTVERSION
	.word 0x4230
	.word 0x322d
	.word 0x3133
	.word 0x3430
Lv69:			# LENCLIENTVER
	.word 0x0008
Lv70:			# VERSEPBYTE
	.word 0x7c00
Lv71:			# SINTRANUSER
	.space 16
Lv72:			# LENSINTRANUSER
	.space 1
Lv73:			# DIRINDEX
	.space 1
Lv74:			# USERINDEX
	.space 1
Lv75:			# REMOTEFLAG
	.space 1
Lv76:			# REMOTESYSTEM
	.space 32
Lv77:			# CNFGNAME
	.word 0x4348
	.word 0x4154
Lv78:			# CNFGTYPE
	.word 0x434e
	.word 0x4647
Lv79:			# CNFGMAKE
	.word 0x4352
	.word 0x4541
	.word 0x5445
	.word 0x2d46
	.word 0x494c
	.word 0x4520
	.word 0x4348
	.word 0x4154
	.word 0x3a43
	.word 0x4e46
	.word 0x472c
	.word 0x3127
Lv80:			# LENCNFGMAKE
	.word 0x0018
Lv81:			# CMDBUF
	.space 40
Lv82:			# CMDBUFSIZE
	.word 0x0050
Lv83:			# SPACECHAR
	.word 0x2000
Lv84:			# CNFGLINE
	.space 32
Lv85:			# CNFGFULL
	.word 0x4348
	.word 0x4154
	.word 0x3a43
	.word 0x4e46
	.word 0x4700
Lv86:			# LENCNFGFULL
	.word 0x0009
Lv87:			# NAMEBUF
	.space 32
Lv88:			# SIZENAMEBUF
	.word 0x0040
Lv89:			# STARTADDR
	.word 0x0000
	.word 0x0000
Lv90:			# NOOFPAGES
	.word 0x0000
	.word 0x0000
Lv91:			# OPENREAD
	.word 0x0001
Lv92:			# OPENWRITE
	.word 0x0000
Lv93:			# MYPORT
	.space 1
Lv94:			# RETURNSTATUS
	.space 1
Lv95:			# OFFSET
	.space 1
Lv96:			# ULENGTH
	.space 1
Lv97:			# WLENGTH
	.space 1
Lv98:			# MSGTYPE
	.space 1
Lv99:			# REMOTEPORTHASH
	.space 1
Lv100:			# NBYTES
	.space 1
	.globl _READLEN
_READLEN:
Lv101:			# READLENGTH
	.space 1
Lv102:			# READAMOUNT
	.space 1
Lv103:			# TYPEDLEN
	.word 0x0000
Lv104:			# CH
	.space 1
Lv105:			# RAWCH
	.space 1
	.globl _SENDERM
_SENDERM:
Lv106:			# SENDERMAGIC
	.space 2
	.globl _SERVERM
_SERVERM:
Lv107:			# SERVERMAGIC
	.word 0x0000
	.word 0x0000
	.globl _JOINED
_JOINED:
Lv108:			# JOINED
	.word 0x0000
	.globl _MYMACHI
_MYMACHI:
Lv109:			# MYMACHINE
	.space 8
	.globl _LENMYMA
_LENMYMA:
Lv110:			# LENMYMACH
	.word 0x0000
	.globl _USERCHO
_USERCHO:
Lv111:			# USERCHOSENICK
	.word 0x0000
Lv112:			# SLEEPBROKEN
	.word 0x0000
Lv113:			# LINEREADY
	.word 0x0000
Lv114:			# RUNNING
	.word 0x0001
Lr94:			# BUILDJOIN
Ll12:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	lda i Lp1
	sax 0
	ldt Lp2
	sbyt
	lda i Lp3
	sax 1
	ldt Lp2
	sbyt
	saa 2
	sta ,b -120
	saa 1
	sta ,b -121
	ldt i Lp3
	skp dt gre sa
	jmp Ll3
Ll2:
	ldx ,b -121
	aax -1
	ldt Lp5
	lbyt
	ldx ,b -120
	ldt Lp2
	sbyt
	copy ad1 sx da
	sta ,b -120
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp3
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	ldx ,b -120
	ldt Lp2
	saa 0
	sbyt
	lda i Lp6
	aaa 1
	add i Lp7
	aax 1
	ldt Lp2
	sbyt
	lda ,b -120
	aaa 2
	sta ,b -120
	saa 1
	sta ,b -121
	ldt i Lp6
	skp dt gre sa
	jmp Ll7
Ll6:
	ldx ,b -121
	aax -1
	ldt Lp9
	lbyt
	ldx ,b -120
	ldt Lp2
	sbyt
	copy ad1 sx da
	sta ,b -120
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp6
	skp dx eql st
	jmp Ll6
Ll7:
Ll4:
Ll5:
	sax 0
	ldt Lp10
	lbyt
	ldx ,b -120
	ldt Lp2
	sbyt
	copy ad1 sx da
	sta ,b -120
	saa 1
	sta ,b -121
	ldt i Lp7
	skp dt gre sa
	jmp Ll11
Ll10:
	ldx ,b -121
	aax -1
	ldt Lp12
	lbyt
	ldx ,b -120
	ldt Lp2
	sbyt
	copy ad1 sx da
	sta ,b -120
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp7
	skp dx eql st
	jmp Ll10
Ll11:
Ll8:
Ll9:
	lda ,b -120
	jpl i Lp13
Lp0:	.word _5ENTR
Lp1:	.word _KJOIN
Lp2:	.word Lv44
Lp3:	.word Lv65
Lp5:	.word Lv64
Lp6:	.word Lv55
Lp7:	.word Lv69
Lp9:	.word Lv54
Lp10:	.word Lv70
Lp12:	.word Lv68
Lp13:	.word _5LEAV
	.globl _BUILDOW
_BUILDOW:
Lr95:			# BUILDOWN
Ll13:
	copy ad1 sl dx
	jpl i Lp14
	.word 3
	lda Lp15
	swap cld sa dd
	ldt Lp16
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	saa 15
	swap cld sa dd
	ldt Lp17
	stf ,x 10
	lda i Lp18
	sta ,x 13
	saa 79
	swap cld sa dd
	ldt Lp19
	stf ,x 14
	lda ,b -121
	sta ,x 17
	lda Lp20
	sta ,x 18
	jpl i Lp21
	jpl i Lp22
	jpl i Lp23
Lp14:	.word _5ENTR
Lp15:	.word 255
Lp16:	.word Lv44
Lp17:	.word Lv64
Lp18:	.word Lv65
Lp19:	.word Lv50
Lp20:	.word 256
Lp21:	.word _CMENC
Lp22:	.word _5ERET
Lp23:	.word _5LEAV
Lr96:			# BUILDOWNFROM
Ll22:
	copy ad1 sl dx
	jpl i Lp24
	.word 6
	lda ,b -122
	sax 0
	ldt Lp25
	sbyt
	lda i Lp26
	sax 1
	ldt Lp25
	sbyt
	saa 2
	sta ,b -117
	saa 1
	sta ,b -118
	ldt i Lp26
	skp dt gre sa
	jmp Ll17
Ll16:
	ldx ,b -118
	aax -1
	ldt Lp28
	lbyt
	ldx ,b -117
	ldt Lp25
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt i Lp26
	skp dx eql st
	jmp Ll16
Ll17:
Ll14:
Ll15:
	ldx ,b -117
	ldt Lp25
	saa 0
	sbyt
	aax 1
	lda ,b -120
	ldt Lp25
	sbyt
	lda ,b -117
	aaa 2
	sta ,b -117
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll21
Ll20:
	lda ,b -121
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp30
	lbyt
	ldx ,b -117
	ldt Lp25
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll20
Ll21:
Ll18:
Ll19:
	lda ,b -117
	jpl i Lp31
Lp24:	.word _5ENTR
Lp25:	.word Lv44
Lp26:	.word Lv65
Lp28:	.word Lv64
Lp30:	.word Lv50
Lp31:	.word _5LEAV
Lr97:			# BUILDTELL
Ll35:
	copy ad1 sl dx
	jpl i Lp32
	.word 6
	lda i Lp33
	sax 0
	ldt Lp34
	sbyt
	lda i Lp35
	sax 1
	ldt Lp34
	sbyt
	saa 2
	sta ,b -117
	saa 1
	sta ,b -118
	ldt i Lp35
	skp dt gre sa
	jmp Ll26
Ll25:
	ldx ,b -118
	aax -1
	ldt Lp37
	lbyt
	ldx ,b -117
	ldt Lp34
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt i Lp35
	skp dx eql st
	jmp Ll25
Ll26:
Ll23:
Ll24:
	ldx ,b -117
	ldt Lp34
	saa 0
	sbyt
	lda ,b -121
	aaa 1
	add ,b -120
	aax 1
	ldt Lp34
	sbyt
	lda ,b -117
	aaa 2
	sta ,b -117
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll30
Ll29:
	lda ,b -122
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp39
	lbyt
	ldx ,b -117
	ldt Lp34
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll29
Ll30:
Ll27:
Ll28:
	sax 0
	ldt Lp40
	lbyt
	ldx ,b -117
	ldt Lp34
	sbyt
	copy ad1 sx da
	sta ,b -117
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll34
Ll33:
	lda ,b -122
	add ,b -121
	add ,b -118
	copy sa dx
	ldt Lp39
	lbyt
	ldx ,b -117
	ldt Lp34
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll33
Ll34:
Ll31:
Ll32:
	lda ,b -117
	jpl i Lp42
Lp32:	.word _5ENTR
Lp33:	.word _KDIRECT
Lp34:	.word Lv44
Lp35:	.word Lv65
Lp37:	.word Lv64
Lp39:	.word Lv50
Lp40:	.word Lv53
Lp42:	.word _5LEAV
Lr98:			# BUILDRENAME
Ll40:
	copy ad1 sl dx
	jpl i Lp43
	.word 5
	lda i Lp44
	sax 0
	ldt Lp45
	sbyt
	lda ,b -121
	sax 1
	ldt Lp45
	sbyt
	saa 2
	sta ,b -118
	saa 1
	sta ,b -119
	ldt ,b -121
	skp dt gre sa
	jmp Ll39
Ll38:
	lda ,b -122
	add ,b -119
	aaa -1
	copy sa dx
	ldt Lp47
	lbyt
	ldx ,b -118
	ldt Lp45
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -121
	skp dx eql st
	jmp Ll38
Ll39:
Ll36:
Ll37:
	ldx ,b -118
	ldt Lp45
	saa 0
	sbyt
	aax 1
	ldt Lp45
	saa 0
	sbyt
	lda ,b -118
	aaa 2
	sta ,b -118
	jpl i Lp48
Lp43:	.word _5ENTR
Lp44:	.word _KRENAME
Lp45:	.word Lv44
Lp47:	.word Lv50
Lp48:	.word _5LEAV
Lr99:			# SHOWFRIENDADVICE
Ll41:
	copy ad1 sl dx
	jpl i Lp49
	.word 0
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp50
	stf ,x 7
	saa 47
	swap cld sa dd
	ldt Lp51
	stf ,x 10
	jpl i Lp52
	jpl i Lp53
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp54
	stf ,x 7
	saa 25
	swap cld sa dd
	ldt Lp55
	stf ,x 10
	jpl i Lp52
	jpl i Lp53
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp56
	stf ,x 7
	saa 46
	swap cld sa dd
	ldt Lp57
	stf ,x 10
	jpl i Lp52
	jpl i Lp53
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp58
	stf ,x 7
	saa 43
	swap cld sa dd
	ldt Lp59
	stf ,x 10
	jpl i Lp52
	jpl i Lp53
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp60
	stf ,x 7
	saa 39
	swap cld sa dd
	ldt Lp61
	stf ,x 10
	jpl i Lp52
	jpl i Lp53
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp62
	stf ,x 7
	saa 44
	swap cld sa dd
	ldt Lp63
	stf ,x 10
	jpl i Lp52
	jpl i Lp53
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	saa 45
	swap cld sa dd
	ldt Lp65
	stf ,x 10
	jpl i Lp52
	jpl i Lp53
	jpl i Lp66
Lp49:	.word _5ENTR
Lp50:	.word Lt0
Lp51:	.word Lt1
Lp52:	.word _5UTBY
Lp53:	.word _5ERET
Lp54:	.word Lt2
Lp55:	.word Lt3
Lp56:	.word Lt4
Lp57:	.word Lt5
Lp58:	.word Lt6
Lp59:	.word Lt7
Lp60:	.word Lt8
Lp61:	.word Lt9
Lp62:	.word Lt10
Lp63:	.word Lt11
Lp64:	.word Lt12
Lp65:	.word Lt13
Lp66:	.word _5LEAV
Lt0:
	.word 0x414c
	.word 0x3438
Lt1:
	.word 0x7468
	.word 0x6520
	.word 0x5045
	.word 0x4552
	.word 0x2068
	.word 0x6173
	.word 0x206e
	.word 0x6f74
	.word 0x2064
	.word 0x6566
	.word 0x696e
	.word 0x6564
	.word 0x2075
	.word 0x7320
	.word 0x6173
	.word 0x2061
	.word 0x2046
	.word 0x5249
	.word 0x454e
	.word 0x4420
	.word 0x7379
	.word 0x7374
	.word 0x656d
	.word 0x2e24
Lt2:
	.word 0x414c
	.word 0x3236
Lt3:
	.word 0x6f6e
	.word 0x2074
	.word 0x6861
	.word 0x7420
	.word 0x6d61
	.word 0x6368
	.word 0x696e
	.word 0x653a
	.word 0x2020
	.word 0x4058
	.word 0x2d43
	.word 0x4f4d
	.word 0x4d24
Lt4:
	.word 0x414c
	.word 0x3437
Lt5:
	.word 0x2020
	.word 0x582d
	.word 0x433a
	.word 0x2044
	.word 0x4546
	.word 0x494e
	.word 0x452d
	.word 0x4652
	.word 0x4945
	.word 0x4e44
	.word 0x2d53
	.word 0x5953
	.word 0x5445
	.word 0x4d20
	.word 0x2020
	.word 0x5379
	.word 0x7374
	.word 0x656d
	.word 0x3f20
	.word 0x3c6f
	.word 0x7572
	.word 0x206e
	.word 0x6f3e
	.word 0x2400
Lt6:
	.word 0x414c
	.word 0x3434
Lt7:
	.word 0x6368
	.word 0x6563
	.word 0x6b20
	.word 0x6974
	.word 0x2077
	.word 0x6974
	.word 0x6820
	.word 0x4c49
	.word 0x5354
	.word 0x2d52
	.word 0x4f55
	.word 0x5449
	.word 0x4e47
	.word 0x2d49
	.word 0x4e46
	.word 0x4f20
	.word 0x2d20
	.word 0x6974
	.word 0x2070
	.word 0x7269
	.word 0x6e74
	.word 0x7324
Lt8:
	.word 0x414c
	.word 0x3430
Lt9:
	.word 0x2020
	.word 0x2254
	.word 0x3a20
	.word 0x2a2c
	.word 0x2062
	.word 0x7574
	.word 0x206e
	.word 0x6f20
	.word 0x6163
	.word 0x6365
	.word 0x7373
	.word 0x2074
	.word 0x6f20
	.word 0x7379
	.word 0x7374
	.word 0x656d
	.word 0x204e
	.word 0x4e4e
	.word 0x4e4e
	.word 0x2224
Lt10:
	.word 0x414c
	.word 0x3435
Lt11:
	.word 0x4e4f
	.word 0x5445
	.word 0x3a20
	.word 0x4445
	.word 0x462d
	.word 0x5245
	.word 0x4d4f
	.word 0x5445
	.word 0x2043
	.word 0x4c45
	.word 0x4152
	.word 0x5320
	.word 0x7468
	.word 0x6520
	.word 0x6672
	.word 0x6965
	.word 0x6e64
	.word 0x2065
	.word 0x6e74
	.word 0x7279
	.word 0x2c20
	.word 0x736f
	.word 0x2400
Lt12:
	.word 0x414c
	.word 0x3436
Lt13:
	.word 0x7468
	.word 0x6520
	.word 0x6e61
	.word 0x6d65
	.word 0x2063
	.word 0x6f6d
	.word 0x6573
	.word 0x2066
	.word 0x6972
	.word 0x7374
	.word 0x2061
	.word 0x6e64
	.word 0x2074
	.word 0x6865
	.word 0x2066
	.word 0x7269
	.word 0x656e
	.word 0x6420
	.word 0x4146
	.word 0x5445
	.word 0x5220
	.word 0x6974
	.word 0x2e24
Lr100:			# SHOWSTATUS
Ll88:
	copy ad1 sl dx
	jpl i Lp67
	.word 5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp68
	stf ,x 7
	ldf ,b -122
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp71
	stf ,x 7
	saa 7
	swap cld sa dd
	ldt Lp72
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp73
	stf ,x 7
	lda ,b -119
	.word 0154760
	std ,x 10
	jpl i Lp74
	jpl i Lp70
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp75
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp76
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	lda ,b -119
	jaf Ll43
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp78
	stf ,x 7
	saa 11
	swap cld sa dd
	ldt Lp79
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	jpl i Lp80
Ll43:
Ll42:
	lda ,b -119
	jap Ll45
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp82
	stf ,x 7
	saa 35
	swap cld sa dd
	ldt Lp83
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	jpl i Lp80
Ll45:
Ll44:
	lda ,b -119
	ldt Lp84
	skp da lst st
	jmp Ll47
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp86
	stf ,x 7
	saa 26
	swap cld sa dd
	ldt Lp87
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	jpl i Lp80
Ll47:
Ll46:
	lda ,b -119
	ldt Lp88
	skp da gre st
	jmp i Lp89
	rsub st da
	sta ,b -118
	ldt Lp90
	skp dt mgre sa
	jmp i Lp91
	skp da mgre
	jmp i Lp91
	copy sa dx
	ldx ,x i Lp92
	jmp ,x 0
Ll52:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp93
	stf ,x 7
	jmp Lk6
Lp67:	.word _5ENTR
Lp68:	.word Lt14
Lp69:	.word _5UTBY
Lp70:	.word _5ERET
Lp71:	.word Lt15
Lp72:	.word Lt16
Lp73:	.word Lt17
Lp74:	.word _5UTI4
Lp75:	.word Lt18
Lp76:	.word Lt19
Lp78:	.word Lt20
Lp79:	.word Lt21
Lp80:	.word _5LEAV
Lp82:	.word Lt22
Lp83:	.word Lt23
Lp84:	.word 16896
Lp86:	.word Lt24
Lp87:	.word Lt25
Lp88:	.word 16960
Lp89:	.word Ll49
Lp90:	.word 255
Lp91:	.word Ll51
Lp92:	.word Lb0
Lp93:	.word Lt26
Lk6:
	saa 38
	swap cld sa dd
	ldt Lp94
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	jpl i Lp97
	jpl i Lp70
	jmp i Lp98
Ll53:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp99
	stf ,x 7
	saa 32
	swap cld sa dd
	ldt Lp100
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	jpl i Lp97
	jpl i Lp70
	jmp i Lp98
Ll54:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp101
	stf ,x 7
	saa 23
	swap cld sa dd
	ldt Lp102
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	jmp i Lp98
Ll55:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp103
	stf ,x 7
	saa 28
	swap cld sa dd
	ldt Lp104
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	jmp i Lp98
Ll56:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp105
	stf ,x 7
	saa 40
	swap cld sa dd
	ldt Lp106
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	jmp Ll50
Ll57:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp107
	stf ,x 7
	saa 29
	swap cld sa dd
	ldt Lp108
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	jmp Ll50
Ll58:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp109
	stf ,x 7
	saa 26
	swap cld sa dd
	ldt Lp110
	stf ,x 10
	jpl i Lp69
	jpl i Lp70
	jmp Ll50
Ll59:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp111
	stf ,x 7
	saa 31
	swap cld sa dd
	ldt Lp112
	stf ,x 10
	jpl i Lp95
	jpl i Lp96
	jmp Ll50
Ll60:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp113
	stf ,x 7
	saa 37
	swap cld sa dd
	ldt Lp114
	stf ,x 10
	jpl i Lp95
	jpl i Lp96
	jmp Ll50
Ll51:
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk7
Lp94:	.word Lt27
Lp95:	.word _5UTBY
Lp96:	.word _5ERET
Lp97:	.word Lr99
Lp98:	.word Ll50
Lp99:	.word Lt28
Lp100:	.word Lt29
Lp101:	.word Lt30
Lp102:	.word Lt31
Lp103:	.word Lt32
Lp104:	.word Lt33
Lp105:	.word Lt34
Lp106:	.word Lt35
Lp107:	.word Lt36
Lp108:	.word Lt37
Lp109:	.word Lt38
Lp110:	.word Lt39
Lp111:	.word Lt40
Lp112:	.word Lt41
Lp113:	.word Lt42
Lp114:	.word Lt43
Lk7:
	saa 3
	swap cld sa dd
	ldt Lp115
	stf ,x 7
	saa 22
	swap cld sa dd
	ldt Lp116
	stf ,x 10
	jpl i Lp95
	jpl i Lp96
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp119
	stf ,x 7
	lda ,b -118
	swap cld sa dd
	std ,x 10
	jpl i Lp120
	jpl i Lp96
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp121
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp122
	stf ,x 10
	jpl i Lp95
	jpl i Lp96
Ll50:
	jpl i Lp123
Ll49:
Ll48:
	lda ,b -119
	sub Lp124
	sta ,b -118
	ldt Lp125
	skp dt mgre sa
	jmp i Lp126
	skp da mgre
	jmp i Lp126
	copy sa dx
	ldx ,x i Lp127
	jmp ,x 0
Ll63:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp128
	stf ,x 7
	saa 38
	swap cld sa dd
	ldt Lp129
	stf ,x 10
	jpl i Lp95
	jpl i Lp96
	jmp i Lp130
Ll64:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp131
	stf ,x 7
	saa 30
	swap cld sa dd
	ldt Lp132
	stf ,x 10
	jpl i Lp95
	jpl i Lp96
	jmp i Lp130
Ll65:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp133
	stf ,x 7
	saa 37
	swap cld sa dd
	ldt Lp134
	stf ,x 10
	jpl i Lp95
	jpl i Lp96
	jmp i Lp130
Ll66:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp135
	stf ,x 7
	saa 35
	swap cld sa dd
	ldt Lp136
	stf ,x 10
	jpl i Lp95
	jpl i Lp96
	jmp i Lp130
Ll67:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp137
	stf ,x 7
	saa 32
	swap cld sa dd
	ldt Lp138
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	jmp i Lp130
Ll68:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp139
	stf ,x 7
	saa 38
	swap cld sa dd
	jmp Lk8
Lp115:	.word Lt44
Lp116:	.word Lt45
Lp117:	.word _5UTBY
Lp118:	.word _5ERET
Lp119:	.word Lt46
Lp120:	.word _5UTI4
Lp121:	.word Lt47
Lp122:	.word Lt48
Lp123:	.word _5LEAV
Lp124:	.word 16896
Lp125:	.word 255
Lp126:	.word Ll62
Lp127:	.word Lb1
Lp128:	.word Lt50
Lp129:	.word Lt51
Lp130:	.word Ll61
Lp131:	.word Lt52
Lp132:	.word Lt53
Lp133:	.word Lt54
Lp134:	.word Lt55
Lp135:	.word Lt56
Lp136:	.word Lt57
Lp137:	.word Lt58
Lp138:	.word Lt59
Lp139:	.word Lt60
Lk8:
	ldt Lp140
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	jmp i Lp130
Ll69:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp144
	stf ,x 7
	saa 32
	swap cld sa dd
	ldt Lp145
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	jmp i Lp130
Ll70:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp146
	stf ,x 7
	saa 40
	swap cld sa dd
	ldt Lp147
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	jmp i Lp130
Ll71:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp148
	stf ,x 7
	saa 31
	swap cld sa dd
	ldt Lp149
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	jmp i Lp130
Ll72:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp150
	stf ,x 7
	saa 41
	swap cld sa dd
	ldt Lp151
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	jmp i Lp130
Ll73:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp152
	stf ,x 7
	saa 26
	swap cld sa dd
	ldt Lp153
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	jmp i Lp130
Ll74:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp154
	stf ,x 7
	saa 34
	swap cld sa dd
	ldt Lp155
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	jmp i Lp130
Ll75:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp156
	stf ,x 7
	saa 29
	swap cld sa dd
	ldt Lp157
	stf ,x 10
	jpl i Lp117
	jpl i Lp118
	jmp i Lp130
Ll76:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp158
	stf ,x 7
	saa 34
	swap cld sa dd
	ldt Lp159
	stf ,x 10
	jpl i Lp141
	jpl i Lp142
	jmp i Lp130
Ll77:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp160
	stf ,x 7
	jmp Lk9
Lp140:	.word Lt61
Lp141:	.word _5UTBY
Lp142:	.word _5ERET
Lp144:	.word Lt62
Lp145:	.word Lt63
Lp146:	.word Lt64
Lp147:	.word Lt65
Lp148:	.word Lt66
Lp149:	.word Lt67
Lp150:	.word Lt68
Lp151:	.word Lt69
Lp152:	.word Lt70
Lp153:	.word Lt71
Lp154:	.word Lt72
Lp155:	.word Lt73
Lp156:	.word Lt74
Lp157:	.word Lt75
Lp158:	.word Lt76
Lp159:	.word Lt77
Lp160:	.word Lt78
Lk9:
	saa 34
	swap cld sa dd
	ldt Lp161
	stf ,x 10
	jpl i Lp141
	jpl i Lp142
	jmp i Lp164
Ll78:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp165
	stf ,x 7
	saa 25
	swap cld sa dd
	ldt Lp166
	stf ,x 10
	jpl i Lp141
	jpl i Lp142
	jmp i Lp164
Ll79:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp167
	stf ,x 7
	saa 32
	swap cld sa dd
	ldt Lp168
	stf ,x 10
	jpl i Lp141
	jpl i Lp142
	jmp i Lp164
Ll80:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp169
	stf ,x 7
	saa 29
	swap cld sa dd
	ldt Lp170
	stf ,x 10
	jpl i Lp141
	jpl i Lp142
	jmp i Lp164
Ll81:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp171
	stf ,x 7
	saa 28
	swap cld sa dd
	ldt Lp172
	stf ,x 10
	jpl i Lp141
	jpl i Lp142
	jmp i Lp164
Ll82:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp173
	stf ,x 7
	saa 26
	swap cld sa dd
	ldt Lp174
	stf ,x 10
	jpl i Lp141
	jpl i Lp142
	jmp i Lp164
Ll83:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp175
	stf ,x 7
	saa 28
	swap cld sa dd
	ldt Lp176
	stf ,x 10
	jpl i Lp141
	jpl i Lp142
	jmp Ll61
Ll84:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp177
	stf ,x 7
	saa 27
	swap cld sa dd
	ldt Lp178
	stf ,x 10
	jpl i Lp141
	jpl i Lp142
	jmp Ll61
Ll85:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp179
	stf ,x 7
	saa 41
	swap cld sa dd
	ldt Lp180
	stf ,x 10
	jpl i Lp183
	jpl i Lp184
	jmp Ll61
Ll86:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp181
	stf ,x 7
	jmp Lk10
Lp161:	.word Lt79
Lp162:	.word _5UTBY
Lp163:	.word _5ERET
Lp164:	.word Ll61
Lp165:	.word Lt80
Lp166:	.word Lt81
Lp167:	.word Lt82
Lp168:	.word Lt83
Lp169:	.word Lt84
Lp170:	.word Lt85
Lp171:	.word Lt86
Lp172:	.word Lt87
Lp173:	.word Lt88
Lp174:	.word Lt89
Lp175:	.word Lt90
Lp176:	.word Lt91
Lp177:	.word Lt92
Lp178:	.word Lt93
Lp179:	.word Lt94
Lp180:	.word Lt95
Lp181:	.word Lt96
Lk10:
	saa 33
	swap cld sa dd
	ldt Lp182
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	jmp Ll61
Ll87:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp186
	stf ,x 7
	saa 35
	swap cld sa dd
	ldt Lp187
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
	jmp Ll61
Ll62:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp188
	stf ,x 7
	saa 25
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
	lda ,b -118
	swap cld sa dd
	std ,x 10
	jpl i Lp191
	jpl i Lp163
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp192
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp193
	stf ,x 10
	jpl i Lp162
	jpl i Lp163
Ll61:
	jpl i Lp194
Lp182:	.word Lt97
Lp183:	.word _5UTBY
Lp184:	.word _5ERET
Lp186:	.word Lt98
Lp187:	.word Lt99
Lp188:	.word Lt100
Lp189:	.word Lt101
Lp190:	.word Lt102
Lp191:	.word _5UTI4
Lp192:	.word Lt103
Lp193:	.word Lt104
Lp194:	.word _5LEAV
Lt14:
	.word 0x414c
	.word 0x3234
Lt15:
	.word 0x414c
	.word 0x3800
Lt16:
	.word 0x2073
	.word 0x7461
	.word 0x7475
	.word 0x7320
Lt17:
	.word 0x4936
Lt18:
	.word 0x414c
	.word 0x3100
Lt19:
	.word 0x2000
Lt20:
	.word 0x414c
	.word 0x3132
Lt21:
	.word 0x584d
	.word 0x4f4b
	.word 0x202d
	.word 0x2064
	.word 0x6f6e
	.word 0x6524
Lt22:
	.word 0x414c
	.word 0x3336
Lt23:
	.word 0x7261
	.word 0x7720
	.word 0x6b65
	.word 0x726e
	.word 0x656c
	.word 0x2065
	.word 0x7272
	.word 0x6f72
	.word 0x2c20
	.word 0x6e6f
	.word 0x7420
	.word 0x6120
	.word 0x6c69
	.word 0x6272
	.word 0x6172
	.word 0x7920
	.word 0x6f6e
	.word 0x6524
Lt24:
	.word 0x414c
	.word 0x3237
Lt25:
	.word 0x6d65
	.word 0x7373
	.word 0x6167
	.word 0x6520
	.word 0x7479
	.word 0x7065
	.word 0x2c20
	.word 0x6e6f
	.word 0x7420
	.word 0x616e
	.word 0x2065
	.word 0x7272
	.word 0x6f72
	.word 0x2400
Lt26:
	.word 0x414c
	.word 0x3339
Lt27:
	.word 0x5852
	.word 0x554e
	.word 0x4e20
	.word 0x756e
	.word 0x6b6e
	.word 0x6f77
	.word 0x6e20
	.word 0x6e61
	.word 0x6d65
	.word 0x206f
	.word 0x6620
	.word 0x7365
	.word 0x7276
	.word 0x6572
	.word 0x204f
	.word 0x5220
	.word 0x5359
	.word 0x5354
	.word 0x454d
	.word 0x2400
Lt28:
	.word 0x414c
	.word 0x3333
Lt29:
	.word 0x5852
	.word 0x4e52
	.word 0x4f20
	.word 0x6e6f
	.word 0x2061
	.word 0x6363
	.word 0x6573
	.word 0x7320
	.word 0x746f
	.word 0x2072
	.word 0x656d
	.word 0x6f74
	.word 0x6520
	.word 0x7379
	.word 0x7374
	.word 0x656d
	.word 0x2400
Lt30:
	.word 0x414c
	.word 0x3234
Lt31:
	.word 0x5852
	.word 0x534f
	.word 0x4b20
	.word 0x6f6b
	.word 0x202d
	.word 0x206e
	.word 0x6f74
	.word 0x2061
	.word 0x6e20
	.word 0x6572
	.word 0x726f
	.word 0x7224
Lt32:
	.word 0x414c
	.word 0x3239
Lt33:
	.word 0x5852
	.word 0x4953
	.word 0x4e20
	.word 0x696c
	.word 0x6c65
	.word 0x6761
	.word 0x6c20
	.word 0x7365
	.word 0x7276
	.word 0x6963
	.word 0x6520
	.word 0x6e75
	.word 0x6d62
	.word 0x6572
	.word 0x2400
Lt34:
	.word 0x414c
	.word 0x3431
Lt35:
	.word 0x5852
	.word 0x4444
	.word 0x4620
	.word 0x616e
	.word 0x6f74
	.word 0x6865
	.word 0x7220
	.word 0x706f
	.word 0x7274
	.word 0x2061
	.word 0x6c72
	.word 0x6561
	.word 0x6479
	.word 0x2068
	.word 0x6173
	.word 0x2074
	.word 0x6869
	.word 0x7320
	.word 0x6e61
	.word 0x6d65
	.word 0x2400
Lt36:
	.word 0x414c
	.word 0x3330
Lt37:
	.word 0x5852
	.word 0x4e53
	.word 0x5020
	.word 0x6e6f
	.word 0x2073
	.word 0x7061
	.word 0x6365
	.word 0x206c
	.word 0x6566
	.word 0x7420
	.word 0x666f
	.word 0x7220
	.word 0x6e61
	.word 0x6d65
	.word 0x7324
Lt38:
	.word 0x414c
	.word 0x3237
Lt39:
	.word 0x5852
	.word 0x554e
	.word 0x4d20
	.word 0x756e
	.word 0x6b6e
	.word 0x6f77
	.word 0x6e20
	.word 0x6d61
	.word 0x6769
	.word 0x6320
	.word 0x6e75
	.word 0x6d62
	.word 0x6572
	.word 0x2400
Lt40:
	.word 0x414c
	.word 0x3332
Lt41:
	.word 0x5852
	.word 0x5052
	.word 0x5620
	.word 0x6361
	.word 0x6c6c
	.word 0x6572
	.word 0x2077
	.word 0x6173
	.word 0x206e
	.word 0x6f74
	.word 0x2070
	.word 0x7269
	.word 0x7669
	.word 0x6c65
	.word 0x6765
	.word 0x6424
Lt42:
	.word 0x414c
	.word 0x3338
Lt43:
	.word 0x5852
	.word 0x4953
	.word 0x5920
	.word 0x696c
	.word 0x6c65
	.word 0x6761
	.word 0x6c20
	.word 0x7379
	.word 0x7374
	.word 0x656d
	.word 0x206e
	.word 0x756d
	.word 0x6265
	.word 0x7220
	.word 0x7061
	.word 0x7261
	.word 0x6d65
	.word 0x7465
	.word 0x7224
Lt44:
	.word 0x414c
	.word 0x3233
Lt45:
	.word 0x5852
	.word 0x4f55
	.word 0x5420
	.word 0x6572
	.word 0x726f
	.word 0x722c
	.word 0x2058
	.word 0x5220
	.word 0x6f66
	.word 0x6673
	.word 0x6574
	.word 0x2000
Lt46:
	.word 0x4936
Lt47:
	.word 0x414c
	.word 0x3100
Lt48:
	.word 0x2400
Lb0:
	.word Ll54
	.word Ll55
	.word Ll52
	.word Ll56
	.word Ll57
	.word Ll51
	.word Ll51
	.word Ll58
	.word Ll51
	.word Ll51
	.word Ll59
	.word Ll60
	.word Ll53
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
	.word Ll51
Lt50:
	.word 0x414c
	.word 0x3339
Lt51:
	.word 0x584d
	.word 0x5845
	.word 0x4e54
	.word 0x4d20
	.word 0x6e6f
	.word 0x7420
	.word 0x7465
	.word 0x726d
	.word 0x696e
	.word 0x6174
	.word 0x6564
	.word 0x202d
	.word 0x206e
	.word 0x6f74
	.word 0x6869
	.word 0x6e67
	.word 0x2074
	.word 0x6865
	.word 0x7265
	.word 0x2400
Lt52:
	.word 0x414c
	.word 0x3331
Lt53:
	.word 0x584d
	.word 0x5845
	.word 0x4e4f
	.word 0x5420
	.word 0x6e6f
	.word 0x206d
	.word 0x6f72
	.word 0x6520
	.word 0x5854
	.word 0x2d62
	.word 0x6c6f
	.word 0x636b
	.word 0x7320
	.word 0x6672
	.word 0x6565
	.word 0x2400
Lt54:
	.word 0x414c
	.word 0x3338
Lt55:
	.word 0x584d
	.word 0x5845
	.word 0x4952
	.word 0x4d20
	.word 0x6e6f
	.word 0x6e2d
	.word 0x6c6f
	.word 0x6361
	.word 0x6c20
	.word 0x7265
	.word 0x6d6f
	.word 0x7465
	.word 0x2070
	.word 0x6f72
	.word 0x7420
	.word 0x696c
	.word 0x6c65
	.word 0x6761
	.word 0x6c24
Lt56:
	.word 0x414c
	.word 0x3336
Lt57:
	.word 0x584d
	.word 0x5845
	.word 0x544d
	.word 0x4d20
	.word 0x7461
	.word 0x736b
	.word 0x2061
	.word 0x6c6c
	.word 0x6f77
	.word 0x6564
	.word 0x206e
	.word 0x6f20
	.word 0x6d6f
	.word 0x7265
	.word 0x206d
	.word 0x656d
	.word 0x6f72
	.word 0x7924
Lt58:
	.word 0x414c
	.word 0x3333
Lt59:
	.word 0x584d
	.word 0x5845
	.word 0x4e49
	.word 0x4d20
	.word 0x6661
	.word 0x6369
	.word 0x6c69
	.word 0x7479
	.word 0x206e
	.word 0x6f74
	.word 0x2069
	.word 0x6d70
	.word 0x6c65
	.word 0x6d65
	.word 0x6e74
	.word 0x6564
	.word 0x2400
Lt60:
	.word 0x414c
	.word 0x3339
Lt61:
	.word 0x584d
	.word 0x5845
	.word 0x4942
	.word 0x5020
	.word 0x696c
	.word 0x6c65
	.word 0x6761
	.word 0x6c20
	.word 0x6d65
	.word 0x7373
	.word 0x6167
	.word 0x6520
	.word 0x6275
	.word 0x6666
	.word 0x6572
	.word 0x2070
	.word 0x6f69
	.word 0x6e74
	.word 0x6572
	.word 0x2400
Lt62:
	.word 0x414c
	.word 0x3333
Lt63:
	.word 0x584d
	.word 0x5845
	.word 0x424e
	.word 0x5920
	.word 0x6d65
	.word 0x7373
	.word 0x6167
	.word 0x6520
	.word 0x6275
	.word 0x6666
	.word 0x6572
	.word 0x206e
	.word 0x6f74
	.word 0x2079
	.word 0x6f75
	.word 0x7273
	.word 0x2400
Lt64:
	.word 0x414c
	.word 0x3431
Lt65:
	.word 0x584d
	.word 0x5845
	.word 0x4952
	.word 0x5420
	.word 0x696c
	.word 0x6c65
	.word 0x6761
	.word 0x6c20
	.word 0x6675
	.word 0x6e63
	.word 0x7469
	.word 0x6f6e
	.word 0x2066
	.word 0x6f72
	.word 0x2052
	.word 0x5420
	.word 0x7072
	.word 0x6f67
	.word 0x7261
	.word 0x6d73
	.word 0x2400
Lt66:
	.word 0x414c
	.word 0x3332
Lt67:
	.word 0x584d
	.word 0x5845
	.word 0x4e4f
	.word 0x5020
	.word 0x6e6f
	.word 0x206d
	.word 0x6f72
	.word 0x6520
	.word 0x706f
	.word 0x7274
	.word 0x7320
	.word 0x6176
	.word 0x6169
	.word 0x6c61
	.word 0x626c
	.word 0x6524
Lt68:
	.word 0x414c
	.word 0x3432
Lt69:
	.word 0x584d
	.word 0x5845
	.word 0x4944
	.word 0x5220
	.word 0x6675
	.word 0x6e63
	.word 0x7469
	.word 0x6f6e
	.word 0x206e
	.word 0x6f74
	.word 0x2061
	.word 0x7661
	.word 0x696c
	.word 0x6162
	.word 0x6c65
	.word 0x2074
	.word 0x6f20
	.word 0x6472
	.word 0x6976
	.word 0x6572
	.word 0x7324
Lt70:
	.word 0x414c
	.word 0x3237
Lt71:
	.word 0x584d
	.word 0x5845
	.word 0x4e44
	.word 0x4d20
	.word 0x6e6f
	.word 0x2064
	.word 0x6566
	.word 0x6175
	.word 0x6c74
	.word 0x206d
	.word 0x6573
	.word 0x7361
	.word 0x6765
	.word 0x2400
Lt72:
	.word 0x414c
	.word 0x3335
Lt73:
	.word 0x584d
	.word 0x5845
	.word 0x4d43
	.word 0x4820
	.word 0x6d65
	.word 0x7373
	.word 0x6167
	.word 0x6520
	.word 0x6973
	.word 0x2061
	.word 0x6c72
	.word 0x6561
	.word 0x6479
	.word 0x2063
	.word 0x6861
	.word 0x696e
	.word 0x6564
	.word 0x2400
Lt74:
	.word 0x414c
	.word 0x3330
Lt75:
	.word 0x584d
	.word 0x5845
	.word 0x4246
	.word 0x4320
	.word 0x6d65
	.word 0x7373
	.word 0x6167
	.word 0x6520
	.word 0x6973
	.word 0x2069
	.word 0x6e20
	.word 0x6120
	.word 0x7175
	.word 0x6575
	.word 0x6524
Lt76:
	.word 0x414c
	.word 0x3335
Lt77:
	.word 0x584d
	.word 0x5845
	.word 0x4149
	.word 0x4e20
	.word 0x6b65
	.word 0x726e
	.word 0x656c
	.word 0x2061
	.word 0x6c72
	.word 0x6561
	.word 0x6479
	.word 0x2069
	.word 0x6e69
	.word 0x7469
	.word 0x616c
	.word 0x6973
	.word 0x6564
	.word 0x2400
Lt78:
	.word 0x414c
	.word 0x3335
Lt79:
	.word 0x584d
	.word 0x5845
	.word 0x424e
	.word 0x4320
	.word 0x7265
	.word 0x7475
	.word 0x726e
	.word 0x206f
	.word 0x6620
	.word 0x6120
	.word 0x626f
	.word 0x756e
	.word 0x6365
	.word 0x206d
	.word 0x6573
	.word 0x7361
	.word 0x6765
	.word 0x2400
Lt80:
	.word 0x414c
	.word 0x3236
Lt81:
	.word 0x584d
	.word 0x5845
	.word 0x574e
	.word 0x4120
	.word 0x7772
	.word 0x6974
	.word 0x6520
	.word 0x6e6f
	.word 0x7420
	.word 0x616c
	.word 0x6c6f
	.word 0x7765
	.word 0x6424
Lt82:
	.word 0x414c
	.word 0x3333
Lt83:
	.word 0x584d
	.word 0x5845
	.word 0x4e56
	.word 0x4920
	.word 0x6e6f
	.word 0x2076
	.word 0x616c
	.word 0x6964
	.word 0x2069
	.word 0x6e64
	.word 0x6972
	.word 0x6563
	.word 0x7420
	.word 0x6275
	.word 0x6666
	.word 0x6572
	.word 0x2400
Lt84:
	.word 0x414c
	.word 0x3330
Lt85:
	.word 0x584d
	.word 0x5845
	.word 0x494c
	.word 0x4620
	.word 0x696c
	.word 0x6c65
	.word 0x6761
	.word 0x6c20
	.word 0x6675
	.word 0x6e63
	.word 0x7469
	.word 0x6f6e
	.word 0x2063
	.word 0x6f64
	.word 0x6524
Lt86:
	.word 0x414c
	.word 0x3239
Lt87:
	.word 0x584d
	.word 0x5845
	.word 0x494d
	.word 0x4120
	.word 0x696e
	.word 0x7661
	.word 0x6c69
	.word 0x6420
	.word 0x6d61
	.word 0x6769
	.word 0x6320
	.word 0x6e75
	.word 0x6d62
	.word 0x6572
	.word 0x2400
Lt88:
	.word 0x414c
	.word 0x3237
Lt89:
	.word 0x584d
	.word 0x5845
	.word 0x4d46
	.word 0x4c20
	.word 0x6d65
	.word 0x7373
	.word 0x6167
	.word 0x6520
	.word 0x7370
	.word 0x6163
	.word 0x6520
	.word 0x6675
	.word 0x6c6c
	.word 0x2400
Lt90:
	.word 0x414c
	.word 0x3239
Lt91:
	.word 0x584d
	.word 0x5845
	.word 0x494c
	.word 0x4d20
	.word 0x696c
	.word 0x6c65
	.word 0x6761
	.word 0x6c20
	.word 0x6d65
	.word 0x7373
	.word 0x6167
	.word 0x6520
	.word 0x7369
	.word 0x7a65
	.word 0x2400
Lt92:
	.word 0x414c
	.word 0x3238
Lt93:
	.word 0x584d
	.word 0x5845
	.word 0x4950
	.word 0x4e20
	.word 0x696c
	.word 0x6c65
	.word 0x6761
	.word 0x6c20
	.word 0x706f
	.word 0x7274
	.word 0x206e
	.word 0x756d
	.word 0x6265
	.word 0x7224
Lt94:
	.word 0x414c
	.word 0x3432
Lt95:
	.word 0x584d
	.word 0x5845
	.word 0x5052
	.word 0x5620
	.word 0x7072
	.word 0x6976
	.word 0x696c
	.word 0x6567
	.word 0x6564
	.word 0x2066
	.word 0x756e
	.word 0x6374
	.word 0x696f
	.word 0x6e2c
	.word 0x206e
	.word 0x6f20
	.word 0x7072
	.word 0x6976
	.word 0x696c
	.word 0x6567
	.word 0x6524
Lt96:
	.word 0x414c
	.word 0x3334
Lt97:
	.word 0x584d
	.word 0x5845
	.word 0x5056
	.word 0x5220
	.word 0x7072
	.word 0x6976
	.word 0x696c
	.word 0x6567
	.word 0x6520
	.word 0x7265
	.word 0x7175
	.word 0x6573
	.word 0x7420
	.word 0x7265
	.word 0x6675
	.word 0x7365
	.word 0x6424
Lt98:
	.word 0x414c
	.word 0x3336
Lt99:
	.word 0x584d
	.word 0x5845
	.word 0x524e
	.word 0x4120
	.word 0x7265
	.word 0x6d6f
	.word 0x7465
	.word 0x2073
	.word 0x7973
	.word 0x7465
	.word 0x6d20
	.word 0x6e6f
	.word 0x7420
	.word 0x6176
	.word 0x6169
	.word 0x6c61
	.word 0x626c
	.word 0x6524
Lt100:
	.word 0x414c
	.word 0x3236
Lt101:
	.word 0x6c69
	.word 0x6272
	.word 0x6172
	.word 0x7920
	.word 0x6572
	.word 0x726f
	.word 0x722c
	.word 0x2058
	.word 0x4d58
	.word 0x206f
	.word 0x6666
	.word 0x7365
	.word 0x7420
Lt102:
	.word 0x4936
Lt103:
	.word 0x414c
	.word 0x3100
Lt104:
	.word 0x2400
Lb1:
	.word Ll63
	.word Ll64
	.word Ll65
	.word Ll62
	.word Ll66
	.word Ll67
	.word Ll68
	.word Ll69
	.word Ll70
	.word Ll71
	.word Ll72
	.word Ll73
	.word Ll74
	.word Ll75
	.word Ll76
	.word Ll77
	.word Ll78
	.word Ll79
	.word Ll80
	.word Ll81
	.word Ll82
	.word Ll83
	.word Ll84
	.word Ll85
	.word Ll86
	.word Ll87
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
	.word Ll62
Lr101:			# READCNFG
Ll125:
	copy ad1 sl dx
	jpl i Lp195
	.word 11
	stz ,b -122
	jmp Ll89
Ll90:
	copy sl dx
	stx ,b -114
	sta ,b -123
	saa 1
	sta ,b -116
	jmp i ,b -114
Ll89:
	stz ,b -116
	saa 3
	swap cld sa dd
	ldt Lp197
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp198
	stf ,x 9
	lda i Lp199
	sta ,x 12
	jpl i Lp200
	jpl Ll90
	sta ,b -122
	lda ,b -116
	jaz Ll92
	jpl i Lp202
Ll92:
Ll91:
	stz ,b -121
	jmp Ll93
Ll94:
	copy sl dx
	stx ,b -113
	sta ,b -123
	stz ,b -120
	jmp i ,b -113
Ll93:
Ll95:
	stz ,b -120
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp204
	jpl Ll94
	sta ,b -120
	and i Lp205
	sta ,b -120
	sat 32
	skp da lst st
	jmp Ll98
	stz ,b -120
Ll98:
Ll97:
	lda ,b -120
	jaz Ll100
	lda ,b -121
	sat 63
	skp da lst st
	jmp Ll102
	lda ,b -120
	ldx ,b -121
	ldt Lp209
	sbyt
	copy ad1 sx da
	sta ,b -121
Ll102:
Ll101:
Ll100:
Ll99:
	lda ,b -120
	jaz Ll96
	jmp Ll95
Ll96:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp211
	jpl Ll94
	lda ,b -121
	jaf Ll104
	jpl i Lp223
Ll104:
Ll103:
	stz ,b -118
	stz ,b -115
Ll105:
	lda ,b -118
	ldt ,b -121
	skp da lst st
	jmp Ll106
	lda ,b -115
	jaf Ll106
	ldx ,b -118
	ldt Lp209
	lbyt
	sat 58
	skp da eql st
	jmp Ll108
	saa 1
	sta ,b -115
	jmp Ll107
Ll108:
	copy ad1 sx da
	sta ,b -118
Ll107:
	jmp Ll105
Ll106:
	lda ,b -115
	jaf Ll110
	jpl i Lp223
Ll110:
Ll109:
	lda i Lp217
	jaf Ll112
	jpl i Lp223
Ll112:
Ll111:
	copy sa dt
	lda ,b -118
	skp da ueq st
	jmp Ll114
	jpl i Lp223
Ll114:
Ll113:
	stz ,b -119
Ll115:
	lda ,b -119
	ldt ,b -118
	skp da lst st
	jmp Ll116
	copy sa dx
	ldt Lp209
	lbyt
	ldt Lp221
	sta ,b -112
	lbyt
	copy sa dt
	lda ,b -112
	jmp Lk12
Lp195:	.word _5ENTR
Lp197:	.word Lv77
Lp198:	.word Lv78
Lp199:	.word Lv91
Lp200:	.word _MON50
Lp202:	.word _5LEAV
Lp204:	.word _MON1
Lp205:	.word Lv25
Lp209:	.word Lv84
Lp211:	.word _MON43
Lp217:	.word Lv72
Lp221:	.word Lv71
Lk12:
	skp da ueq st
	jmp Ll118
	jpl i Lp202
Ll118:
Ll117:
	copy ad1 sx da
	sta ,b -119
	jmp Ll115
Ll116:
	stz ,b -117
	lda ,b -118
	aaa 1
	sta ,b -119
Ll119:
	lda ,b -119
	ldt ,b -121
	skp da lst st
	jmp Ll120
	lda ,b -117
	ldt i Lp225
	skp da lst st
	jmp Ll122
	ldx ,b -119
	ldt Lp209
	lbyt
	ldx ,b -117
	ldt Lp227
	sbyt
	copy ad1 sx da
	sta ,b -117
Ll122:
Ll121:
	lda ,b -119
	aaa 1
	sta ,b -119
	jmp Ll119
Ll120:
	lda ,b -117
	skp lst sa
	jmp Ll124
	sta i Lp229
Ll124:
Ll123:
	jpl i Lp202
Lp223:	.word _5LEAV
Lp225:	.word Lv47
Lp227:	.word Lv64
Lp229:	.word Lv65
Lr102:			# MAKECNFG
Ll134:
	copy ad1 sl dx
	jpl i Lp230
	.word 3
	saa 1
	sta ,b -122
	ldt i Lp231
	skp dt gre sa
	jmp Ll129
Ll128:
	ldx ,b -122
	aax -1
	stx ,b -121
	sax 0
	ldt Lp233
	lbyt
	ldx ,b -121
	ldt Lp234
	sbyt
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp231
	skp dx eql st
	jmp Ll128
Ll129:
Ll126:
Ll127:
	saa 1
	sta ,b -122
	ldt i Lp235
	skp dt gre sa
	jmp Ll133
Ll132:
	ldx ,b -122
	aax -1
	stx ,b -121
	ldx ,b -122
	aax -1
	stx ,b -120
	ldx ,b -121
	ldt Lp237
	lbyt
	ldx ,b -120
	ldt Lp234
	sbyt
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp235
	skp dx eql st
	jmp Ll132
Ll133:
Ll130:
Ll131:
	lda Lp238
	sta ,b -121
	copy sb da
	aaa -121
	ldx ,b -126
	sta ,x 6
	saa 63
	swap cld sa dd
	ldt Lp234
	stf ,x 7
	lda Lp239
	sta ,x 10
	lda Lp240
	sta ,x 11
	jpl i Lp241
	jpl i Lp242
	jpl i Lp243
Lp230:	.word _5ENTR
Lp231:	.word Lv88
Lp233:	.word Lv83
Lp234:	.word Lv87
Lp235:	.word Lv86
Lp237:	.word Lv85
Lp238:	.word 145
Lp239:	.word Lv89
Lp240:	.word Lv90
Lp241:	.word _5MON_P
Lp242:	.word _5ERET
Lp243:	.word _5LEAV
	.globl _WRITECN
_WRITECN:
Lr103:			# WRITECNFG
Ll157:
	copy ad1 sl dx
	jpl i Lp244
	.word 9
	stz ,b -122
	jmp Ll135
Ll136:
	copy sl dx
	stx ,b -117
	sta ,b -123
	saa 1
	sta ,b -118
	jmp i ,b -117
Ll135:
	stz ,b -118
	saa 3
	swap cld sa dd
	ldt Lp246
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp247
	stf ,x 9
	lda i Lp248
	sta ,x 12
	jpl i Lp249
	jpl Ll136
	sta ,b -122
	lda ,b -118
	jaz Ll138
	jmp Ll139
Ll140:
	copy sl dx
	stx ,b -116
	sta ,b -123
	jmp i ,b -116
Ll139:
	jpl i Lp252
	jpl Ll140
	jmp Ll141
Ll142:
	copy sl dx
	stx ,b -115
	sta ,b -123
	saa 1
	sta ,b -118
	jmp i ,b -115
Ll141:
	stz ,b -118
	saa 3
	swap cld sa dd
	ldt Lp246
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp247
	stf ,x 9
	lda i Lp248
	sta ,x 12
	jpl i Lp249
	jpl Ll142
	sta ,b -122
Ll138:
Ll137:
	lda ,b -118
	jaz Ll144
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp255
	stf ,x 7
	saa 24
	swap cld sa dd
	ldt Lp256
	stf ,x 10
	jpl i Lp273
	jpl Ll142
	jpl i Lp274
Ll144:
Ll143:
	jmp Ll145
Ll146:
	copy sl dx
	stx ,b -114
	sta ,b -123
	saa 1
	sta ,b -119
	jmp i ,b -114
Ll145:
	stz ,b -119
	saa 1
	sta ,b -121
	ldt i Lp260
	skp dt gre sa
	jmp Ll150
Ll149:
	ldx ,b -121
	aax -1
	ldt Lp262
	lbyt
	sta ,b -120
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	jpl i Lp267
	jpl Ll146
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp260
	skp dx eql st
	jmp Ll149
Ll150:
Ll147:
Ll148:
	saa 58
	sta ,b -120
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	jpl i Lp267
	jpl Ll146
	saa 1
	sta ,b -121
	ldt i Lp264
	skp dt gre sa
	jmp Ll154
Ll153:
	ldx ,b -121
	aax -1
	ldt Lp266
	lbyt
	sta ,b -120
	lda ,b -122
	ldx ,b -126
	jmp Lk15
Lp244:	.word _5ENTR
Lp246:	.word Lv77
Lp247:	.word Lv78
Lp248:	.word Lv92
Lp249:	.word _MON50
Lp252:	.word Lr102
Lp255:	.word Lt106
Lp256:	.word Lt107
Lp257:	.word _5UTBY
Lp258:	.word _5LEAV
Lp260:	.word Lv72
Lp262:	.word Lv71
Lp263:	.word _MON2
Lp264:	.word Lv65
Lp266:	.word Lv64
Lk15:
	sta ,x 6
	lda ,b -120
	jpl i Lp263
	jpl Ll146
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp264
	skp dx eql st
	jmp Ll153
Ll154:
Ll151:
Ll152:
	lda i Lp268
	sta ,b -120
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	jpl i Lp263
	jpl Ll146
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp269
	jpl Ll146
	lda ,b -119
	jaz Ll156
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp271
	stf ,x 7
	saa 24
	swap cld sa dd
	ldt Lp272
	stf ,x 10
	jpl i Lp257
	jpl Ll146
Ll156:
Ll155:
	jpl i Lp258
Lp267:	.word _MON2
Lp268:	.word Lv26
Lp269:	.word _MON43
Lp271:	.word Lt108
Lp272:	.word Lt109
Lp273:	.word _5UTBY
Lp274:	.word _5LEAV
Lt106:
	.word 0x414c
	.word 0x3235
Lt107:
	.word 0x6361
	.word 0x6e6e
	.word 0x6f74
	.word 0x2073
	.word 0x6176
	.word 0x6520
	.word 0x7468
	.word 0x6520
	.word 0x6e69
	.word 0x636b
	.word 0x6e61
	.word 0x6d65
	.word 0x2400
Lt108:
	.word 0x414c
	.word 0x3235
Lt109:
	.word 0x6e69
	.word 0x636b
	.word 0x6e61
	.word 0x6d65
	.word 0x206e
	.word 0x6f74
	.word 0x2066
	.word 0x756c
	.word 0x6c79
	.word 0x2073
	.word 0x6176
	.word 0x6564
	.word 0x2400
Lr104:			# NAMEFROMSINTRAN
Ll182:
	copy ad1 sl dx
	jpl i Lp275
	.word 6
	stz ,b -122
Ll160:
	saa 32
	ldx ,b -122
	ldt Lp276
	sbyt
	copy ad1 sx da
	sta ,b -122
	sat 31
	skp dx eql st
	jmp Ll160
Ll161:
Ll158:
Ll159:
	jmp Ll162
Ll163:
	copy sl dx
	stx ,b -119
	sta ,b -123
	saa 1
	sta ,b -120
	jmp i ,b -119
Ll162:
	stz ,b -120
	stz i Lp278
	stz i Lp279
	stz i Lp280
	stz ,b -122
Ll166:
	saa 32
	ldx ,b -122
	ldt Lp281
	sbyt
	copy ad1 sx da
	sta ,b -122
	sat 63
	skp dx eql st
	jmp Ll166
Ll167:
Ll164:
Ll165:
	lda Lp282
	sta ,b -118
	copy sb da
	aaa -118
	ldx ,b -126
	sta ,x 6
	saa 31
	swap cld sa dd
	ldt Lp276
	stf ,x 7
	lda Lp278
	sta ,x 10
	lda Lp279
	sta ,x 11
	lda Lp280
	sta ,x 12
	saa 63
	swap cld sa dd
	ldt Lp281
	stf ,x 13
	jpl i Lp283
	jpl Ll163
	jmp Ll168
Ll169:
	copy sl dx
	stx ,b -118
	sta ,b -123
	jmp i ,b -118
Ll168:
	lda ,b -120
	jaz Ll171
	jpl i Lp286
Ll171:
Ll170:
	stz ,b -121
Ll172:
	lda ,b -121
	sat 31
	skp da lst st
	jmp Ll173
	copy sa dx
	ldt Lp276
	lbyt
	sat 32
	skp da ueq st
	jmp Ll173
	ldt Lp276
	lbyt
	jaz Ll173
	ldt Lp276
	lbyt
	sat 39
	skp da ueq st
	jmp Ll173
	copy ad1 sx da
	sta ,b -121
	jmp Ll172
Ll173:
	lda ,b -121
	sta i Lp288
	lda ,b -121
	jaf Ll175
	jpl i Lp286
Ll175:
Ll174:
	ldt i Lp290
	skp dt lst sa
	jmp Ll177
	copy st da
	sta ,b -121
Ll177:
Ll176:
	stz ,b -122
	aaa -1
	sta ,b -117
	copy sa dt
	lda ,b -122
	skp dt gre sa
	jmp Ll181
Ll180:
	ldx ,b -122
	ldt Lp276
	lbyt
	ldt Lp293
	sbyt
	copy ad1 sx da
	sta ,b -122
	ldt ,b -117
	skp dx eql st
	jmp Ll180
Ll181:
Ll178:
Ll179:
	lda ,b -121
	sta i Lp294
	jpl i Lp286
Lp275:	.word _5ENTR
Lp276:	.word Lv71
Lp278:	.word Lv73
Lp279:	.word Lv74
Lp280:	.word Lv75
Lp281:	.word Lv76
Lp282:	.word 140
Lp283:	.word _5MON_P
Lp286:	.word _5LEAV
Lp288:	.word Lv72
Lp290:	.word Lv47
Lp293:	.word Lv64
Lp294:	.word Lv65
Lr105:			# SETUPNAME
Ll187:
	copy ad1 sl dx
	jpl i Lp295
	.word 3
	saa 1
	sta ,b -122
	ldt i Lp296
	skp dt gre sa
	jmp Ll186
Ll185:
	ldx ,b -122
	aax -1
	stx ,b -121
	ldx ,b -122
	aax -1
	stx ,b -120
	ldx ,b -121
	ldt Lp298
	lbyt
	ldx ,b -120
	ldt Lp299
	sbyt
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp296
	skp dx eql st
	jmp Ll185
Ll186:
Ll183:
Ll184:
	lda i Lp296
	sta i Lp300
	jpl i Lp301
	jpl i Lp302
	jpl i Lp303
	jpl i Lp302
	jpl i Lp304
Lp295:	.word _5ENTR
Lp296:	.word Lv67
Lp298:	.word Lv66
Lp299:	.word Lv64
Lp300:	.word Lv65
Lp301:	.word Lr104
Lp302:	.word _5ERET
Lp303:	.word Lr101
Lp304:	.word _5LEAV
Lr106:			# SETROOM
Ll192:
	copy ad1 sl dx
	jpl i Lp305
	.word 4
	saa 1
	sta ,b -120
	ldt ,b -121
	skp dt gre sa
	jmp Ll191
Ll190:
	lda ,b -122
	add ,b -120
	aaa -1
	ldx ,b -120
	aax -1
	stx ,b -119
	copy sa dx
	ldt Lp307
	lbyt
	ldx ,b -119
	ldt Lp308
	sbyt
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -121
	skp dx eql st
	jmp Ll190
Ll191:
Ll188:
Ll189:
	lda ,b -121
	sta i Lp309
	stz i Lp310
	jpl i Lp311
Lp305:	.word _5ENTR
Lp307:	.word Lv50
Lp308:	.word Lv54
Lp309:	.word Lv55
Lp310:	.word Lv57
Lp311:	.word _5LEAV
	.globl _SETTOPI
_SETTOPI:
Lr107:			# SETTOPIC
Ll201:
	copy ad1 sl dx
	jpl i Lp312
	.word 5
	lda ,b -121
	sta ,b -119
	ldt i Lp313
	skp dt lst sa
	jmp Ll194
	copy st da
	sta ,b -119
Ll194:
Ll193:
	jap Ll196
	stz ,b -119
Ll196:
Ll195:
	saa 1
	sta ,b -120
	ldt ,b -119
	skp dt gre sa
	jmp Ll200
Ll199:
	lda ,b -122
	add ,b -120
	aaa -1
	ldx ,b -120
	aax -1
	stx ,b -118
	copy sa dx
	ldt Lp317
	lbyt
	ldx ,b -118
	ldt Lp318
	sbyt
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -119
	skp dx eql st
	jmp Ll199
Ll200:
Ll197:
Ll198:
	lda ,b -119
	sta i Lp319
	jpl i Lp320
Lp312:	.word _5ENTR
Lp313:	.word Lv48
Lp317:	.word Lv46
Lp318:	.word Lv56
Lp319:	.word Lv57
Lp320:	.word _5LEAV
	.globl _SHOWROO
_SHOWROO:
Lr108:			# SHOWROOM
Ll206:
	copy ad1 sl dx
	jpl i Lp321
	.word 1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp322
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp323
	stf ,x 10
	jpl i Lp324
	jpl i Lp325
	saa 1
	sta ,b -122
	ldt i Lp326
	skp dt gre sa
	jmp Ll205
Ll204:
	ldx ,b -122
	aax -1
	ldt Lp328
	lbyt
	sax 0
	ldt Lp329
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp330
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp329
	stf ,x 10
	jpl i Lp324
	jpl i Lp325
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp326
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
	ldt Lp331
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp332
	stf ,x 10
	jpl i Lp324
	jpl i Lp325
	jpl i Lp333
Lp321:	.word _5ENTR
Lp322:	.word Lt110
Lp323:	.word Lt111
Lp324:	.word _5UTBY
Lp325:	.word _5ERET
Lp326:	.word Lv55
Lp328:	.word Lv54
Lp329:	.word Lv51
Lp330:	.word Lt112
Lp331:	.word Lt113
Lp332:	.word Lt114
Lp333:	.word _5LEAV
Lt110:
	.word 0x414c
	.word 0x3100
Lt111:
	.word 0x2800
Lt112:
	.word 0x414c
	.word 0x3100
Lt113:
	.word 0x414c
	.word 0x3100
Lt114:
	.word 0x2900
Lr109:			# SETMYNAME
Ll211:
	copy ad1 sl dx
	jpl i Lp334
	.word 4
	saa 1
	sta ,b -120
	ldt ,b -121
	skp dt gre sa
	jmp Ll210
Ll209:
	lda ,b -122
	add ,b -120
	aaa -1
	ldx ,b -120
	aax -1
	stx ,b -119
	copy sa dx
	ldt Lp336
	lbyt
	ldx ,b -119
	ldt Lp337
	sbyt
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -121
	skp dx eql st
	jmp Ll209
Ll210:
Ll207:
Ll208:
	lda ,b -121
	sta i Lp338
	jpl i Lp339
Lp334:	.word _5ENTR
Lp336:	.word Lv50
Lp337:	.word Lv64
Lp338:	.word Lv65
Lp339:	.word _5LEAV
	.globl _SHOWMYN
_SHOWMYN:
Lr110:			# SHOWMYNAME
Ll216:
	copy ad1 sl dx
	jpl i Lp340
	.word 1
	saa 1
	sta ,b -122
	ldt i Lp341
	skp dt gre sa
	jmp Ll215
Ll214:
	ldx ,b -122
	aax -1
	ldt Lp343
	lbyt
	sax 0
	ldt Lp344
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp345
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp344
	stf ,x 10
	jpl i Lp346
	jpl i Lp347
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp341
	skp dx eql st
	jmp Ll214
Ll215:
Ll212:
Ll213:
	jpl i Lp348
Lp340:	.word _5ENTR
Lp341:	.word Lv65
Lp343:	.word Lv64
Lp344:	.word Lv51
Lp345:	.word Lt115
Lp346:	.word _5UTBY
Lp347:	.word _5ERET
Lp348:	.word _5LEAV
Lt115:
	.word 0x414c
	.word 0x3100
Lr111:			# SENDJOIN
Ll223:
	copy ad1 sl dx
	jpl i Lp349
	.word 6
	saa 63
	swap cld sa dd
	ldt Lp350
	ldx ,b -126
	stf ,x 6
	saa 64
	sta ,x 9
	lda i Lp351
	sta ,x 10
	saa 123
	sta ,x 11
	saa -1
	swap cld sa dd
	ldt Lp352
	stf ,x 12
	lda i Lp353
	aaa -1
	swap cld sa dd
	ldt Lp354
	stf ,b -120
	ldf ,b -120
	stf ,x 15
	jpl i Lp355
	jpl i Lp376
	sta ,b -117
	ldx ,b -126
	lda ,x 10
	sta i Lp351
	lda ,b -117
	sta i Lp357
	jaz Ll218
	saa 6
	swap cld sa dd
	ldt Lp359
	stf ,x 6
	lda i Lp357
	sta ,x 9
	jpl i Lp375
	jpl i Lp376
	jpl i Lp377
Ll218:
Ll217:
	ldx ,b -126
	stz ,x 6
	lda Lp362
	sta ,x 7
	jpl i Lp363
	jpl i Lp376
	sta ,b -117
	ldx ,b -126
	lda ,x 8
	sta ,b -122
	lda ,b -117
	sta i Lp357
	jaz Ll220
	saa 6
	swap cld sa dd
	ldt Lp365
	stf ,x 6
	lda i Lp357
	sta ,x 9
	jpl i Lp375
	jpl i Lp376
	jpl i Lp377
Ll220:
Ll219:
	lda i Lp351
	sta i Lp366
	ldx ,b -126
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp350
	radd st da
	sta ,x 8
	stz ,x 9
	lda i Lp366
	sta ,x 10
	jpl i Lp367
	jpl i Lp376
	sta ,b -117
	ldx ,b -126
	lda ,x 11
	sta i Lp368
	lda ,b -117
	sta i Lp357
	jpl i Lp369
	jpl i Lp376
	sta ,b -121
	ldx ,b -126
	stz ,x 6
	lda i Lp368
	sta ,x 7
	sat 0
	sht shr 1
	lda Lp370
	radd st da
	sta ,x 8
	stz ,x 9
	lda ,b -121
	sta ,x 10
	jpl i Lp367
	jpl i Lp376
	sta ,b -117
	ldx ,b -126
	lda ,x 11
	sta i Lp351
	lda ,b -117
	sta i Lp357
	stz ,x 6
	lda ,b -122
	sta ,x 7
	lda i Lp371
	sta ,x 8
	jpl i Lp372
	jpl i Lp376
	sta i Lp357
	jaz Ll222
	saa 17
	swap cld sa dd
	ldt Lp374
	ldx ,b -126
	jmp Lk24
Lp349:	.word _5ENTR
Lp350:	.word Lv43
Lp351:	.word Lv95
Lp352:	.word Lv62
Lp353:	.word Lv59
Lp354:	.word Lv58
Lp355:	.word _XMPBLET
Lp356:	.word _5ERET
Lp357:	.word Lv94
Lp359:	.word Lt116
Lp360:	.word Lr100
Lp361:	.word _5LEAV
Lp362:	.word 200
Lp363:	.word _XMPFGET
Lp365:	.word Lt117
Lp366:	.word Lv96
Lp367:	.word _XMPFWRI
Lp368:	.word Lv97
Lp369:	.word Lr94
Lp370:	.word Lv44
Lp371:	.word Lv93
Lp372:	.word _XMPROUT
Lp374:	.word Lt118
Lk24:
	stf ,x 6
	lda i Lp357
	sta ,x 9
	jpl i Lp360
	jpl i Lp356
Ll222:
Ll221:
	jpl i Lp361
Lp375:	.word Lr100
Lp376:	.word _5ERET
Lp377:	.word _5LEAV
Lt116:
	.word 0x786d
	.word 0x7062
	.word 0x6c65
	.word 0x7400
Lt117:
	.word 0x786d
	.word 0x7066
	.word 0x6765
	.word 0x7400
Lt118:
	.word 0x786d
	.word 0x7072
	.word 0x6f75
	.word 0x7420
	.word 0x2874
	.word 0x6865
	.word 0x206a
	.word 0x6f69
	.word 0x6e29
	.globl _SENDTOS
_SENDTOS:
Lr112:			# SENDTOSERVER
Ll226:
	copy ad1 sl dx
	jpl i Lp378
	.word 3
	ldx ,b -126
	stz ,x 6
	lda ,b -122
	sta ,x 7
	jpl i Lp379
	jpl i Lp380
	sta ,b -120
	ldx ,b -126
	lda ,x 8
	sta ,b -121
	lda ,b -120
	sta i Lp381
	jaz Ll225
	jpl i Lp383
Ll225:
Ll224:
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp384
	radd st da
	sta ,x 8
	stz ,x 9
	lda ,b -122
	sta ,x 10
	jpl i Lp385
	jpl i Lp380
	sta ,b -120
	ldx ,b -126
	lda ,x 11
	sta i Lp386
	lda ,b -120
	sta i Lp381
	stz ,x 6
	lda ,b -121
	sta ,x 7
	lda i Lp387
	sta ,x 8
	ldd i Lp388
	std ,x 9
	jpl i Lp389
	jpl i Lp380
	sta i Lp381
	jpl i Lp383
Lp378:	.word _5ENTR
Lp379:	.word _XMPFGET
Lp380:	.word _5ERET
Lp381:	.word Lv94
Lp383:	.word _5LEAV
Lp384:	.word Lv44
Lp385:	.word _XMPFWRI
Lp386:	.word Lv97
Lp387:	.word Lv93
Lp388:	.word Lv107
Lp389:	.word _XMPSEND
Lv115:			# PANELUP
	.word 0x0000
Lv116:			# PANROW
	.word 0x0000
Lv117:			# PANCOL
	.word 0x0000
Lv118:			# PANHIGH
	.word 0x0000
Lv119:			# PANWID
	.word 0x0000
	.globl _CACHE
_CACHE:
Lv120:			# CACHE
	.space 11550
Lv121:			# WINCOUNT
	.space 5
Lv122:			# WINFIRST
	.space 5
Lv123:			# WINVIEW
	.space 5
	.globl _WINUNRE
_WINUNRE:
Lv124:			# WINUNREAD
	.space 5
Lv125:			# WINUSED
	.space 5
Lv126:			# WINBELL
	.space 5
	.globl _WINTOTA
_WINTOTA:
Lv127:			# WINTOTAL
	.space 5
Lv128:			# WINLABEL
	.space 40
Lv129:			# WINLABLEN
	.space 5
	.globl _CURWIN
_CURWIN:
Lv130:			# CURWIN
	.word 0x0001
	.globl _CACHECO
_CACHECO:
Lv131:			# CACHECOUNT
	.word 0x0000
Lv132:			# CACHEFIRST
	.word 0x0000
	.globl _VIEWFRO
_VIEWFRO:
Lv133:			# VIEWFROM
	.word 0x0000
Lv134:			# LASTTELL
	.space 39
Lv135:			# LASTTELLLEN
	.word 0x0000
Lv136:			# ROWSHOWN
	.space 17
Lv137:			# SHADOWWIN
	.word 0x0000
Lv138:			# BLANKROW
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2000
Lv139:			# LASTMIN
	.word 0xffff
Lv140:			# LASTHOUR
	.word 0xffff
Lv141:			# LASTCOUNT
	.word 0xffff
Lv142:			# LASTVIEW
	.word 0xffff
Lv143:			# LASTREMOTE
	.word 0xffff
Lv144:			# LASTROOMLEN
	.word 0xffff
Lv145:			# LASTTOPICL
	.word 0xffff
Lv146:			# LASTROOM
	.space 10
Lv147:			# INPUTDIRTY
	.word 0x0001
Lv148:			# LINEBUF
	.space 39
Lv149:			# CAL
	.space 7
Lv150:			# SAWREMOTE
	.word 0x0000
Lv151:			# DIGITS
	.word 0x3031
	.word 0x3233
	.word 0x3435
	.word 0x3637
	.word 0x3839
Lv152:			# COLONBYTE
	.word 0x3a00
Lv153:			# STARBYTE
	.word 0x2a00
Lv154:			# ATBYTE
	.word 0x4000
Lv155:			# ECHOTAB
	.space 8
Lv156:			# TERMTYPE
	.space 2
Lv157:			# TERMKIND
	.space 2
	.globl _HERECOU
_HERECOU:
Lv158:			# HERECOUNT
	.word 0x0000
	.word 0x0000
	.globl _SCREENO
_SCREENO:
Lv159:			# SCREENON
	.word 0x0000
Lr113:			# WINENTER
Ll227:
	copy ad1 sl dx
	jpl i Lp390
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
	jpl i Lp391
	jpl i Lp392
	sta ,b -118
	jpl i Lp393
Lp390:	.word _5ENTR
Lp391:	.word _VTDSCR
Lp392:	.word _5ERET
Lp393:	.word _5LEAV
Lr114:			# WINLEAVE
Ll228:
	copy ad1 sl dx
	jpl i Lp394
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
	jpl i Lp395
	jpl i Lp396
	sta ,b -122
	jpl i Lp397
Lp394:	.word _5ENTR
Lp395:	.word _VTDSCR
Lp396:	.word _5ERET
Lp397:	.word _5LEAV
	.globl _FLUSH
_FLUSH:
Lr115:			# FLUSH
Ll229:
	copy ad1 sl dx
	jpl i Lp398
	.word 1
	jpl i Lp399
	jpl i Lp400
	sta ,b -122
	jpl i Lp401
Lp398:	.word _5ENTR
Lp399:	.word _VTWBUF
Lp400:	.word _5ERET
Lp401:	.word _5LEAV
Lr116:			# PUT2
Ll232:
	copy ad1 sl dx
	jpl i Lp402
	.word 4
	lda ,b -121
	sta ,b -120
	jap Ll231
	stz ,b -120
Ll231:
Ll230:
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
	ldt Lp404
	lbyt
	ldx ,b -122
	ldt Lp405
	sbyt
	lda ,b -120
	.word 0154760
	sat 10
	rdiv st
	copy sd da
	aax 1
	stx ,b -119
	copy sa dx
	ldt Lp404
	lbyt
	ldx ,b -119
	ldt Lp405
	sbyt
	jpl i Lp406
Lp402:	.word _5ENTR
Lp404:	.word Lv151
Lp405:	.word Lv148
Lp406:	.word _5LEAV
Lr117:			# PUTNUM
Ll245:
	copy ad1 sl dx
	jpl i Lp407
	.word 11
	copy sb da
	aaa -113
	sta ,b -116
	lda ,b -121
	sta ,b -119
	jap Ll234
	stz ,b -119
Ll234:
Ll233:
	lda ,b -119
	ldt Lp409
	skp dt lst sa
	jmp Ll236
	lda Lp411
	sta ,b -119
Ll236:
Ll235:
	stz ,b -118
	jaf Ll238
	sax 0
	ldt Lp413
	lbyt
	ldx ,b -122
	ldt Lp414
	sbyt
	saa 1
	jpl i Lp415
Ll238:
Ll237:
Ll239:
	lda ,b -119
	skp lst sa
	jmp Ll240
	.word 0154760
	sat 10
	rdiv st
	copy sd da
	copy sa dx
	ldt Lp413
	lbyt
	ldx ,b -118
	ldt ,b -116
	sbyt
	copy ad1 sx da
	sta ,b -118
	lda ,b -119
	.word 0154760
	sat 10
	rdiv st
	sta ,b -119
	jmp Ll239
Ll240:
	saa 1
	sta ,b -117
	ldt ,b -118
	skp dt gre sa
	jmp Ll244
Ll243:
	lda ,b -118
	sub ,b -117
	sta ,b -115
	lda ,b -122
	add ,b -117
	aaa -1
	sta ,b -114
	ldx ,b -115
	ldt ,b -116
	lbyt
	ldx ,b -114
	ldt Lp414
	sbyt
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -118
	skp dx eql st
	jmp Ll243
Ll244:
Ll241:
Ll242:
	lda ,b -118
	jpl i Lp415
Lp407:	.word _5ENTR
Lp409:	.word 9999
Lp411:	.word 9999
Lp413:	.word Lv151
Lp414:	.word Lv148
Lp415:	.word _5LEAV
Lr118:			# BLANKLINE
Ll250:
	copy ad1 sl dx
	jpl i Lp418
	.word 1
	stz ,b -122
Ll248:
	sax 0
	ldt Lp419
	lbyt
	ldx ,b -122
	ldt Lp420
	sbyt
	copy ad1 sx da
	sta ,b -122
	sat 76
	skp dx eql st
	jmp Ll248
Ll249:
Ll246:
Ll247:
	jpl i Lp421
Lp418:	.word _5ENTR
Lp419:	.word Lv52
Lp420:	.word Lv148
Lp421:	.word _5LEAV
Lr119:			# PUTFIELD
Ll259:
	copy ad1 sl dx
	jpl i Lp422
	.word 10
	lda ,b -118
	aaa 1
	sta ,b -115
	ldt ,b -121
	skp dt lst sa
	jmp Ll252
	copy st da
	sta ,b -115
Ll252:
Ll251:
	skp lst sa
	jmp Ll254
	stz ,b -116
	aaa -1
	sta ,b -114
	copy sa dt
	lda ,b -116
	skp dt gre sa
	jmp Ll258
Ll257:
	lda ,b -122
	add ,b -116
	sta ,b -113
	ldx ,b -116
	ldt ,b -120
	lbyt
	ldx ,b -113
	ldt Lp426
	sbyt
	ldx ,b -116
	copy ad1 sx da
	sta ,b -116
	ldt ,b -114
	skp dx eql st
	jmp Ll257
Ll258:
Ll255:
Ll256:
Ll254:
Ll253:
	lda ,b -115
	jpl i Lp427
Lp422:	.word _5ENTR
Lp426:	.word Lv148
Lp427:	.word _5LEAV
Lr120:			# PUTWHO
Ll294:
	copy ad1 sl dx
	jpl i Lp428
	.word 14
	lda ,b -120
	aaa 1
	sta ,b -119
	sat 12
	skp dt gre sa
	jmp Ll261
	stz ,b -118
	aaa -1
	sta ,b -114
	copy sa dt
	lda ,b -118
	skp dt gre sa
	jmp Ll265
Ll264:
	saa 7
	add ,b -118
	sta ,b -113
	ldx ,b -118
	ldt ,b -122
	lbyt
	ldx ,b -113
	ldt Lp431
	sbyt
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -114
	skp dx eql st
	jmp Ll264
Ll265:
Ll262:
Ll263:
	jpl i Lp443
Ll261:
Ll260:
	saa -1
	sta ,b -117
	stz ,b -118
	lda ,b -119
	aaa -1
	sta ,b -113
	copy sa dt
	lda ,b -118
	skp dt gre sa
	jmp Ll269
Ll268:
	lda ,b -117
	jap Ll271
	ldx ,b -118
	ldt ,b -122
	lbyt
	sax 0
	ldt Lp435
	sta ,b -112
	lbyt
	copy sa dt
	lda ,b -112
	skp da eql st
	jmp Ll273
	lda ,b -118
	sta ,b -117
Ll273:
Ll272:
Ll271:
Ll270:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -113
	skp dx eql st
	jmp Ll268
Ll269:
Ll266:
Ll267:
	lda ,b -117
	jap Ll275
	stz ,b -118
Ll278:
	saa 7
	add ,b -118
	sta ,b -112
	ldx ,b -118
	ldt ,b -122
	lbyt
	ldx ,b -112
	ldt Lp431
	sbyt
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	sat 11
	skp dx eql st
	jmp Ll278
Ll279:
Ll276:
Ll277:
	jpl i Lp443
Ll275:
Ll274:
	lda ,b -119
	sub ,b -117
	sta ,b -116
	saa 12
	sub ,b -116
	sta ,b -115
	jap Ll281
	stz ,b -115
Ll281:
Ll280:
	lda ,b -115
	skp lst sa
	jmp Ll283
	stz ,b -118
	aaa -1
	sta ,b -112
	copy sa dt
	lda ,b -118
	skp dt gre sa
	jmp Ll287
Ll286:
	saa 7
	add ,b -118
	sta ,b -111
	ldx ,b -118
	ldt ,b -122
	lbyt
	ldx ,b -111
	ldt Lp431
	sbyt
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -112
	skp dx eql st
	jmp Ll286
Ll287:
Ll284:
Ll285:
Ll283:
Ll282:
	stz ,b -118
	lda ,b -116
	aaa -1
	sta ,b -111
	copy sa dt
	lda ,b -118
	jmp Lk34
Lp428:	.word _5ENTR
Lp431:	.word Lv148
Lp432:	.word _5LEAV
Lp435:	.word Lv154
Lk34:
	skp dt gre sa
	jmp Ll291
Ll290:
	lda ,b -115
	add ,b -118
	sat 12
	skp da lst st
	jmp Ll293
	lda ,b -117
	add ,b -118
	sta ,b -110
	saa 7
	add ,b -115
	add ,b -118
	sta ,b -109
	ldx ,b -110
	ldt ,b -122
	lbyt
	ldx ,b -109
	ldt Lp431
	sbyt
Ll293:
Ll292:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -111
	skp dx eql st
	jmp Ll290
Ll291:
Ll288:
Ll289:
	jpl i Lp432
Lp443:	.word _5LEAV
	.globl _WINSAVE
_WINSAVE:
Lr121:			# WINSAVE
Ll295:
	copy ad1 sl dx
	jpl i Lp444
	.word 0
	lda i Lp445
	ldx i Lp446
	sta ,x i Lp447
	lda i Lp448
	sta ,x i Lp449
	lda i Lp450
	sta ,x i Lp451
	jpl i Lp452
Lp444:	.word _5ENTR
Lp445:	.word Lv131
Lp446:	.word Lv130
Lp447:	.word Lv121
Lp448:	.word Lv132
Lp449:	.word Lv122
Lp450:	.word Lv133
Lp451:	.word Lv123
Lp452:	.word _5LEAV
	.globl _WINUSE
_WINUSE:
Lr122:			# WINUSE
Ll296:
	copy ad1 sl dx
	jpl i Lp453
	.word 1
	lda ,b -122
	sta i Lp454
	ldx ,b -122
	lda ,x i Lp455
	sta i Lp456
	lda ,x i Lp457
	sta i Lp458
	lda ,x i Lp459
	sta i Lp460
	jpl i Lp461
Lp453:	.word _5ENTR
Lp454:	.word Lv130
Lp455:	.word Lv121
Lp456:	.word Lv131
Lp457:	.word Lv122
Lp458:	.word Lv132
Lp459:	.word Lv123
Lp460:	.word Lv133
Lp461:	.word _5LEAV
Lr123:			# WINNAME
Ll307:
	copy ad1 sl dx
	jpl i Lp462
	.word 7
	lda ,b -120
	sta ,b -118
	sat 16
	skp dt lst sa
	jmp Ll298
	saa 16
	sta ,b -118
Ll298:
Ll297:
	jap Ll300
	stz ,b -118
Ll300:
Ll299:
	lda ,b -118
	skp lst sa
	jmp Ll302
	saa 1
	sta ,b -119
	ldt ,b -118
	skp dt gre sa
	jmp Ll306
Ll305:
	lda ,b -121
	add ,b -119
	aaa -1
	sta ,b -117
	lda ,b -122
	sha 4
	add ,b -119
	aaa -1
	sta ,b -116
	ldx ,b -117
	ldt Lp467
	lbyt
	ldx ,b -116
	ldt Lp468
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll305
Ll306:
Ll303:
Ll304:
Ll302:
Ll301:
	lda ,b -118
	ldx ,b -122
	sta ,x i Lp469
	jpl i Lp470
Lp462:	.word _5ENTR
Lp467:	.word Lv46
Lp468:	.word Lv128
Lp469:	.word Lv129
Lp470:	.word _5LEAV
Lr124:			# BUILDTELLTO
Ll320:
	copy ad1 sl dx
	jpl i Lp471
	.word 6
	ldx ,b -122
	lda ,x i Lp472
	sta ,b -117
	lda i Lp473
	sax 0
	ldt Lp474
	sbyt
	lda i Lp475
	sax 1
	ldt Lp474
	sbyt
	saa 2
	sta ,b -118
	saa 1
	sta ,b -119
	ldt i Lp475
	skp dt gre sa
	jmp Ll311
Ll310:
	ldx ,b -119
	aax -1
	ldt Lp477
	lbyt
	ldx ,b -118
	ldt Lp474
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp475
	skp dx eql st
	jmp Ll310
Ll311:
Ll308:
Ll309:
	ldx ,b -118
	ldt Lp474
	saa 0
	sbyt
	lda ,b -117
	aaa 1
	add ,b -121
	aax 1
	ldt Lp474
	sbyt
	lda ,b -118
	aaa 2
	sta ,b -118
	saa 1
	sta ,b -119
	ldt ,b -117
	skp dt gre sa
	jmp Ll315
Ll314:
	lda ,b -122
	sha 4
	add ,b -119
	aaa -1
	copy sa dx
	ldt Lp479
	lbyt
	ldx ,b -118
	ldt Lp474
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -117
	skp dx eql st
	jmp Ll314
Ll315:
Ll312:
Ll313:
	sax 0
	ldt Lp480
	lbyt
	ldx ,b -118
	ldt Lp474
	sbyt
	copy ad1 sx da
	sta ,b -118
	saa 1
	sta ,b -119
	ldt ,b -121
	skp dt gre sa
	jmp Ll319
Ll318:
	ldx ,b -119
	aax -1
	ldt Lp482
	lbyt
	ldx ,b -118
	ldt Lp474
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -121
	skp dx eql st
	jmp Ll318
Ll319:
Ll316:
Ll317:
	lda ,b -118
	jpl i Lp483
Lp471:	.word _5ENTR
Lp472:	.word Lv129
Lp473:	.word _KDIRECT
Lp474:	.word Lv44
Lp475:	.word Lv65
Lp477:	.word Lv64
Lp479:	.word Lv128
Lp480:	.word Lv53
Lp482:	.word Lv50
Lp483:	.word _5LEAV
	.globl _CACHECL
_CACHECL:
Lr125:			# CACHECLEAR
Ll321:
	copy ad1 sl dx
	jpl i Lp484
	.word 0
	stz i Lp485
	stz i Lp486
	stz i Lp487
	jpl i Lp488
Lp484:	.word _5ENTR
Lp485:	.word Lv131
Lp486:	.word Lv132
Lp487:	.word Lv133
Lp488:	.word _5LEAV
Lr126:			# CACHEADD
Ll336:
	copy ad1 sl dx
	jpl i Lp489
	.word 4
	lda i Lp490
	sat 75
	skp da gre st
	jmp Ll323
	lda i Lp492
	sta ,b -122
	lda i Lp492
	aaa 1
	sta i Lp492
	skp da gre st
	jmp Ll325
	stz i Lp492
Ll325:
Ll324:
	jmp Ll322
Ll323:
	sta ,b -122
	lda i Lp490
	aaa 1
	sta i Lp490
Ll322:
	ldx i Lp495
	lda ,x i Lp496
	aaa 1
	sta ,x i Lp496
	copy sx da
	aaa -1
	mpy Lp497
	add ,b -122
	mpy Lp498
	sta ,b -120
	stz ,b -121
Ll328:
	lda ,b -120
	add ,b -121
	sta ,b -119
	ldx ,b -121
	ldt Lp499
	lbyt
	ldx ,b -119
	ldt Lp500
	sbyt
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	sat 76
	skp dx eql st
	jmp Ll328
Ll329:
Ll326:
Ll327:
	lda i Lp501
	skp lst sa
	jmp Ll331
	aaa 1
	sta i Lp501
	lda i Lp490
	aaa -17
	copy sa dt
	lda i Lp501
	skp dt lst sa
	jmp Ll333
	lda i Lp490
	aaa -17
	sta i Lp501
Ll333:
Ll332:
	jap Ll335
	stz i Lp501
Ll335:
Ll334:
Ll331:
Ll330:
	jpl i Lp505
Lp489:	.word _5ENTR
Lp490:	.word Lv131
Lp492:	.word Lv132
Lp495:	.word Lv130
Lp496:	.word Lv127
Lp497:	.word 75
Lp498:	.word 77
Lp499:	.word Lv148
Lp500:	.word Lv120
Lp501:	.word Lv133
Lp505:	.word _5LEAV
	.globl _SLOTAT
_SLOTAT:
Lr127:			# SLOTAT
Ll339:
	copy ad1 sl dx
	jpl i Lp506
	.word 3
	lda i Lp507
	add ,b -122
	sta ,b -120
	sat 75
	skp da gre st
	jmp Ll338
	rsub st da
	sta ,b -120
Ll338:
Ll337:
	lda i Lp509
	aaa -1
	mpy Lp510
	add ,b -120
	jpl i Lp511
Lp506:	.word _5ENTR
Lp507:	.word Lv132
Lp509:	.word Lv130
Lp510:	.word 75
Lp511:	.word _5LEAV
Lr128:			# PUSHROW
Ll350:
	copy ad1 sl dx
	jpl i Lp512
	.word 13
	jpl i Lp513
	jpl i Lp514
	lda ,b -122
	sat 1
	skp da eql st
	jmp Ll341
	lda i Lp516
	jaz Ll343
	ldx ,b -126
	stz ,x 6
	sax 3
	lda ,x i Lp518
	ldx ,b -126
	sta ,x 7
	jpl i Lp519
	jpl i Lp514
	sax 0
	ldt Lp520
	lbyt
	sax 2
	ldt Lp521
	sbyt
	saa 3
	ldx ,b -126
	sta ,x 6
	sax 2
	lda ,x i Lp518
	ldx ,b -126
	sta ,x 7
	jpl i Lp519
	jpl i Lp514
Ll343:
Ll342:
	ldf ,b -121
	ldx ,b -126
	stf ,x 6
	jpl i Lp522
	jpl i Lp514
Ll341:
Ll340:
	lda ,b -114
	skp lst sa
	jmp Ll345
	stz ,b -113
	aaa -1
	sta ,b -112
	copy sa dt
	lda ,b -113
	skp dt gre sa
	jmp Ll349
Ll348:
	lda ,b -115
	add ,b -113
	sta ,b -111
	saa 20
	add ,b -113
	sta ,b -110
	ldx ,b -111
	ldt ,b -118
	lbyt
	ldx ,b -110
	ldt Lp521
	sbyt
	ldx ,b -113
	copy ad1 sx da
	sta ,b -113
	ldt ,b -112
	skp dx eql st
	jmp Ll348
Ll349:
Ll346:
Ll347:
Ll345:
Ll344:
	jpl i Lp525
	jpl i Lp514
	jpl i Lp526
Lp512:	.word _5ENTR
Lp513:	.word Lr118
Lp514:	.word _5ERET
Lp516:	.word Lv29
Lp518:	.word Lv149
Lp519:	.word Lr116
Lp520:	.word Lv152
Lp521:	.word Lv148
Lp522:	.word Lr120
Lp525:	.word Lr126
Lp526:	.word _5LEAV
	.globl _ADDSAID
_ADDSAID:
Lr129:			# ADDSAID
Ll363:
	copy ad1 sl dx
	jpl i Lp527
	.word 12
	lda i Lp528
	jaz Ll352
	lda i Lp530
	sax 3
	sta ,x i Lp531
	lda i Lp532
	sax 2
	sta ,x i Lp531
	jmp Ll351
Ll352:
	saa 6
	swap cld sa dd
	ldt Lp531
	ldx ,b -126
	stf ,x 6
	jpl i Lp534
	jpl i Lp535
Ll351:
	stz ,b -115
	lda ,b -120
	sta ,b -112
	copy sa dt
	lda ,b -115
	skp dt gre sa
	jmp Ll356
Ll355:
	ldx ,b -115
	ldt ,b -122
	lbyt
	sax 0
	ldt Lp537
	sta ,b -111
	lbyt
	copy sa dt
	lda ,b -111
	skp da eql st
	jmp Ll358
	saa 1
	sta i Lp539
Ll358:
Ll357:
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -112
	skp dx eql st
	jmp Ll355
Ll356:
Ll353:
Ll354:
	lda ,b -117
	aaa 1
	sta ,b -116
	stz ,b -115
	saa 1
	sta ,b -113
Ll359:
	lda ,b -116
	sub ,b -115
	sta ,b -114
	sat 57
	skp dt lst sa
	jmp Ll362
	copy st da
	sta ,b -114
Ll362:
Ll361:
	lda ,b -113
	ldx ,b -126
	sta ,x 6
	ldf ,b -122
	stf ,x 7
	ldf ,b -119
	stf ,x 10
	lda ,b -115
	sta ,x 13
	lda ,b -114
	sta ,x 14
	jpl i Lp541
	jpl i Lp535
	stz ,b -113
	lda ,b -115
	add ,b -114
	sta ,b -115
	ldt ,b -116
	skp da lst st
	jmp Ll360
	jmp Ll359
Ll360:
	jpl i Lp543
Lp527:	.word _5ENTR
Lp528:	.word Lv28
Lp530:	.word Lv30
Lp531:	.word Lv149
Lp532:	.word Lv31
Lp534:	.word _MN113
Lp535:	.word _5ERET
Lp537:	.word Lv154
Lp539:	.word Lv150
Lp541:	.word Lr128
Lp543:	.word _5LEAV
Lr130:			# VISIBLEAT
Ll370:
	copy ad1 sl dx
	jpl i Lp544
	.word 3
	lda i Lp545
	jaz Ll365
	lda ,b -122
	ldt i Lp547
	skp da gre st
	jmp Ll367
	copy st da
	add i Lp549
	aaa -1
	copy sa dt
	lda ,b -122
	skp dt gre sa
	jmp Ll367
	lda ,b -121
	ldt i Lp550
	skp da gre st
	jmp Ll369
	copy st da
	add i Lp552
	aaa -1
	copy sa dt
	lda ,b -121
	skp dt gre sa
	jmp Ll369
	saa 0
	jpl i Lp553
Ll369:
Ll368:
Ll367:
Ll366:
Ll365:
Ll364:
	saa 1
	jpl i Lp553
Lp544:	.word _5ENTR
Lp545:	.word Lv115
Lp547:	.word Lv116
Lp549:	.word Lv118
Lp550:	.word Lv117
Lp552:	.word Lv119
Lp553:	.word _5LEAV
Lr131:			# ROWCOVERED
Ll375:
	copy ad1 sl dx
	jpl i Lp554
	.word 2
	lda i Lp555
	jaf Ll372
	saa 0
	jpl i Lp557
Ll372:
Ll371:
	lda ,b -122
	ldt i Lp558
	skp da gre st
	jmp Ll374
	copy st da
	add i Lp560
	aaa -1
	copy sa dt
	lda ,b -122
	skp dt gre sa
	jmp Ll374
	saa 1
	jpl i Lp557
Ll374:
Ll373:
	saa 0
	jpl i Lp557
Lp554:	.word _5ENTR
Lp555:	.word Lv115
Lp557:	.word _5LEAV
Lp558:	.word Lv116
Lp560:	.word Lv118
Lv160:			# PAINTBUF
	.space 39
Lr132:			# PAINTROW
Ll388:
	copy ad1 sl dx
	jpl i Lp561
	.word 8
	saa 3
	add ,b -122
	aaa -1
	sta ,b -119
	stz ,b -118
	stz ,b -120
	stz ,b -121
Ll378:
	lda ,b -119
	ldx ,b -126
	sta ,x 6
	saa 3
	add ,b -121
	sta ,x 7
	jpl i Lp562
	jpl i Lp563
	jaz Ll381
	lda ,b -118
	jaf Ll383
	saa 1
	sta ,b -118
	lda ,b -121
	sta ,b -120
Ll383:
Ll382:
	jmp Ll380
Ll381:
	lda ,b -118
	jaz Ll385
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	saa 3
	add ,b -120
	sta ,x 7
	lda ,b -121
	sub ,b -120
	sta ,x 8
	lda ,b -121
	aaa -1
	copy sa dd
	lda ,b -120
	ldt Lp568
	stf ,b -117
	ldf ,b -117
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp569
	stf ,x 12
	jpl i Lp570
	jpl i Lp563
	stz ,b -118
Ll385:
Ll384:
Ll380:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	sat 76
	skp dx eql st
	jmp Ll378
Ll379:
Ll376:
Ll377:
	lda ,b -118
	jaz Ll387
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	saa 3
	add ,b -120
	sta ,x 7
	saa 77
	sub ,b -120
	sta ,x 8
	saa 76
	copy sa dd
	lda ,b -120
	ldt Lp568
	stf ,b -117
	ldf ,b -117
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp572
	stf ,x 12
	jpl i Lp570
	jpl i Lp563
Ll387:
Ll386:
	jpl i Lp573
Lp561:	.word _5ENTR
Lp562:	.word Lr130
Lp563:	.word _5ERET
Lp568:	.word Lv160
Lp569:	.word Lt119
Lp570:	.word _BYTDIS
Lp572:	.word Lt120
Lp573:	.word _5LEAV
Lt119:
Lt120:
	.globl _WANTFOR
_WANTFOR:
Lr133:			# WANTFORROW
Ll395:
	copy ad1 sl dx
	jpl i Lp574
	.word 5
	lda i Lp575
	aaa -17
	sub i Lp576
	sta ,b -120
	jap Ll390
	stz ,b -120
Ll390:
Ll389:
	lda i Lp575
	sub ,b -120
	sta ,b -119
	sat 17
	skp dt lst sa
	jmp Ll392
	copy st da
	sta ,b -119
Ll392:
Ll391:
	copy sa dt
	lda ,b -122
	skp da gre st
	jmp Ll394
	saa -1
	jpl i Lp580
Ll394:
Ll393:
	ldx i Lp581
	lda ,x i Lp582
	sub i Lp575
	sta ,b -118
	add ,b -120
	add ,b -122
	jpl i Lp580
Lp574:	.word _5ENTR
Lp575:	.word Lv131
Lp576:	.word Lv133
Lp580:	.word _5LEAV
Lp581:	.word Lv130
Lp582:	.word Lv127
Lr134:			# PAINTCHAT
Ll420:
	copy ad1 sl dx
	jpl i Lp583
	.word 6
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 19
	sta ,x 8
	saa 80
	sta ,x 9
	jpl i Lp584
	jpl i Lp585
	lda i Lp586
	aaa -17
	sub i Lp587
	sta ,b -121
	jap Ll397
	stz ,b -121
Ll397:
Ll396:
	lda i Lp589
	ldt i Lp590
	skp da ueq st
	jmp Ll399
	stz ,b -122
Ll402:
	saa -2
	ldx ,b -122
	sta ,x i Lp592
	copy ad1 sx da
	sta ,b -122
	sat 16
	skp dx eql st
	jmp Ll402
Ll403:
Ll400:
Ll401:
	lda i Lp590
	sta i Lp589
Ll399:
Ll398:
	stz ,b -122
Ll406:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp593
	jpl i Lp585
	sta ,b -117
	copy sa dt
	ldx ,b -122
	lda ,x i Lp592
	skp da ueq st
	jmp Ll409
	copy st da
	jap Ll411
	stz ,b -119
Ll414:
	ldx ,b -119
	ldt Lp596
	lbyt
	ldt Lp597
	sbyt
	copy ad1 sx da
	sta ,b -119
	sat 76
	skp dx eql st
	jmp Ll414
Ll415:
Ll412:
Ll413:
	jmp Ll410
Ll411:
	lda ,b -121
	radd sx da
	ldx ,b -126
	sta ,x 6
	jpl i Lp599
	jpl i Lp585
	sta ,b -120
	mpy Lp600
	sta ,b -119
	stz ,b -120
Ll418:
	lda ,b -119
	add ,b -120
	copy sa dx
	ldt Lp601
	lbyt
	ldx ,b -120
	ldt Lp597
	sbyt
	copy ad1 sx da
	sta ,b -120
	sat 76
	skp dx eql st
	jmp Ll418
Ll419:
Ll416:
Ll417:
Ll410:
	saa 2
	add ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp602
	jpl i Lp585
	lda ,b -117
	ldx ,b -122
	sta ,x i Lp592
Ll409:
Ll408:
	copy ad1 sx da
	sta ,b -122
	sat 16
	skp dx eql st
	jmp Ll406
Ll407:
Ll404:
Ll405:
	jpl i Lp603
	jpl i Lp585
	jpl i Lp604
	jpl i Lp585
	sta ,b -118
	jpl i Lp605
Lp583:	.word _5ENTR
Lp584:	.word Lr113
Lp585:	.word _5ERET
Lp586:	.word Lv131
Lp587:	.word Lv133
Lp589:	.word Lv137
Lp590:	.word Lv130
Lp592:	.word Lv136
Lp593:	.word Lr133
Lp596:	.word Lv138
Lp597:	.word Lv160
Lp599:	.word Lr127
Lp600:	.word 77
Lp601:	.word Lv120
Lp602:	.word Lr132
Lp603:	.word Lr114
Lp604:	.word _VTWBUF
Lp605:	.word _5LEAV
Lr135:			# DRAWSTATUS
Ll471:
	copy ad1 sl dx
	jpl i Lp606
	.word 12
	saa 6
	swap cld sa dd
	ldt Lp607
	ldx ,b -126
	stf ,x 6
	jpl i Lp608
	jpl i Lp609
	stz ,b -119
	lda i Lp610
	skp lst sa
	jmp Ll422
	saa 1
	sta ,b -119
Ll422:
Ll421:
	stz ,b -118
	lda i Lp612
	jaz Ll424
	saa 1
	sta ,b -118
Ll424:
Ll423:
	saa 1
	sta ,b -117
	sax 2
	lda ,x i Lp607
	ldt i Lp614
	skp da ueq st
	jmp Ll426
	stz ,b -117
Ll426:
Ll425:
	sax 3
	lda ,x i Lp607
	ldt i Lp616
	skp da ueq st
	jmp Ll428
	stz ,b -117
Ll428:
Ll427:
	lda i Lp618
	.word 0154760
	copy sd dt
	copy sa dl
	ldd i Lp619
	skp da eql sl
	jmp Ll472
	skp dd ueq st
	jmp Ll430
Ll472:
	stz ,b -117
Ll430:
Ll429:
	lda ,b -119
	ldt i Lp621
	skp da ueq st
	jmp Ll432
	stz ,b -117
Ll432:
Ll431:
	lda ,b -118
	ldt i Lp623
	skp da ueq st
	jmp Ll434
	stz ,b -117
Ll434:
Ll433:
	lda i Lp625
	ldt i Lp626
	skp da ueq st
	jmp Ll436
	stz ,b -117
Ll436:
Ll435:
	lda i Lp628
	ldt i Lp629
	skp da ueq st
	jmp Ll438
	stz ,b -117
Ll438:
Ll437:
	lda ,b -117
	jaz Ll440
	lda i Lp625
	skp lst sa
	jmp Ll442
	saa 1
	sta ,b -120
	ldt i Lp625
	skp dt gre sa
	jmp Ll446
Ll445:
	lda ,b -120
	sat 20
	skp dt gre sa
	jmp Ll448
	copy sa dx
	aax -1
	stx ,b -115
	ldx ,b -120
	aax -1
	stx ,b -114
	ldx ,b -115
	ldt Lp635
	lbyt
	ldx ,b -114
	ldt Lp636
	sta ,b -115
	lbyt
	copy sa dt
	lda ,b -115
	skp da ueq st
	jmp Ll450
	stz ,b -117
Ll450:
Ll449:
Ll448:
Ll447:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp625
	skp dx eql st
	jmp Ll445
Ll446:
Ll443:
Ll444:
Ll442:
Ll441:
Ll440:
Ll439:
	lda ,b -117
	jaz Ll452
	jpl i Lp639
Ll452:
Ll451:
	sax 2
	lda ,x i Lp607
	sta i Lp614
	sax 3
	lda ,x i Lp607
	sta i Lp616
	ldd i Lp619
	copy sd da
	sta i Lp618
	lda ,b -119
	sta i Lp621
	lda ,b -118
	sta i Lp623
	lda i Lp625
	sta i Lp626
	lda i Lp628
	jmp Lk50
Lp606:	.word _5ENTR
Lp607:	.word Lv149
Lp608:	.word _MN113
Lp609:	.word _5ERET
Lp610:	.word Lv133
Lp612:	.word Lv150
Lp614:	.word Lv139
Lp616:	.word Lv140
Lp618:	.word Lv141
Lp619:	.word Lv158
Lp621:	.word Lv142
Lp623:	.word Lv143
Lp625:	.word Lv55
Lp626:	.word Lv144
Lp628:	.word Lv57
Lp629:	.word Lv145
Lp635:	.word Lv54
Lp636:	.word Lv146
Lp639:	.word _5LEAV
Lk50:
	sta i Lp629
	lda i Lp625
	skp lst sa
	jmp Ll454
	saa 1
	sta ,b -120
	ldt i Lp625
	skp dt gre sa
	jmp Ll458
Ll457:
	lda ,b -120
	sat 20
	skp dt gre sa
	jmp Ll460
	copy sa dx
	aax -1
	stx ,b -115
	ldx ,b -120
	aax -1
	stx ,b -114
	ldx ,b -115
	ldt Lp635
	lbyt
	ldx ,b -114
	ldt Lp636
	sbyt
Ll460:
Ll459:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp625
	skp dx eql st
	jmp Ll457
Ll458:
Ll455:
Ll456:
Ll454:
Ll453:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 3
	sta ,x 8
	saa 80
	sta ,x 9
	jpl i Lp643
	jpl i Lp609
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 2
	sta ,x 8
	saa 79
	sta ,x 9
	jpl i Lp645
	jpl i Lp609
	sta ,b -122
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	lda i Lp625
	sta ,x 8
	lda i Lp625
	aaa -1
	swap cld sa dd
	ldt Lp635
	stf ,b -113
	ldf ,b -113
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp646
	stf ,x 12
	jpl i Lp647
	jpl i Lp609
	saa 3
	add i Lp625
	sta ,b -121
	lda i Lp612
	jaz Ll462
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	stz ,x 8
	saa 5
	swap cld sa dd
	ldt Lp649
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp650
	stf ,x 12
	jpl i Lp647
	jpl i Lp609
	lda ,b -121
	aaa 6
	sta ,b -121
Ll462:
Ll461:
	lda i Lp628
	skp lst sa
	jmp Ll464
	saa 24
	sub ,b -121
	aaa -1
	sta ,b -116
	ldt i Lp628
	skp dt lst sa
	jmp Ll466
	copy st da
	sta ,b -116
Ll466:
Ll465:
	skp lst sa
	jmp Ll468
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	stz ,x 8
	saa 1
	swap cld sa dd
	ldt Lp654
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp655
	stf ,x 12
	jmp Lk51
Lp643:	.word Lr113
Lp645:	.word _VTCREC
Lp646:	.word Lt121
Lp647:	.word _BYTDIS
Lp649:	.word Lt122
Lp650:	.word Lt123
Lp654:	.word Lt124
Lp655:	.word Lt125
Lk51:
	jpl i Lp647
	jpl i Lp657
	saa 2
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	aaa 2
	sta ,x 7
	lda ,b -116
	sta ,x 8
	lda ,b -116
	aaa -1
	swap cld sa dd
	ldt Lp658
	stf ,b -113
	ldf ,b -113
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp659
	stf ,x 12
	jpl i Lp647
	jpl i Lp657
Ll468:
Ll467:
Ll464:
Ll463:
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 26
	sta ,x 7
	saa 4
	sta ,x 8
	ldd i Lp660
	std ,x 9
	saa -1
	swap cld sa dd
	ldt Lp661
	stf ,x 11
	jpl i Lp662
	jpl i Lp657
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 31
	sta ,x 7
	stz ,x 8
	saa 3
	swap cld sa dd
	ldt Lp663
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp664
	stf ,x 12
	jpl i Lp647
	jpl i Lp657
	jpl i Lp665
	jpl i Lp657
	ldx ,b -126
	stz ,x 6
	sax 4
	lda ,x i Lp666
	ldx ,b -126
	sta ,x 7
	jpl i Lp667
	jpl i Lp673
	sax 0
	ldt Lp668
	lbyt
	sax 2
	ldt Lp669
	sbyt
	saa 3
	ldx ,b -126
	sta ,x 6
	sax 5
	lda ,x i Lp666
	ldx ,b -126
	sta ,x 7
	jpl i Lp667
	jpl i Lp673
	sax 0
	ldt Lp668
	lbyt
	sax 5
	ldt Lp669
	sbyt
	saa 6
	ldx ,b -126
	sta ,x 6
	sax 3
	lda ,x i Lp666
	ldx ,b -126
	sta ,x 7
	jpl i Lp667
	jpl i Lp673
	sax 0
	ldt Lp670
	lbyt
	sax 8
	ldt Lp669
	sbyt
	saa 9
	ldx ,b -126
	sta ,x 6
	sax 2
	lda ,x i Lp666
	ldx ,b -126
	sta ,x 7
	jpl i Lp667
	jpl i Lp673
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 64
	sta ,x 7
	saa 11
	sta ,x 8
	saa 10
	swap cld sa dd
	ldt Lp669
	stf ,b -113
	ldf ,b -113
	stf ,x 9
	saa -1
	swap cld sa dd
	jmp Lk52
Lp657:	.word _5ERET
Lp658:	.word Lv56
Lp659:	.word Lt126
Lp660:	.word Lv158
Lp661:	.word Lt127
Lp662:	.word _INTDIS
Lp663:	.word Lt128
Lp664:	.word Lt129
Lp665:	.word Lr118
Lp666:	.word Lv149
Lp667:	.word Lr116
Lp668:	.word Lv52
Lp669:	.word Lv148
Lp670:	.word Lv152
Lk52:
	ldt Lp671
	stf ,x 12
	jpl i Lp672
	jpl i Lp657
	lda i Lp674
	skp lst sa
	jmp Ll470
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 37
	sta ,x 7
	stz ,x 8
	saa 22
	swap cld sa dd
	ldt Lp676
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp677
	stf ,x 12
	jpl i Lp672
	jpl i Lp657
	jmp Ll469
Ll470:
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 37
	sta ,x 7
	stz ,x 8
	saa 22
	swap cld sa dd
	ldt Lp679
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp680
	stf ,x 12
	jpl i Lp672
	jpl i Lp657
Ll469:
	jpl i Lp681
	jpl i Lp657
	jpl i Lp682
Lp671:	.word Lt130
Lp672:	.word _BYTDIS
Lp673:	.word _5ERET
Lp674:	.word Lv133
Lp676:	.word Lt131
Lp677:	.word Lt132
Lp679:	.word Lt133
Lp680:	.word Lt134
Lp681:	.word Lr114
Lp682:	.word _5LEAV
Lt121:
Lt122:
	.word 0x4074
	.word 0x7275
	.word 0x6e6b
Lt123:
Lt124:
	.word 0x2023
Lt125:
Lt126:
Lt127:
Lt128:
	.word 0x6865
	.word 0x7265
Lt129:
Lt130:
Lt131:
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
Lt132:
Lt133:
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
Lt134:
Lr136:			# DRAWINPUT
Ll477:
	copy ad1 sl dx
	jpl i Lp683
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
	jpl i Lp684
	jpl i Lp685
	lda i Lp686
	jaz Ll474
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 2
	sta ,x 8
	saa 79
	sta ,x 9
	jpl i Lp688
	jpl i Lp685
	sta ,b -122
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	stz ,x 8
	saa 0
	swap cld sa dd
	ldt Lp689
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp690
	stf ,x 12
	jpl i Lp691
	jpl i Lp685
	lda i Lp692
	skp lst sa
	jmp Ll476
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 4
	sta ,x 7
	lda i Lp692
	sta ,x 8
	lda i Lp692
	aaa -1
	swap cld sa dd
	ldt Lp694
	stf ,b -121
	ldf ,b -121
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp695
	stf ,x 12
	jpl i Lp691
	jpl i Lp685
Ll476:
Ll475:
	stz i Lp686
Ll474:
Ll473:
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 4
	add i Lp692
	sta ,x 7
	jpl i Lp696
	jpl i Lp685
	sta ,b -122
	jpl i Lp697
	jpl i Lp685
	jpl i Lp698
Lp683:	.word _5ENTR
Lp684:	.word Lr113
Lp685:	.word _5ERET
Lp686:	.word Lv147
Lp688:	.word _VTCREC
Lp689:	.word Lt135
Lp690:	.word Lt136
Lp691:	.word _BYTDIS
Lp692:	.word Lv103
Lp694:	.word Lv50
Lp695:	.word Lt137
Lp696:	.word _VTPCUR
Lp697:	.word Lr114
Lp698:	.word _5LEAV
Lt135:
	.word 0x3e00
Lt136:
Lt137:
Lr137:			# DRAWBAR
Ll508:
	copy ad1 sl dx
	jpl i Lp699
	.word 8
	saa 21
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 4
	sta ,x 8
	saa 80
	sta ,x 9
	jpl i Lp700
	jpl i Lp701
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 3
	sta ,x 8
	saa 79
	sta ,x 9
	jpl i Lp702
	jpl i Lp701
	sta ,b -119
	jpl i Lp703
	jpl i Lp701
	stz ,b -122
	saa 1
	sta ,b -121
Ll480:
	ldx ,b -121
	lda ,x i Lp704
	skp da ueq
	jmp i Lp705
	lda ,b -122
	sat 53
	skp da lst st
	jmp i Lp706
	copy sx da
	ldt i Lp707
	skp da eql st
	jmp Ll487
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 0
	swap cld sa dd
	ldt Lp709
	stf ,x 8
	jpl i Lp710
	jpl i Lp701
	add ,b -122
	sta ,b -122
	jmp Ll486
Ll487:
	lda ,b -122
	skp lst sa
	jmp Ll489
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 0
	swap cld sa dd
	ldt Lp713
	stf ,x 8
	jpl i Lp710
	jpl i Lp701
	add ,b -122
	sta ,b -122
Ll489:
Ll488:
Ll486:
	ldx ,b -121
	ldt Lp714
	lbyt
	ldx ,b -122
	ldt Lp715
	sbyt
	copy ad1 sx da
	sta ,b -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 0
	swap cld sa dd
	ldt Lp716
	stf ,x 8
	jpl i Lp710
	jpl i Lp701
	add ,b -122
	sta ,b -122
	lda ,b -121
	sat 1
	skp da eql st
	jmp Ll491
	lda i Lp718
	jaz Ll493
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda i Lp720
	sta ,x 7
	lda i Lp720
	aaa -1
	swap cld sa dd
	ldt Lp721
	stf ,b -118
	ldf ,b -118
	stf ,x 8
	jpl i Lp710
	jpl i Lp701
	add ,b -122
	sta ,b -122
	jmp Ll492
Ll493:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	saa 11
	sta ,x 7
	saa 10
	swap cld sa dd
	ldt Lp723
	stf ,x 8
	jmp Lk55
Lp699:	.word _5ENTR
Lp700:	.word Lr113
Lp701:	.word _5ERET
Lp702:	.word _VTCREC
Lp703:	.word Lr118
Lp704:	.word Lv125
Lp705:	.word Ll483
Lp706:	.word Ll485
Lp707:	.word Lv130
Lp709:	.word Lt138
Lp710:	.word Lr119
Lp713:	.word Lt139
Lp714:	.word Lv151
Lp715:	.word Lv148
Lp716:	.word Lt140
Lp718:	.word Lv108
Lp720:	.word Lv55
Lp721:	.word Lv54
Lp723:	.word Lt141
Lk55:
	jpl i Lp710
	jpl i Lp701
	add ,b -122
	sta ,b -122
Ll492:
	jmp Ll490
Ll491:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 0
	swap cld sa dd
	ldt Lp727
	stf ,x 8
	jpl i Lp710
	jpl i Lp701
	add ,b -122
	sta ,b -122
	ldx ,b -121
	lda ,x i Lp728
	skp lst sa
	jmp Ll495
	saa 1
	sta ,b -120
	lda ,x i Lp728
	sta ,b -115
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll499
Ll498:
	lda ,b -121
	sha 4
	add ,b -120
	aaa -1
	copy sa dx
	ldt Lp731
	lbyt
	ldx ,b -122
	ldt Lp715
	sbyt
	copy ad1 sx da
	sta ,b -122
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -115
	skp dx eql st
	jmp Ll498
Ll499:
Ll496:
Ll497:
Ll495:
Ll494:
Ll490:
	ldx ,b -121
	lda ,x i Lp732
	jaz Ll501
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 0
	swap cld sa dd
	ldt Lp734
	stf ,x 8
	jpl i Lp710
	jpl i Lp701
	add ,b -122
	sta ,b -122
Ll501:
Ll500:
	ldx ,b -121
	lda ,x i Lp735
	skp lst sa
	jmp Ll503
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 0
	swap cld sa dd
	ldt Lp737
	stf ,x 8
	jpl i Lp710
	jpl i Lp701
	add ,b -122
	sta ,b -122
	ldx ,b -126
	sta ,x 6
	ldx ,b -121
	lda ,x i Lp735
	ldx ,b -126
	sta ,x 7
	jpl i Lp738
	jpl i Lp701
	add ,b -122
	sta ,b -122
Ll503:
Ll502:
	lda ,b -121
	ldt i Lp707
	skp da eql st
	jmp Ll505
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 0
	swap cld sa dd
	ldt Lp740
	stf ,x 8
	jpl i Lp710
	jpl i Lp701
	add ,b -122
	sta ,b -122
Ll505:
Ll504:
Ll485:
Ll484:
Ll483:
Ll482:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	sat 4
	skp dx eql st
	jmp i Lp741
Ll481:
Ll478:
Ll479:
	lda ,b -122
	skp lst sa
	jmp Ll507
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	lda ,b -122
	jmp Lk56
Lp727:	.word Lt142
Lp728:	.word Lv129
Lp731:	.word Lv128
Lp732:	.word Lv126
Lp734:	.word Lt143
Lp735:	.word Lv124
Lp737:	.word Lt144
Lp738:	.word Lr117
Lp740:	.word Lt145
Lp741:	.word Ll480
Lk56:
	sta ,x 8
	lda ,b -122
	aaa -1
	swap cld sa dd
	ldt Lp743
	stf ,b -118
	ldf ,b -118
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp744
	stf ,x 12
	jpl i Lp745
	jpl i Lp746
Ll507:
Ll506:
	jpl i Lp747
	jpl i Lp746
	jpl i Lp748
Lp743:	.word Lv148
Lp744:	.word Lt146
Lp745:	.word _BYTDIS
Lp746:	.word _5ERET
Lp747:	.word Lr114
Lp748:	.word _5LEAV
Lt138:
	.word 0x5b00
Lt139:
	.word 0x2000
Lt140:
	.word 0x2000
Lt141:
	.word 0x6e6f
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x7965
	.word 0x7400
Lt142:
	.word 0x3d00
Lt143:
	.word 0x2a00
Lt144:
	.word 0x2000
Lt145:
	.word 0x5d00
Lt146:
	.globl _DRAWALL
_DRAWALL:
Lr138:			# DRAWALL
Ll513:
	copy ad1 sl dx
	jpl i Lp749
	.word 5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 24
	sta ,x 8
	saa 80
	sta ,x 9
	jpl i Lp750
	jpl i Lp751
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
	ldt Lp752
	stf ,x 10
	jpl i Lp753
	jpl i Lp751
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 1
	sta ,x 8
	saa 78
	sta ,x 9
	jpl i Lp754
	jpl i Lp751
	saa 21
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 1
	sta ,x 8
	saa 78
	sta ,x 9
	jpl i Lp754
	jpl i Lp771
	jpl i Lp755
	jpl i Lp771
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 4
	sta ,x 7
	stz ,x 8
	saa 11
	swap cld sa dd
	ldt Lp756
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp757
	stf ,x 12
	jpl i Lp770
	jpl i Lp771
	jpl i Lp759
	jpl i Lp771
	stz ,b -122
	ldx ,b -126
	stz ,x 6
	saa 12
	sta ,x 7
	lda i Lp760
	aaa -1
	swap cld sa dd
	ldt Lp761
	stf ,b -120
	ldf ,b -120
	stf ,x 8
	jpl i Lp762
	jpl i Lp771
	add ,b -122
	sta ,b -122
	lda i Lp763
	skp lst sa
	jmp Ll510
	sax 0
	ldt Lp765
	lbyt
	ldx ,b -122
	ldt Lp766
	sbyt
	copy ad1 sx da
	sta ,b -122
	ldx ,b -126
	sta ,x 6
	saa 16
	sta ,x 7
	lda i Lp763
	aaa -1
	swap cld sa dd
	ldt Lp767
	stf ,b -120
	ldf ,b -120
	stf ,x 8
	jpl i Lp762
	jpl i Lp771
	add ,b -122
	sta ,b -122
Ll510:
Ll509:
	saa 78
	sub ,b -122
	sta ,b -121
	sat 20
	skp da lst st
	jmp Ll512
	saa 20
	sta ,b -121
Ll512:
Ll511:
	saa 1
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	jmp Lk58
Lp749:	.word _5ENTR
Lp750:	.word Lr113
Lp751:	.word _5ERET
Lp752:	.word Lt147
Lp753:	.word _FRAME
Lp754:	.word _FULLBAR
Lp755:	.word Lr114
Lp756:	.word Lt148
Lp757:	.word Lt149
Lp758:	.word _BYTDIS
Lp759:	.word Lr118
Lp760:	.word Lv65
Lp761:	.word Lv64
Lp762:	.word Lr119
Lp763:	.word Lv110
Lp765:	.word Lv154
Lp766:	.word Lv148
Lp767:	.word Lv109
Lk58:
	sta ,x 7
	lda ,b -122
	sta ,x 8
	lda ,b -122
	aaa -1
	swap cld sa dd
	ldt Lp766
	stf ,b -120
	ldf ,b -120
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp769
	stf ,x 12
	jpl i Lp758
	jpl i Lp751
	stz i Lp772
	saa 1
	sta i Lp773
	stz i Lp774
	saa -1
	sta i Lp775
	jpl i Lp776
	jpl i Lp751
	jpl i Lp777
	jpl i Lp751
	jpl i Lp778
	jpl i Lp751
	jpl i Lp779
	jpl i Lp751
	jpl i Lp780
Lp769:	.word Lt150
Lp770:	.word _BYTDIS
Lp771:	.word _5ERET
Lp772:	.word Lv137
Lp773:	.word Lv147
Lp774:	.word Lv115
Lp775:	.word Lv139
Lp776:	.word Lr135
Lp777:	.word Lr134
Lp778:	.word Lr137
Lp779:	.word Lr136
Lp780:	.word _5LEAV
Lt147:
	.word 0x5350
	.word 0x4143
	.word 0x452d
	.word 0x4649
	.word 0x4c4c
Lt148:
	.word 0x204e
	.word 0x4443
	.word 0x4841
	.word 0x5420
	.word 0x322e
	.word 0x3120
Lt149:
Lt150:
	.globl _WINFOR
_WINFOR:
Lr139:			# WINFOR
Ll540:
	copy ad1 sl dx
	jpl i Lp781
	.word 9
	lda ,b -121
	sta ,b -116
	sat 16
	skp dt lst sa
	jmp Ll515
	saa 16
	sta ,b -116
Ll515:
Ll514:
	sat 1
	skp da lst st
	jmp Ll517
	saa 0
	jpl i Lp784
Ll517:
Ll516:
	saa 2
	sta ,b -119
Ll520:
	ldx ,b -119
	lda ,x i Lp785
	jaz Ll523
	lda ,x i Lp787
	ldt ,b -116
	skp da eql st
	jmp Ll525
	saa 1
	sta ,b -117
	saa 1
	sta ,b -118
	skp dt gre sa
	jmp Ll529
Ll528:
	lda ,b -119
	sha 4
	add ,b -118
	aaa -1
	sta ,b -115
	lda ,b -122
	add ,b -118
	aaa -1
	sta ,b -114
	ldx ,b -115
	ldt Lp790
	lbyt
	ldx ,b -114
	ldt Lp791
	sta ,b -115
	lbyt
	copy sa dt
	lda ,b -115
	skp da ueq st
	jmp Ll531
	stz ,b -117
Ll531:
Ll530:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -116
	skp dx eql st
	jmp Ll528
Ll529:
Ll526:
Ll527:
	lda ,b -117
	jaz Ll533
	lda ,b -119
	jpl i Lp784
Ll533:
Ll532:
Ll525:
Ll524:
Ll523:
Ll522:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	sat 4
	skp dx eql st
	jmp Ll520
Ll521:
Ll518:
Ll519:
	saa 2
	sta ,b -119
Ll536:
	ldx ,b -119
	lda ,x i Lp785
	jaf Ll539
	saa 1
	sta ,x i Lp785
	stz ,x i Lp795
	stz ,x i Lp796
	stz ,x i Lp797
	stz ,x i Lp798
	stz ,x i Lp799
	copy sx da
	ldx ,b -126
	sta ,x 6
	lda ,b -122
	sta ,x 7
	lda ,b -116
	sta ,x 8
	jpl i Lp800
	jpl i Lp801
	lda ,b -119
	jpl i Lp784
Ll539:
Ll538:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	sat 4
	skp dx eql st
	jmp Ll536
Ll537:
Ll534:
Ll535:
	saa 0
	jpl i Lp784
Lp781:	.word _5ENTR
Lp784:	.word _5LEAV
Lp785:	.word Lv125
Lp787:	.word Lv129
Lp790:	.word Lv128
Lp791:	.word Lv46
Lp795:	.word Lv121
Lp796:	.word Lv122
Lp797:	.word Lv123
Lp798:	.word Lv124
Lp799:	.word Lv126
Lp800:	.word Lr123
Lp801:	.word _5ERET
Lr140:			# WINGO
Ll551:
	copy ad1 sl dx
	jpl i Lp802
	.word 1
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll542
	jpl i Lp804
Ll542:
Ll541:
	sat 4
	skp dt lst sa
	jmp Ll544
	jpl i Lp804
Ll544:
Ll543:
	copy sa dx
	lda ,x i Lp806
	jaf Ll546
	jpl i Lp804
Ll546:
Ll545:
	copy sx da
	ldt i Lp808
	skp da eql st
	jmp Ll548
	jpl i Lp804
Ll548:
Ll547:
	jpl i Lp810
	jpl i Lp811
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp812
	jpl i Lp811
	ldx ,b -122
	stz ,x i Lp813
	stz ,x i Lp814
	lda i Lp815
	jaz Ll550
	jpl i Lp817
	jpl i Lp811
	jpl i Lp818
	jpl i Lp811
	jpl i Lp819
	jpl i Lp811
	jpl i Lp820
	jpl i Lp811
	jpl i Lp821
	jpl i Lp811
Ll550:
Ll549:
	jpl i Lp804
Lp802:	.word _5ENTR
Lp804:	.word _5LEAV
Lp806:	.word Lv125
Lp808:	.word Lv130
Lp810:	.word Lr121
Lp811:	.word _5ERET
Lp812:	.word Lr122
Lp813:	.word Lv124
Lp814:	.word Lv126
Lp815:	.word Lv159
Lp817:	.word Lr134
Lp818:	.word Lr135
Lp819:	.word Lr137
Lp820:	.word Lr136
Lp821:	.word Lr115
Lr141:			# WINNEXT
Ll560:
	copy ad1 sl dx
	jpl i Lp822
	.word 2
	saa 1
	sta ,b -122
Ll554:
	lda i Lp823
	add ,b -122
	sta ,b -121
Ll556:
	lda ,b -121
	sat 4
	skp dt lst sa
	jmp Ll557
	rsub st da
	sta ,b -121
	jmp Ll556
Ll557:
	copy sa dx
	lda ,x i Lp825
	jaz Ll559
	copy sx da
	ldx ,b -126
	sta ,x 6
	jpl i Lp827
	jpl i Lp828
	jpl i Lp829
Ll559:
Ll558:
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	sat 4
	skp dx eql st
	jmp Ll554
Ll555:
Ll552:
Ll553:
	jpl i Lp829
Lp822:	.word _5ENTR
Lp823:	.word Lv130
Lp825:	.word Lv125
Lp827:	.word Lr140
Lp828:	.word _5ERET
Lp829:	.word _5LEAV
Lr142:			# PAGEUP
Ll565:
	copy ad1 sl dx
	jpl i Lp830
	.word 1
	lda i Lp831
	aaa -17
	sta ,b -122
	jap Ll562
	stz ,b -122
Ll562:
Ll561:
	lda i Lp833
	aaa 17
	sta i Lp833
	ldt ,b -122
	skp dt lst sa
	jmp Ll564
	copy st da
	sta i Lp833
Ll564:
Ll563:
	jpl i Lp835
	jpl i Lp836
	jpl i Lp837
	jpl i Lp836
	jpl i Lp838
	jpl i Lp836
	jpl i Lp839
	jpl i Lp836
	jpl i Lp840
Lp830:	.word _5ENTR
Lp831:	.word Lv131
Lp833:	.word Lv133
Lp835:	.word Lr134
Lp836:	.word _5ERET
Lp837:	.word Lr135
Lp838:	.word Lr136
Lp839:	.word Lr115
Lp840:	.word _5LEAV
Lr143:			# PAGEDOWN
Ll568:
	copy ad1 sl dx
	jpl i Lp841
	.word 0
	lda i Lp842
	aaa -17
	sta i Lp842
	jap Ll567
	stz i Lp842
Ll567:
Ll566:
	jpl i Lp844
	jpl i Lp845
	jpl i Lp846
	jpl i Lp845
	jpl i Lp847
	jpl i Lp845
	jpl i Lp848
	jpl i Lp845
	jpl i Lp849
Lp841:	.word _5ENTR
Lp842:	.word Lv133
Lp844:	.word Lr134
Lp845:	.word _5ERET
Lp846:	.word Lr135
Lp847:	.word Lr136
Lp848:	.word Lr115
Lp849:	.word _5LEAV
Lr144:			# TYPEDIS
Ll583:
	copy ad1 sl dx
	jpl i Lp850
	.word 9
	lda ,b -120
	aaa 1
	sta ,b -118
	ldt i Lp851
	skp da ueq st
	jmp Ll570
	saa 0
	jpl i Lp853
Ll570:
Ll569:
	lda ,b -118
	jaf Ll572
	saa 0
	jpl i Lp853
Ll572:
Ll571:
	stz ,b -117
	lda ,b -118
	aaa -1
	sta ,b -114
	copy sa dt
	lda ,b -117
	skp dt gre sa
	jmp Ll576
Ll575:
	ldx ,b -117
	ldt Lp856
	lbyt
	sta ,b -116
	ldt ,b -122
	lbyt
	sta ,b -115
	lda ,b -116
	sat 97
	skp da gre st
	jmp Ll578
	sat 122
	skp dt gre sa
	jmp Ll578
	aaa -32
	sta ,b -116
Ll578:
Ll577:
	lda ,b -115
	sat 97
	skp da gre st
	jmp Ll580
	sat 122
	skp dt gre sa
	jmp Ll580
	aaa -32
	sta ,b -115
Ll580:
Ll579:
	copy sa dt
	lda ,b -116
	skp da ueq st
	jmp Ll582
	saa 0
	jpl i Lp853
Ll582:
Ll581:
	copy ad1 sx da
	sta ,b -117
	ldt ,b -114
	skp dx eql st
	jmp Ll575
Ll576:
Ll573:
Ll574:
	saa 1
	jpl i Lp853
Lp850:	.word _5ENTR
Lp851:	.word Lv103
Lp853:	.word _5LEAV
Lp856:	.word Lv50
Lr145:			# POLLKEY
Ll586:
	copy ad1 sl dx
	jpl i Lp860
	.word 8
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp861
	jpl i Lp862
	sta ,b -121
	skp gre sa
	jmp Ll585
	saa 0
	jpl i Lp864
Ll585:
Ll584:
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
	jpl i Lp865
	jpl i Lp862
	sta ,b -115
	ldx ,b -126
	lda ,x 8
	sta ,b -120
	lda ,b -115
	sta ,b -119
	lda ,b -120
	jpl i Lp864
Lp860:	.word _5ENTR
Lp861:	.word _MON66
Lp862:	.word _5ERET
Lp864:	.word _5LEAV
Lp865:	.word _VTINBT
Lv161:			# UIBUF
	.space 128
Lv162:			# UILEN
	.word 0x0000
Lv163:			# WHOBUF
	.space 16
Lv164:			# WHOLEN
	.word 0x0000
	.globl _UICLEAR
_UICLEAR:
Lr146:			# UICLEAR
Ll587:
	copy ad1 sl dx
	jpl i Lp866
	.word 0
	stz i Lp867
	jpl i Lp868
Lp866:	.word _5ENTR
Lp867:	.word Lv162
Lp868:	.word _5LEAV
	.globl _UIWORD
_UIWORD:
Lr147:			# UIWORD
Ll594:
	copy ad1 sl dx
	jpl i Lp869
	.word 5
	lda ,b -120
	aaa 1
	sta ,b -118
	saa 1
	sta ,b -119
	ldt ,b -118
	skp dt gre sa
	jmp Ll591
Ll590:
	lda i Lp871
	ldt Lp872
	skp da lst st
	jmp Ll593
	ldx ,b -119
	aax -1
	ldt ,b -122
	lbyt
	ldx i Lp871
	ldt Lp874
	sbyt
	copy ad1 sx da
	sta i Lp871
Ll593:
Ll592:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll590
Ll591:
Ll588:
Ll589:
	jpl i Lp875
Lp869:	.word _5ENTR
Lp871:	.word Lv162
Lp872:	.word 250
Lp874:	.word Lv161
Lp875:	.word _5LEAV
	.globl _UIFROM
_UIFROM:
Lr148:			# UIFROM
Ll603:
	copy ad1 sl dx
	jpl i Lp876
	.word 3
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll596
	jpl i Lp878
Ll596:
Ll595:
	saa 1
	sta ,b -120
	ldt ,b -121
	skp dt gre sa
	jmp Ll600
Ll599:
	lda i Lp880
	ldt Lp881
	skp da lst st
	jmp Ll602
	lda ,b -122
	add ,b -120
	aaa -1
	copy sa dx
	ldt Lp883
	lbyt
	ldx i Lp880
	ldt Lp884
	sbyt
	copy ad1 sx da
	sta i Lp880
Ll602:
Ll601:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -121
	skp dx eql st
	jmp Ll599
Ll600:
Ll597:
Ll598:
	jpl i Lp878
Lp876:	.word _5ENTR
Lp878:	.word _5LEAV
Lp880:	.word Lv162
Lp881:	.word 250
Lp883:	.word Lv46
Lp884:	.word Lv161
	.globl _UIWHO2
_UIWHO2:
Lr149:			# UIWHO2
Ll612:
	copy ad1 sl dx
	jpl i Lp885
	.word 5
	lda ,b -119
	sat 1
	skp da lst st
	jmp Ll605
	jpl i Lp887
Ll605:
Ll604:
	saa 1
	sta ,b -118
	ldt ,b -119
	skp dt gre sa
	jmp Ll609
Ll608:
	lda i Lp889
	ldt Lp890
	skp da lst st
	jmp Ll611
	ldx ,b -118
	aax -1
	ldt ,b -122
	lbyt
	ldx i Lp889
	ldt Lp892
	sbyt
	copy ad1 sx da
	sta i Lp889
Ll611:
Ll610:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -119
	skp dx eql st
	jmp Ll608
Ll609:
Ll606:
Ll607:
	jpl i Lp887
Lp885:	.word _5ENTR
Lp887:	.word _5LEAV
Lp889:	.word Lv162
Lp890:	.word 250
Lp892:	.word Lv161
Lv165:			# PANELBUF
	.space 770
Lv166:			# PANELLEN
	.space 22
Lv167:			# PANELROWS
	.word 0x0000
Lv168:			# FIRSTWELCOME
	.word 0x0001
Lv169:			# WELCOMECALLS
	.word 0x0000
	.globl _ASKEDWH
_ASKEDWH:
Lv170:			# ASKEDWHO
	.word 0x0000
	.globl _ASKEDTO
_ASKEDTO:
Lv171:			# ASKEDTOPIC
	.word 0x0000
	.globl _PANELCL
_PANELCL:
Lr150:			# PANELCLEAR
Ll613:
	copy ad1 sl dx
	jpl i Lp893
	.word 0
	stz i Lp894
	jpl i Lp895
Lp893:	.word _5ENTR
Lp894:	.word Lv167
Lp895:	.word _5LEAV
	.globl _PANELAD
_PANELAD:
Lr151:			# PANELADD
Ll624:
	copy ad1 sl dx
	jpl i Lp896
	.word 7
	lda i Lp897
	sat 22
	skp da gre st
	jmp Ll615
	jpl i Lp899
Ll615:
Ll614:
	lda ,b -120
	aaa 1
	sta ,b -118
	sat 70
	skp dt lst sa
	jmp Ll617
	copy st da
	sta ,b -118
Ll617:
Ll616:
	lda i Lp897
	mpy Lp901
	sta ,b -117
	lda ,b -118
	skp lst sa
	jmp Ll619
	saa 1
	sta ,b -119
	ldt ,b -118
	skp dt gre sa
	jmp Ll623
Ll622:
	ldx ,b -119
	aax -1
	lda ,b -117
	add ,b -119
	aaa -1
	sta ,b -116
	ldt ,b -122
	lbyt
	ldx ,b -116
	ldt Lp904
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll622
Ll623:
Ll620:
Ll621:
Ll619:
Ll618:
	lda ,b -118
	ldx i Lp897
	sta ,x i Lp905
	copy ad1 sx da
	sta i Lp897
	jpl i Lp899
Lp896:	.word _5ENTR
Lp897:	.word Lv167
Lp899:	.word _5LEAV
Lp901:	.word 70
Lp904:	.word Lv165
Lp905:	.word Lv166
Lr152:			# PANELADDFROM
Ll651:
	copy ad1 sl dx
	jpl i Lp906
	.word 11
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll626
	jpl i Lp908
Ll626:
Ll625:
	stz ,b -119
Ll627:
	lda ,b -119
	ldt ,b -121
	skp da lst st
	jmp Ll628
	lda i Lp910
	sat 22
	skp da gre st
	jmp Ll630
	jpl i Lp925
Ll630:
Ll629:
	lda ,b -121
	sub ,b -119
	sta ,b -118
	sat 60
	skp dt lst sa
	jmp Ll632
	saa 60
	sta ,b -118
	stz ,b -116
	saa 1
	sta ,b -120
	lda ,b -118
	aaa -1
	sta ,b -114
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll636
Ll635:
	lda ,b -122
	add ,b -119
	add ,b -120
	copy sa dx
	ldt Lp914
	lbyt
	sax 0
	ldt Lp915
	sta ,b -113
	lbyt
	copy sa dt
	lda ,b -113
	skp da eql st
	jmp Ll638
	lda ,b -120
	sta ,b -116
Ll638:
Ll637:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -114
	skp dx eql st
	jmp Ll635
Ll636:
Ll633:
Ll634:
	lda ,b -116
	skp lst sa
	jmp Ll640
	sta ,b -118
Ll640:
Ll639:
Ll632:
Ll631:
	lda i Lp910
	mpy Lp918
	sta ,b -115
	stz ,b -117
	saa 1
	sta ,b -120
	ldt ,b -118
	skp dt gre sa
	jmp Ll644
Ll643:
	lda ,b -117
	sat 70
	skp da lst st
	jmp Ll646
	lda ,b -122
	add ,b -119
	add ,b -120
	aaa -1
	sta ,b -113
	lda ,b -115
	add ,b -117
	sta ,b -112
	ldx ,b -113
	ldt Lp914
	lbyt
	ldx ,b -112
	ldt Lp921
	sbyt
	lda ,b -117
	aaa 1
	sta ,b -117
Ll646:
Ll645:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -118
	skp dx eql st
	jmp Ll643
Ll644:
Ll641:
Ll642:
	lda ,b -117
	ldx i Lp910
	sta ,x i Lp922
	copy ad1 sx da
	sta i Lp910
	lda ,b -119
	add ,b -118
	sta ,b -119
	ldt ,b -121
	skp da lst st
	jmp Ll648
	add ,b -122
	copy sa dx
	ldt Lp914
	lbyt
	sax 0
	ldt Lp915
	sta ,b -113
	lbyt
	copy sa dt
	lda ,b -113
	skp da eql st
	jmp Ll650
	lda ,b -119
	aaa 1
	sta ,b -119
Ll650:
Ll649:
Ll648:
Ll647:
	jmp Ll627
	jmp Lk73
Lp906:	.word _5ENTR
Lp908:	.word _5LEAV
Lp910:	.word Lv167
Lp914:	.word Lv46
Lp915:	.word Lv52
Lp918:	.word 70
Lp921:	.word Lv165
Lp922:	.word Lv166
Lk73:
Ll628:
	jpl i Lp908
Lp925:	.word _5LEAV
Lr153:			# BUILDHELP
Ll652:
	copy ad1 sl dx
	jpl i Lp926
	.word 0
	jpl i Lp927
	jpl i Lp928
	saa 12
	swap cld sa dd
	ldt Lp929
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 0
	swap cld sa dd
	ldt Lp931
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 40
	swap cld sa dd
	ldt Lp932
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 43
	swap cld sa dd
	ldt Lp933
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 42
	swap cld sa dd
	ldt Lp934
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 50
	swap cld sa dd
	ldt Lp935
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 52
	swap cld sa dd
	ldt Lp936
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 42
	swap cld sa dd
	ldt Lp937
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 29
	swap cld sa dd
	ldt Lp938
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 46
	swap cld sa dd
	ldt Lp939
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 54
	swap cld sa dd
	ldt Lp940
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 50
	swap cld sa dd
	ldt Lp941
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 37
	swap cld sa dd
	ldt Lp942
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 40
	swap cld sa dd
	ldt Lp943
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 0
	swap cld sa dd
	ldt Lp944
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	saa 34
	swap cld sa dd
	ldt Lp945
	ldx ,b -126
	stf ,x 6
	jpl i Lp930
	jpl i Lp928
	jpl i Lp946
Lp926:	.word _5ENTR
Lp927:	.word Lr150
Lp928:	.word _5ERET
Lp929:	.word Lt151
Lp930:	.word Lr151
Lp931:	.word Lt152
Lp932:	.word Lt153
Lp933:	.word Lt154
Lp934:	.word Lt155
Lp935:	.word Lt156
Lp936:	.word Lt157
Lp937:	.word Lt158
Lp938:	.word Lt159
Lp939:	.word Lt160
Lp940:	.word Lt161
Lp941:	.word Lt162
Lp942:	.word Lt163
Lp943:	.word Lt164
Lp944:	.word Lt165
Lp945:	.word Lt166
Lp946:	.word _5LEAV
Lt151:
	.word 0x4348
	.word 0x4154
	.word 0x2063
	.word 0x6f6d
	.word 0x6d61
	.word 0x6e64
	.word 0x7300
Lt152:
	.word 0x2000
Lt153:
	.word 0x2020
	.word 0x2f6a
	.word 0x6f69
	.word 0x6e20
	.word 0x3c72
	.word 0x6f6f
	.word 0x6d3e
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x6a6f
	.word 0x696e
	.word 0x2061
	.word 0x6e6f
	.word 0x7468
	.word 0x6572
	.word 0x2072
	.word 0x6f6f
	.word 0x6d00
Lt154:
	.word 0x2020
	.word 0x2f6e
	.word 0x6963
	.word 0x6b20
	.word 0x3c6e
	.word 0x616d
	.word 0x653e
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x6368
	.word 0x616e
	.word 0x6765
	.word 0x2079
	.word 0x6f75
	.word 0x7220
	.word 0x6e69
	.word 0x636b
	.word 0x6e61
	.word 0x6d65
Lt155:
	.word 0x2020
	.word 0x2f77
	.word 0x686f
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x7768
	.word 0x6f20
	.word 0x6973
	.word 0x2069
	.word 0x6e20
	.word 0x7468
	.word 0x6973
	.word 0x2072
	.word 0x6f6f
	.word 0x6d00
Lt156:
	.word 0x2020
	.word 0x2f6c
	.word 0x6973
	.word 0x7420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x726f
	.word 0x6f6d
	.word 0x732c
	.word 0x2061
	.word 0x6e64
	.word 0x2068
	.word 0x6f77
	.word 0x206d
	.word 0x616e
	.word 0x7920
	.word 0x696e
	.word 0x2065
	.word 0x6163
	.word 0x6800
Lt157:
	.word 0x2020
	.word 0x2f6d
	.word 0x6170
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x7468
	.word 0x6520
	.word 0x6d61
	.word 0x6368
	.word 0x696e
	.word 0x6573
	.word 0x2061
	.word 0x6e64
	.word 0x2074
	.word 0x6865
	.word 0x6972
	.word 0x2074
	.word 0x7275
	.word 0x6e6b
	.word 0x7300
Lt158:
	.word 0x2020
	.word 0x2f74
	.word 0x6f70
	.word 0x6963
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x7368
	.word 0x6f77
	.word 0x2074
	.word 0x6865
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x746f
	.word 0x7069
	.word 0x6300
Lt159:
	.word 0x2020
	.word 0x2f74
	.word 0x6f70
	.word 0x6963
	.word 0x203c
	.word 0x7465
	.word 0x7874
	.word 0x3e20
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x7365
	.word 0x7420
	.word 0x6974
Lt160:
	.word 0x2020
	.word 0x2f74
	.word 0x656c
	.word 0x6c20
	.word 0x3c6e
	.word 0x616d
	.word 0x653e
	.word 0x203c
	.word 0x7465
	.word 0x7874
	.word 0x3e20
	.word 0x2020
	.word 0x6120
	.word 0x6d65
	.word 0x7373
	.word 0x6167
	.word 0x6520
	.word 0x746f
	.word 0x206f
	.word 0x6e65
	.word 0x2070
	.word 0x6572
	.word 0x736f
	.word 0x6e00
Lt161:
	.word 0x2020
	.word 0x2f77
	.word 0x203c
	.word 0x6e3e
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x676f
	.word 0x2074
	.word 0x6f20
	.word 0x7769
	.word 0x6e64
	.word 0x6f77
	.word 0x206e
	.word 0x2020
	.word 0x2863
	.word 0x7472
	.word 0x6c2d
	.word 0x5720
	.word 0x6379
	.word 0x636c
	.word 0x6573
	.word 0x2900
Lt162:
	.word 0x2020
	.word 0x2f63
	.word 0x6c6f
	.word 0x7365
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x636c
	.word 0x6f73
	.word 0x6520
	.word 0x6120
	.word 0x636f
	.word 0x6e76
	.word 0x6572
	.word 0x7361
	.word 0x7469
	.word 0x6f6e
	.word 0x2077
	.word 0x696e
	.word 0x646f
	.word 0x7700
Lt163:
	.word 0x2020
	.word 0x2f6c
	.word 0x6561
	.word 0x7665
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
	.word 0x6520
	.word 0x7468
	.word 0x6520
	.word 0x726f
	.word 0x6f6d
Lt164:
	.word 0x2020
	.word 0x2f65
	.word 0x7869
	.word 0x7420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x4578
	.word 0x6974
	.word 0x2063
	.word 0x6861
	.word 0x7420
	.word 0x7072
	.word 0x6f67
	.word 0x7261
	.word 0x6d00
Lt165:
	.word 0x2000
Lt166:
	.word 0x2020
	.word 0x616e
	.word 0x7974
	.word 0x6869
	.word 0x6e67
	.word 0x2065
	.word 0x6c73
	.word 0x6520
	.word 0x6973
	.word 0x2073
	.word 0x6169
	.word 0x6420
	.word 0x746f
	.word 0x2074
	.word 0x6865
	.word 0x2072
	.word 0x6f6f
	.word 0x6d00
	.globl _DRAWPAN
_DRAWPAN:
Lr154:			# DRAWPANEL
Ll679:
	copy ad1 sl dx
	jpl i Lp947
	.word 11
	saa 0
	swap cld sa dd
	ldt Lp948
	ldx ,b -126
	stf ,x 6
	jpl i Lp949
	jpl i Lp950
	saa 26
	swap cld sa dd
	ldt Lp951
	ldx ,b -126
	stf ,x 6
	jpl i Lp949
	jpl i Lp950
	stz ,b -121
	lda i Lp952
	skp lst sa
	jmp Ll654
	stz ,b -122
	aaa -1
	sta ,b -116
	copy sa dt
	lda ,b -122
	skp dt gre sa
	jmp Ll658
Ll657:
	ldx ,b -122
	lda ,x i Lp955
	ldt ,b -121
	skp dt lst sa
	jmp Ll660
	lda ,x i Lp955
	sta ,b -121
Ll660:
Ll659:
	copy ad1 sx da
	sta ,b -122
	ldt ,b -116
	skp dx eql st
	jmp Ll657
Ll658:
Ll655:
Ll656:
Ll654:
Ll653:
	lda ,b -121
	aaa 4
	sta ,b -121
	lda i Lp952
	aaa 2
	sta ,b -120
	lda ,b -121
	sat 78
	skp dt lst sa
	jmp Ll662
	saa 78
	sta ,b -121
Ll662:
Ll661:
	lda ,b -120
	sat 22
	skp dt lst sa
	jmp Ll664
	saa 22
	sta ,b -120
Ll664:
Ll663:
	saa 80
	sub ,b -121
	.word 0154760
	sat 2
	rdiv st
	aaa 1
	sta ,b -118
	saa 24
	sub ,b -120
	.word 0154760
	sat 2
	rdiv st
	aaa 1
	sta ,b -119
	lda ,b -118
	sat 2
	skp da lst st
	jmp Ll666
	saa 2
	sta ,b -118
Ll666:
Ll665:
	lda ,b -119
	sat 2
	skp da lst st
	jmp Ll668
	saa 2
	sta ,b -119
Ll668:
Ll667:
	sta i Lp961
	lda ,b -118
	sta i Lp962
	lda ,b -120
	sta i Lp963
	lda ,b -121
	sta i Lp964
	lda ,b -119
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	lda ,b -120
	sta ,x 8
	lda ,b -121
	sta ,x 9
	jpl i Lp965
	jpl i Lp976
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	lda ,b -120
	sta ,x 8
	lda ,b -121
	sta ,x 9
	saa 9
	swap cld sa dd
	ldt Lp966
	stf ,x 10
	jpl i Lp967
	jpl i Lp976
	lda i Lp952
	skp lst sa
	jmp Ll670
	stz ,b -122
	aaa -1
	sta ,b -115
	copy sa dt
	lda ,b -122
	jmp Lk76
Lp947:	.word _5ENTR
Lp948:	.word Lt167
Lp949:	.word Lr151
Lp950:	.word _5ERET
Lp951:	.word Lt168
Lp952:	.word Lv167
Lp955:	.word Lv166
Lp961:	.word Lv116
Lp962:	.word Lv117
Lp963:	.word Lv118
Lp964:	.word Lv119
Lp965:	.word Lr113
Lp966:	.word Lt169
Lp967:	.word _FRAME
Lk76:
	skp dt gre sa
	jmp Ll674
Ll673:
	lda ,b -122
	mpy Lp970
	sta ,b -117
	ldx ,b -122
	lda ,x i Lp955
	skp lst sa
	jmp Ll676
	saa 2
	radd sx da
	ldt ,b -120
	skp da lst st
	jmp Ll678
	saa 2
	radd sx da
	ldx ,b -126
	sta ,x 6
	saa 3
	sta ,x 7
	ldx ,b -122
	lda ,x i Lp955
	ldx ,b -126
	sta ,x 8
	ldx ,b -122
	lda ,x i Lp955
	add ,b -117
	aaa -1
	copy sa dd
	lda ,b -117
	ldt Lp973
	stf ,b -114
	ldf ,b -114
	ldx ,b -126
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp974
	stf ,x 12
	jpl i Lp975
	jpl i Lp950
Ll678:
Ll677:
Ll676:
Ll675:
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt ,b -115
	skp dx eql st
	jmp Ll673
Ll674:
Ll671:
Ll672:
Ll670:
Ll669:
	jpl i Lp977
	jpl i Lp950
	saa 1
	sta i Lp978
	stz i Lp979
	jpl i Lp980
Lp970:	.word 70
Lp973:	.word Lv165
Lp974:	.word Lt170
Lp975:	.word _BYTDIS
Lp976:	.word _5ERET
Lp977:	.word Lr114
Lp978:	.word Lv115
Lp979:	.word Lv137
Lp980:	.word _5LEAV
Lt167:
	.word 0x2000
Lt168:
	.word 0x2020
	.word 0x2d2d
	.word 0x2061
	.word 0x6e79
	.word 0x206b
	.word 0x6579
	.word 0x2063
	.word 0x6c6f
	.word 0x7365
	.word 0x7320
	.word 0x7468
	.word 0x6973
	.word 0x202d
	.word 0x2d00
Lt169:
	.word 0x5350
	.word 0x4143
	.word 0x452d
	.word 0x4649
	.word 0x4c4c
Lt170:
Lr155:			# CLOSEPANEL
Ll698:
	copy ad1 sl dx
	jpl i Lp981
	.word 8
	lda i Lp982
	jaf Ll681
	jpl i Lp984
Ll681:
Ll680:
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp985
	jpl i Lp986
	sta ,b -119
	saa 22
	ldx ,b -126
	sta ,x 6
	jpl i Lp985
	jpl i Lp986
	sta ,b -118
	saa 23
	ldx ,b -126
	sta ,x 6
	jpl i Lp985
	jpl i Lp986
	sta ,b -117
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp985
	jpl i Lp986
	sta ,b -116
	saa 21
	ldx ,b -126
	sta ,x 6
	jpl i Lp985
	jpl i Lp986
	sta ,b -115
	stz i Lp982
	lda i Lp987
	ldx ,b -126
	sta ,x 6
	lda i Lp988
	sta ,x 7
	lda i Lp989
	sta ,x 8
	lda i Lp990
	sta ,x 9
	jpl i Lp991
	jpl i Lp1000
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	lda i Lp989
	sta ,x 8
	lda i Lp990
	sta ,x 9
	jpl i Lp992
	jpl i Lp1000
	sta ,b -120
	jpl i Lp993
	jpl i Lp1000
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	saa 24
	sta ,x 8
	saa 80
	sta ,x 9
	jpl i Lp991
	jpl i Lp1000
	lda ,b -116
	jaz Ll683
	saa 3
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 1
	sta ,x 8
	saa 78
	sta ,x 9
	jpl i Lp995
	jpl i Lp1000
Ll683:
Ll682:
	lda ,b -115
	jaz Ll685
	saa 21
	ldx ,b -126
	sta ,x 6
	saa 2
	sta ,x 7
	saa 1
	sta ,x 8
	saa 78
	sta ,x 9
	jpl i Lp995
	jpl i Lp1000
Ll685:
Ll684:
	jpl i Lp993
	jpl i Lp1000
	stz ,b -122
Ll688:
	saa 5
	add ,b -122
	aaa -1
	sta ,b -121
	ldt i Lp987
	skp da gre st
	jmp Ll691
	copy st da
	add i Lp989
	aaa -1
	copy sa dt
	lda ,b -121
	skp dt gre sa
	jmp Ll691
	saa -2
	ldx ,b -122
	sta ,x i Lp998
Ll691:
Ll690:
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	jmp Lk78
Lp981:	.word _5ENTR
Lp982:	.word Lv115
Lp984:	.word _5LEAV
Lp985:	.word Lr131
Lp986:	.word _5ERET
Lp987:	.word Lv116
Lp988:	.word Lv117
Lp989:	.word Lv118
Lp990:	.word Lv119
Lp991:	.word Lr113
Lp992:	.word _VTCREC
Lp993:	.word Lr114
Lp995:	.word _FULLBAR
Lp998:	.word Lv136
Lk78:
	sat 16
	skp dx eql st
	jmp Ll688
Ll689:
Ll686:
Ll687:
	jpl i Lp999
	jpl i Lp986
	lda ,b -119
	jaz Ll693
	saa -1
	sta i Lp1002
	jpl i Lp1003
	jpl i Lp986
Ll693:
Ll692:
	lda ,b -118
	jaz Ll695
	saa 1
	sta i Lp1005
	jpl i Lp1006
	jpl i Lp986
Ll695:
Ll694:
	lda ,b -117
	jaz Ll697
	jpl i Lp1008
	jpl i Lp986
Ll697:
Ll696:
	jpl i Lp1009
	jpl i Lp986
	jpl i Lp984
Lp999:	.word Lr134
Lp1000:	.word _5ERET
Lp1002:	.word Lv144
Lp1003:	.word Lr135
Lp1005:	.word Lv147
Lp1006:	.word Lr136
Lp1008:	.word Lr137
Lp1009:	.word Lr115
	.globl _PANELAN
_PANELAN:
Lr156:			# PANELANSWER
Ll701:
	copy ad1 sl dx
	jpl i Lp1011
	.word 5
	jpl i Lp1012
	jpl i Lp1013
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	jpl i Lp1014
	jpl i Lp1013
	saa 0
	swap cld sa dd
	ldt Lp1015
	ldx ,b -126
	stf ,x 6
	jpl i Lp1014
	jpl i Lp1013
	lda ,b -118
	sat 1
	skp da lst st
	jmp Ll700
	saa 10
	swap cld sa dd
	ldt Lp1017
	ldx ,b -126
	stf ,x 6
	jpl i Lp1014
	jpl i Lp1013
	jmp Ll699
Ll700:
	lda ,b -119
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp1019
	jpl i Lp1013
Ll699:
	jpl i Lp1020
	jpl i Lp1013
	jpl i Lp1021
Lp1011:	.word _5ENTR
Lp1012:	.word Lr150
Lp1013:	.word _5ERET
Lp1014:	.word Lr151
Lp1015:	.word Lt171
Lp1017:	.word Lt172
Lp1019:	.word Lr152
Lp1020:	.word Lr154
Lp1021:	.word _5LEAV
Lt171:
	.word 0x2000
Lt172:
	.word 0x2020
	.word 0x286e
	.word 0x6f74
	.word 0x6869
	.word 0x6e67
	.word 0x2900
	.globl _UINOTIC
_UINOTIC:
Lr157:			# UINOTICE
Ll704:
	copy ad1 sl dx
	jpl i Lp1022
	.word 3
	lda i Lp1023
	sat 1
	skp da lst st
	jmp Ll703
	jpl i Lp1025
Ll703:
Ll702:
	saa 0
	swap cld sa dd
	ldt Lp1026
	ldx ,b -126
	stf ,x 6
	lda i Lp1023
	aaa -1
	swap cld sa dd
	ldt Lp1027
	stf ,b -122
	ldf ,b -122
	stf ,x 9
	jpl i Lp1028
	jpl i Lp1029
	jpl i Lp1025
Lp1022:	.word _5ENTR
Lp1023:	.word Lv162
Lp1025:	.word _5LEAV
Lp1026:	.word Lv153
Lp1027:	.word Lv161
Lp1028:	.word Lr129
Lp1029:	.word _5ERET
	.globl _ANNOUNC
_ANNOUNC:
Lr158:			# ANNOUNCEWELCOME
Ll721:
	copy ad1 sl dx
	jpl i Lp1030
	.word 1
	lda i Lp1031
	aaa 1
	sta i Lp1031
	jpl i Lp1032
	jpl i Lp1033
	lda i Lp1031
	sat 1
	skp da eql st
	jmp Ll706
	saa 4
	swap cld sa dd
	ldt Lp1035
	ldx ,b -126
	stf ,x 6
	jpl i Lp1036
	jpl i Lp1033
Ll706:
Ll705:
	lda i Lp1031
	sat 2
	skp da eql st
	jmp Ll708
	saa 4
	swap cld sa dd
	ldt Lp1038
	ldx ,b -126
	stf ,x 6
	jpl i Lp1036
	jpl i Lp1033
Ll708:
Ll707:
	lda i Lp1031
	sat 3
	skp da gre st
	jmp Ll710
	saa 5
	swap cld sa dd
	ldt Lp1040
	ldx ,b -126
	stf ,x 6
	jpl i Lp1036
	jpl i Lp1033
Ll710:
Ll709:
	lda i Lp1041
	jaz Ll712
	saa 4
	swap cld sa dd
	ldt Lp1043
	ldx ,b -126
	stf ,x 6
	jpl i Lp1036
	jpl i Lp1033
	jmp Ll711
Ll712:
	saa 4
	swap cld sa dd
	ldt Lp1045
	ldx ,b -126
	stf ,x 6
	jpl i Lp1036
	jpl i Lp1033
Ll711:
	lda i Lp1046
	jaf Ll714
	saa 4
	swap cld sa dd
	ldt Lp1048
	ldx ,b -126
	stf ,x 6
	jpl i Lp1036
	jpl i Lp1033
	jmp Ll713
Ll714:
	saa 4
	swap cld sa dd
	ldt Lp1050
	ldx ,b -126
	stf ,x 6
	jpl i Lp1036
	jpl i Lp1033
Ll713:
	saa 7
	swap cld sa dd
	ldt Lp1051
	ldx ,b -126
	stf ,x 6
	jpl i Lp1036
	jpl i Lp1033
	saa 15
	swap cld sa dd
	ldt Lp1052
	ldx ,b -126
	stf ,x 6
	lda i Lp1053
	sta ,x 9
	jpl i Lp1054
	jpl i Lp1033
	lda i Lp1055
	skp lst sa
	jmp Ll716
	saa 3
	swap cld sa dd
	ldt Lp1057
	ldx ,b -126
	stf ,x 6
	jpl i Lp1036
	jpl i Lp1033
	saa 15
	swap cld sa dd
	ldt Lp1058
	ldx ,b -126
	stf ,x 6
	lda i Lp1055
	sta ,x 9
	jpl i Lp1054
	jpl i Lp1033
Ll716:
Ll715:
	jpl i Lp1059
	jpl i Lp1033
	lda i Lp1041
	jaf Ll718
	saa 0
	jpl i Lp1063
Ll718:
Ll717:
	lda i Lp1046
	jaz Ll720
	saa 0
	jpl i Lp1063
Ll720:
Ll719:
	stz i Lp1041
	jmp Lk82
Lp1030:	.word _5ENTR
Lp1031:	.word Lv169
Lp1032:	.word Lr146
Lp1033:	.word _5ERET
Lp1035:	.word Lt173
Lp1036:	.word Lr147
Lp1038:	.word Lt174
Lp1040:	.word Lt175
Lp1041:	.word Lv168
Lp1043:	.word Lt176
Lp1045:	.word Lt177
Lp1046:	.word Lv131
Lp1048:	.word Lt178
Lp1050:	.word Lt179
Lp1051:	.word Lt180
Lp1052:	.word Lv64
Lp1053:	.word Lv65
Lp1054:	.word Lr149
Lp1055:	.word Lv110
Lp1057:	.word Lt181
Lp1058:	.word Lv109
Lp1059:	.word Lr157
Lp1061:	.word _5LEAV
Lk82:
	saa 1
	jpl i Lp1061
Lp1063:	.word _5LEAV
Lt173:
	.word 0x5b43
	.word 0x315d
	.word 0x2000
Lt174:
	.word 0x5b43
	.word 0x325d
	.word 0x2000
Lt175:
	.word 0x5b43
	.word 0x332b
	.word 0x5d20
Lt176:
	.word 0x6677
	.word 0x3d54
	.word 0x2000
Lt177:
	.word 0x6677
	.word 0x3d46
	.word 0x2000
Lt178:
	.word 0x6363
	.word 0x3d30
	.word 0x2000
Lt179:
	.word 0x6363
	.word 0x3e30
	.word 0x2000
Lt180:
	.word 0x796f
	.word 0x7520
	.word 0x6172
	.word 0x6520
Lt181:
	.word 0x206f
	.word 0x6e20
	.globl _PUTINWI
_PUTINWI:
Lr159:			# PUTINWIN
Ll726:
	copy ad1 sl dx
	jpl i Lp1064
	.word 6
	lda i Lp1065
	sta ,b -117
	copy sa dt
	lda ,b -122
	skp da ueq st
	jmp Ll723
	jpl i Lp1067
	jpl i Lp1068
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp1069
	jpl i Lp1068
Ll723:
Ll722:
	jpl i Lp1070
	jpl i Lp1068
	saa 1
	swap cld sa dd
	ldt Lp1071
	ldx ,b -126
	stf ,x 6
	jpl i Lp1072
	jpl i Lp1068
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp1073
	jpl i Lp1068
	saa 1
	swap cld sa dd
	ldt Lp1074
	ldx ,b -126
	stf ,x 6
	jpl i Lp1072
	jpl i Lp1068
	lda ,b -119
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp1073
	jpl i Lp1068
	jpl i Lp1075
	jpl i Lp1068
	lda ,b -122
	ldt ,b -117
	skp da ueq st
	jmp Ll725
	jpl i Lp1067
	jpl i Lp1068
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	jpl i Lp1069
	jpl i Lp1068
	ldx ,b -122
	lda ,x i Lp1077
	aaa 1
	sta ,x i Lp1077
	saa 1
	sta ,x i Lp1078
Ll725:
Ll724:
	jpl i Lp1079
Lp1064:	.word _5ENTR
Lp1065:	.word Lv130
Lp1067:	.word Lr121
Lp1068:	.word _5ERET
Lp1069:	.word Lr122
Lp1070:	.word Lr146
Lp1071:	.word Lt182
Lp1072:	.word Lr147
Lp1073:	.word Lr148
Lp1074:	.word Lt183
Lp1075:	.word Lr157
Lp1077:	.word Lv124
Lp1078:	.word Lv126
Lp1079:	.word _5LEAV
Lt182:
	.word 0x2a28
Lt183:
	.word 0x2920
	.globl _PUTSENT
_PUTSENT:
Lr160:			# PUTSENTINWIN
Ll735:
	copy ad1 sl dx
	jpl i Lp1080
	.word 5
	lda i Lp1081
	sta ,b -121
	copy sa dt
	lda ,b -122
	skp da ueq st
	jmp Ll728
	jpl i Lp1083
	jpl i Lp1084
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp1085
	jpl i Lp1084
Ll728:
Ll727:
	jpl i Lp1086
	jpl i Lp1084
	saa 1
	swap cld sa dd
	ldt Lp1087
	ldx ,b -126
	stf ,x 6
	jpl i Lp1088
	jpl i Lp1084
	lda i Lp1089
	skp lst sa
	jmp Ll730
	aaa -1
	swap cld sa dd
	ldt Lp1091
	stf ,b -120
	ldf ,b -120
	ldx ,b -126
	stf ,x 6
	jpl i Lp1088
	jpl i Lp1084
Ll730:
Ll729:
	saa 1
	swap cld sa dd
	ldt Lp1092
	ldx ,b -126
	stf ,x 6
	jpl i Lp1088
	jpl i Lp1084
	lda i Lp1093
	skp lst sa
	jmp Ll732
	aaa -1
	swap cld sa dd
	ldt Lp1095
	stf ,b -120
	ldf ,b -120
	ldx ,b -126
	stf ,x 6
	jpl i Lp1088
	jpl i Lp1084
Ll732:
Ll731:
	jpl i Lp1096
	jpl i Lp1084
	lda ,b -122
	ldt ,b -121
	skp da ueq st
	jmp Ll734
	jpl i Lp1083
	jpl i Lp1084
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	jpl i Lp1085
	jpl i Lp1084
Ll734:
Ll733:
	jpl i Lp1098
Lp1080:	.word _5ENTR
Lp1081:	.word Lv130
Lp1083:	.word Lr121
Lp1084:	.word _5ERET
Lp1085:	.word Lr122
Lp1086:	.word Lr146
Lp1087:	.word Lt184
Lp1088:	.word Lr147
Lp1089:	.word Lv65
Lp1091:	.word Lv64
Lp1092:	.word Lt185
Lp1093:	.word Lv135
Lp1095:	.word Lv134
Lp1096:	.word Lr157
Lp1098:	.word _5LEAV
Lt184:
	.word 0x2a28
Lt185:
	.word 0x2920
Lr161:			# UIWHO
Ll744:
	copy ad1 sl dx
	jpl i Lp1099
	.word 3
	stz i Lp1100
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll737
	jpl i Lp1102
Ll737:
Ll736:
	saa 1
	sta ,b -120
	ldt ,b -121
	skp dt gre sa
	jmp Ll741
Ll740:
	lda i Lp1100
	sat 30
	skp da lst st
	jmp Ll743
	lda ,b -122
	add ,b -120
	aaa -1
	copy sa dx
	ldt Lp1105
	lbyt
	ldx i Lp1100
	ldt Lp1106
	sbyt
	copy ad1 sx da
	sta i Lp1100
Ll743:
Ll742:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -121
	skp dx eql st
	jmp Ll740
Ll741:
Ll738:
Ll739:
	jpl i Lp1102
Lp1099:	.word _5ENTR
Lp1100:	.word Lv164
Lp1102:	.word _5LEAV
Lp1105:	.word Lv46
Lp1106:	.word Lv163
	.globl _UISAID
_UISAID:
Lr162:			# UISAID
Ll749:
	copy ad1 sl dx
	jpl i Lp1107
	.word 7
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1108
	jpl i Lp1109
	jpl i Lp1110
	jpl i Lp1109
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp1111
	jpl i Lp1109
	lda i Lp1112
	sat 1
	skp da lst st
	jmp Ll746
	jpl i Lp1114
	jpl i Lp1109
	jpl i Lp1115
Ll746:
Ll745:
	lda i Lp1116
	sat 1
	skp da lst st
	jmp Ll748
	lda i Lp1112
	aaa -1
	swap cld sa dd
	ldt Lp1118
	stf ,b -118
	ldf ,b -118
	ldx ,b -126
	stf ,x 6
	saa 0
	swap cld sa dd
	ldt Lp1119
	stf ,x 9
	jpl i Lp1120
	jpl i Lp1109
	jpl i Lp1115
Ll748:
Ll747:
	lda i Lp1112
	aaa -1
	swap cld sa dd
	ldt Lp1118
	stf ,b -118
	ldf ,b -118
	ldx ,b -126
	stf ,x 6
	lda i Lp1116
	aaa -1
	swap cld sa dd
	ldt Lp1121
	stf ,b -118
	ldf ,b -118
	stf ,x 9
	jpl i Lp1120
	jpl i Lp1109
	jpl i Lp1115
Lp1107:	.word _5ENTR
Lp1108:	.word Lr161
Lp1109:	.word _5ERET
Lp1110:	.word Lr146
Lp1111:	.word Lr148
Lp1112:	.word Lv164
Lp1114:	.word Lr157
Lp1115:	.word _5LEAV
Lp1116:	.word Lv162
Lp1118:	.word Lv163
Lp1119:	.word Lv52
Lp1120:	.word Lr129
Lp1121:	.word Lv161
	.globl _COUNTNA
_COUNTNA:
Lr163:			# COUNTNAMES
Ll760:
	copy ad1 sl dx
	jpl i Lp1122
	.word 8
	stz ,b -118
	stz ,b -117
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll751
	saa 0
	jpl i Lp1124
Ll751:
Ll750:
	stz ,b -119
	lda ,b -121
	aaa -1
	sta ,b -116
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll755
Ll754:
	lda ,b -122
	add ,b -119
	copy sa dx
	ldt Lp1126
	lbyt
	sax 0
	ldt Lp1127
	sta ,b -115
	lbyt
	copy sa dt
	lda ,b -115
	skp da eql st
	jmp Ll757
	stz ,b -117
	jmp Ll756
Ll757:
	lda ,b -117
	jaf Ll759
	lda ,b -118
	aaa 1
	sta ,b -118
Ll759:
Ll758:
	saa 1
	sta ,b -117
Ll756:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -116
	skp dx eql st
	jmp Ll754
Ll755:
Ll752:
Ll753:
	lda ,b -118
	jpl i Lp1124
Lp1122:	.word _5ENTR
Lp1124:	.word _5LEAV
Lp1126:	.word Lv46
Lp1127:	.word Lv52
Lr164:			# FINDMYLDN
Ll769:
	copy ad1 sl dx
	jpl i Lp1131
	.word 7
	jmp Ll761
Ll762:
	copy sl dx
	stx ,b -117
	sta ,b -123
	saa 1
	sta ,b -122
	jmp i ,b -117
Ll761:
	stz ,b -122
	stz ,b -121
	stz ,b -120
	stz ,b -119
	stz ,b -118
	saa 99
	sta ,b -116
	copy sb da
	aaa -116
	ldx ,b -126
	sta ,x 6
	copy sb da
	aaa -121
	sta ,x 7
	copy sb da
	aaa -120
	sta ,x 8
	copy sb da
	aaa -119
	sta ,x 9
	copy sb da
	aaa -118
	sta ,x 10
	jpl i Lp1133
	jpl Ll762
	lda ,b -122
	jaf Ll764
	lda ,b -121
	jaf Ll766
	lda ,b -120
	sat 1
	skp dt lst sa
	jmp Ll768
	sta i Lp1137
Ll768:
Ll767:
Ll766:
Ll765:
Ll764:
Ll763:
	jpl i Lp1138
Lp1131:	.word _5ENTR
Lp1133:	.word _5MON_P
Lp1137:	.word Lv21
Lp1138:	.word _5LEAV
Lr165:			# TERMINALNOWAIT
Ll778:
	copy ad1 sl dx
	jpl i Lp1139
	.word 5
	jmp Ll770
Ll771:
	copy sl dx
	stx ,b -120
	sta ,b -123
	saa 1
	sta ,b -122
	lda ,b -123
	sta i Lp1141
	jmp i ,b -120
Ll770:
	stz ,b -122
	stz i Lp1141
	stz ,b -121
	lda Lp1142
	sta ,b -119
	copy sb da
	aaa -119
	ldx ,b -126
	sta ,x 6
	lda Lp1143
	sta ,x 7
	lda Lp1144
	sta ,x 8
	lda Lp1145
	sta ,x 9
	copy sb da
	aaa -121
	sta ,x 10
	jpl i Lp1146
	jpl Ll771
	lda ,b -122
	jaz Ll773
	jmp Ll774
Ll775:
	copy sl dx
	stx ,b -119
	sta ,b -123
	saa 1
	sta ,b -122
	lda ,b -123
	sta i Lp1141
	jmp i ,b -119
Ll774:
	stz ,b -122
	stz i Lp1141
	saa 30
	sta ,b -118
	copy sb da
	aaa -118
	ldx ,b -126
	sta ,x 6
	lda Lp1143
	sta ,x 7
	lda Lp1144
	sta ,x 8
	lda Lp1145
	sta ,x 9
	jpl i Lp1146
	jpl Ll775
Ll773:
Ll772:
	lda i Lp1149
	jaf Ll777
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1151
	stf ,x 7
	saa 37
	swap cld sa dd
	ldt Lp1152
	stf ,x 10
	jpl i Lp1153
	jpl Ll775
Ll777:
Ll776:
	jpl i Lp1154
Lp1139:	.word _5ENTR
Lp1141:	.word Lv40
Lp1142:	.word 199
Lp1143:	.word Lv21
Lp1144:	.word Lv22
Lp1145:	.word Lv23
Lp1146:	.word _5MON_P
Lp1149:	.word Lv159
Lp1151:	.word Lt186
Lp1152:	.word Lt187
Lp1153:	.word _5UTBY
Lp1154:	.word _5LEAV
Lt186:
	.word 0x414c
	.word 0x3338
Lt187:
	.word 0x246e
	.word 0x6577
	.word 0x206c
	.word 0x696e
	.word 0x6573
	.word 0x2073
	.word 0x686f
	.word 0x7720
	.word 0x7768
	.word 0x656e
	.word 0x2079
	.word 0x6f75
	.word 0x2070
	.word 0x7265
	.word 0x7373
	.word 0x2072
	.word 0x6574
	.word 0x7572
	.word 0x6e24
Lr166:			# TERMINALWAIT
Ll785:
	copy ad1 sl dx
	jpl i Lp1155
	.word 5
	stz ,b -121
	jmp Ll779
Ll780:
	copy sl dx
	stx ,b -120
	sta ,b -123
	saa 1
	sta ,b -122
	jmp i ,b -120
Ll779:
	stz ,b -122
	lda Lp1157
	sta ,b -119
	copy sb da
	aaa -119
	ldx ,b -126
	sta ,x 6
	lda Lp1158
	sta ,x 7
	lda Lp1159
	sta ,x 8
	lda Lp1160
	sta ,x 9
	copy sb da
	aaa -121
	sta ,x 10
	jpl i Lp1161
	jpl Ll780
	lda ,b -122
	jaz Ll782
	jmp Ll783
Ll784:
	copy sl dx
	stx ,b -119
	sta ,b -123
	saa 1
	sta ,b -122
	jmp i ,b -119
Ll783:
	stz ,b -122
	saa 30
	sta ,b -118
	copy sb da
	aaa -118
	ldx ,b -126
	sta ,x 6
	lda Lp1158
	sta ,x 7
	lda Lp1159
	sta ,x 8
	lda Lp1160
	sta ,x 9
	jpl i Lp1161
	jpl Ll784
Ll782:
Ll781:
	jpl i Lp1164
Lp1155:	.word _5ENTR
Lp1157:	.word 199
Lp1158:	.word Lv21
Lp1159:	.word Lv22
Lp1160:	.word Lv24
Lp1161:	.word _5MON_P
Lp1164:	.word _5LEAV
Lr167:			# IDLESLEEP
Ll794:
	copy ad1 sl dx
	jpl i Lp1165
	.word 3
	jmp Ll786
Ll787:
	copy sl dx
	stx ,b -121
	sta ,b -123
	saa 1
	sta ,b -122
	jmp i ,b -121
Ll786:
	stz ,b -122
	lda i Lp1167
	ldt i Lp1168
	skp da lst st
	jmp Ll789
	aaa 1
	sta i Lp1167
Ll789:
Ll788:
	ldt i Lp1168
	skp da gre st
	jmp Ll791
	lda i Lp1171
	sta i Lp1172
	jmp Ll790
Ll791:
	lda i Lp1174
	sta i Lp1172
Ll790:
	lda Lp1175
	sta ,b -120
	copy sb da
	aaa -120
	ldx ,b -126
	sta ,x 6
	lda Lp1172
	sta ,x 7
	lda Lp1176
	sta ,x 8
	lda Lp1177
	sta ,x 9
	jpl i Lp1178
	jpl Ll787
	lda ,b -122
	jaz Ll793
	lda i Lp1180
	jaf Ll793
	saa 1
	sta i Lp1180
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1181
	stf ,x 7
	saa 42
	swap cld sa dd
	ldt Lp1182
	stf ,x 10
	jpl i Lp1183
	jpl Ll787
Ll793:
Ll792:
	jpl i Lp1184
Lp1165:	.word _5ENTR
Lp1167:	.word Lv37
Lp1168:	.word Lv38
Lp1171:	.word Lv36
Lp1172:	.word Lv32
Lp1174:	.word Lv35
Lp1175:	.word 183
Lp1176:	.word Lv33
Lp1177:	.word Lv34
Lp1178:	.word _5MON_P
Lp1180:	.word Lv112
Lp1181:	.word Lt188
Lp1182:	.word Lt189
Lp1183:	.word _5UTBY
Lp1184:	.word _5LEAV
Lt188:
	.word 0x414c
	.word 0x3433
Lt189:
	.word 0x2457
	.word 0x4152
	.word 0x4e49
	.word 0x4e47
	.word 0x3a20
	.word 0x6361
	.word 0x6e6e
	.word 0x6f74
	.word 0x2073
	.word 0x6c65
	.word 0x6570
	.word 0x202d
	.word 0x2074
	.word 0x6869
	.word 0x7320
	.word 0x636c
	.word 0x6965
	.word 0x6e74
	.word 0x2053
	.word 0x5049
	.word 0x4e53
	.word 0x2400
Lr168:			# DRAINPORT
Ll811:
	copy ad1 sl dx
	jpl i Lp1185
	.word 4
	stz ,b -121
Ll795:
	ldx ,b -126
	stz ,x 6
	lda i Lp1186
	sta ,x 7
	jpl i Lp1187
	jpl i Lp1188
	sta ,b -119
	ldx ,b -126
	lda ,x 8
	sta i Lp1189
	lda ,x 9
	sta i Lp1190
	lda ,x 10
	sta ,b -122
	lda ,x 11
	sta i Lp1191
	lda ,b -119
	sta i Lp1192
	jaz Ll812
	sat 1
	skp da gre st
	jmp i Lp1194
	sat 6
	skp dt gre sa
	jmp i Lp1194
Ll812:
	lda ,b -121
	aaa 1
	sta ,b -121
	ldt i Lp1195
	skp dt gre sa
	jmp i Lp1194
	stz ,x 6
	lda ,b -122
	sta ,x 7
	jpl i Lp1196
	jpl i Lp1188
	sta ,b -119
	ldx ,b -126
	lda ,x 8
	sta i Lp1189
	ldd ,x 9
	std i Lp1197
	lda ,x 11
	sta i Lp1191
	lda ,b -119
	sta i Lp1192
	lda i Lp1191
	sta i Lp1198
	ldt i Lp1199
	skp dt lst sa
	jmp Ll798
	copy st da
	sta i Lp1198
Ll798:
Ll797:
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp1201
	radd st da
	sta ,x 8
	stz ,x 9
	lda i Lp1198
	sta ,x 10
	jpl i Lp1202
	jpl i Lp1188
	sta ,b -119
	ldx ,b -126
	lda ,x 11
	sta i Lp1203
	lda ,b -119
	sta i Lp1192
	sta ,b -120
	lda i Lp1189
	sat 4
	skp da eql st
	jmp Ll800
	saa 1
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1205
	stf ,x 7
	saa 39
	swap cld sa dd
	ldt Lp1206
	stf ,x 10
	jpl i Lp1207
	jpl i Lp1188
	jpl i Lp1208
	jpl i Lp1188
Ll800:
Ll799:
	ldx ,b -126
	stz ,x 6
	lda ,b -122
	sta ,x 7
	jpl i Lp1209
	jpl i Lp1188
	sta i Lp1192
	stz i Lp1210
	saa 1
	sta i Lp1211
	lda Lp1212
	swap cld sa dd
	ldt Lp1201
	ldx ,b -126
	stf ,x 6
	jpl i Lp1223
	jpl i Lp1219
	ldt i Lp1214
	skp da eql st
	jmp Ll802
	saa 1
	sta i Lp1210
	lda Lp1212
	swap cld sa dd
	ldt Lp1201
	ldx ,b -126
	stf ,x 6
	jpl i Lp1216
	jpl i Lp1219
	sta i Lp1217
	jmp Lk93
Lp1185:	.word _5ENTR
Lp1186:	.word Lv93
Lp1187:	.word _XMPFRCV
Lp1188:	.word _5ERET
Lp1189:	.word Lv98
Lp1190:	.word Lv99
Lp1191:	.word Lv100
Lp1192:	.word Lv94
Lp1194:	.word Ll796
Lp1195:	.word Lv41
Lp1196:	.word _XMPFMST
Lp1197:	.word Lv106
Lp1198:	.word Lv102
Lp1199:	.word Lv45
Lp1201:	.word Lv46
Lp1202:	.word _XMPFREA
Lp1203:	.word Lv101
Lp1205:	.word Lt190
Lp1206:	.word Lt191
Lp1207:	.word _5UTBY
Lp1208:	.word Lr99
Lp1209:	.word _XMPFREL
Lp1210:	.word Lv28
Lp1211:	.word Lv29
Lp1212:	.word 255
Lp1213:	.word _CMKIND
Lp1214:	.word _KHIST
Lp1216:	.word _HSHOUR
Lp1217:	.word Lv30
Lk93:
	lda Lp1212
	swap cld sa dd
	ldt Lp1201
	ldx ,b -126
	stf ,x 6
	jpl i Lp1218
	jpl i Lp1188
	sta i Lp1220
	lda Lp1212
	swap cld sa dd
	ldt Lp1201
	ldx ,b -126
	stf ,x 6
	jpl i Lp1221
	jpl i Lp1188
	jaf Ll804
	stz i Lp1211
Ll804:
Ll803:
Ll802:
Ll801:
	lda Lp1212
	swap cld sa dd
	ldt Lp1201
	ldx ,b -126
	stf ,x 6
	lda i Lp1203
	sta ,x 9
	copy sx da
	aaa 10
	sta ,b -126
	lda Lp1212
	swap cld sa dd
	ldt Lp1201
	ldx ,b -126
	stf ,x 6
	jpl i Lp1213
	jpl i Lp1188
	sta ,b -119
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 10
	jpl i Lp1224
	jpl i Lp1188
	sta i Lp1203
	jap Ll806
	stz i Lp1203
Ll806:
Ll805:
	lda ,b -120
	jaf Ll808
	lda i Lp1203
	skp lst sa
	jmp Ll808
	jpl i Lp1227
	jpl i Lp1188
Ll808:
Ll807:
	jmp i Lp1228
Ll796:
	lda ,b -121
	sta i Lp1229
	lda i Lp1192
	ldt Lp1230
	skp da eql st
	jmp Ll810
	saa 1
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1232
	stf ,x 7
	saa 26
	swap cld sa dd
	ldt Lp1233
	stf ,x 10
	jpl i Lp1207
	jpl i Lp1188
	stz i Lp1235
	ldd Lp1236
	std i Lp1237
	stz i Lp1238
Ll810:
Ll809:
	jpl i Lp1239
Lp1218:	.word _HSMIN
Lp1219:	.word _5ERET
Lp1220:	.word Lv31
Lp1221:	.word _HSYEAR
Lp1223:	.word _CMKIND
Lp1224:	.word _TRSTRIP
Lp1227:	.word _SHOWARR
Lp1228:	.word Ll795
Lp1229:	.word Lv39
Lp1230:	.word 16933
Lp1232:	.word Lt192
Lp1233:	.word Lt193
Lp1235:	.word Lv108
Lp1236:	.word 0
	.word 0
Lp1237:	.word Lv107
Lp1238:	.word Lv114
Lp1239:	.word _5LEAV
Lt190:
	.word 0x414c
	.word 0x3430
Lt191:
	.word 0x7468
	.word 0x6174
	.word 0x206d
	.word 0x6573
	.word 0x7361
	.word 0x6765
	.word 0x2063
	.word 0x616d
	.word 0x6520
	.word 0x4241
	.word 0x434b
	.word 0x202d
	.word 0x2075
	.word 0x6e64
	.word 0x656c
	.word 0x6976
	.word 0x6572
	.word 0x6162
	.word 0x6c65
	.word 0x2e24
Lt192:
	.word 0x414c
	.word 0x3237
Lt193:
	.word 0x584d
	.word 0x5347
	.word 0x2068
	.word 0x6173
	.word 0x2073
	.word 0x746f
	.word 0x7070
	.word 0x6564
	.word 0x202d
	.word 0x206c
	.word 0x6561
	.word 0x7669
	.word 0x6e67
	.word 0x2400
Lr169:			# CMDIS
Ll827:
	copy ad1 sl dx
	jpl i Lp1240
	.word 8
	lda ,b -120
	aaa 1
	sta ,b -115
	aaa 1
	copy sa dt
	lda i Lp1241
	skp da lst st
	jmp Ll814
	saa 0
	jpl i Lp1243
Ll814:
Ll813:
	saa 1
	sta ,b -118
	ldt ,b -115
	skp dt gre sa
	jmp Ll818
Ll817:
	ldx ,b -118
	ldt Lp1245
	lbyt
	sta ,b -117
	sat 97
	skp da gre st
	jmp Ll820
	sat 122
	skp dt gre sa
	jmp Ll820
	aaa -32
	sta ,b -117
Ll820:
Ll819:
	aax -1
	ldt ,b -122
	lbyt
	sta ,b -116
	copy sa dt
	lda ,b -117
	skp da ueq st
	jmp Ll822
	saa 0
	jpl i Lp1243
Ll822:
Ll821:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -115
	skp dx eql st
	jmp Ll817
Ll818:
Ll815:
Ll816:
	lda ,b -115
	aaa 1
	copy sa dt
	lda i Lp1241
	skp da eql st
	jmp Ll824
	saa 1
	jpl i Lp1243
Ll824:
Ll823:
	ldx ,b -115
	aax 1
	ldt Lp1245
	lbyt
	sat 32
	skp da eql st
	jmp Ll826
	saa 1
	jpl i Lp1243
Ll826:
Ll825:
	saa 0
	jpl i Lp1243
Lp1240:	.word _5ENTR
Lp1241:	.word Lv103
Lp1243:	.word _5LEAV
Lp1245:	.word Lv50
Lr170:			# HANDLECOMMAND
Ll916:
	copy ad1 sl dx
	jpl i Lp1250
	.word 8
	saa 3
	swap cld sa dd
	ldt Lp1251
	ldx ,b -126
	stf ,x 6
	jpl i Lp1252
	jpl i Lp1253
	sat 1
	skp da eql st
	jmp i Lp1254
	lda i Lp1255
	jaz Ll831
	jpl i Lp1257
	jpl i Lp1253
	jpl i Lp1258
	jpl i Lp1253
	jpl i Lp1259
	jpl i Lp1253
	jpl i Lp1260
Ll831:
Ll830:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1261
	stf ,x 7
	saa 14
	swap cld sa dd
	ldt Lp1262
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1264
	stf ,x 7
	saa 10
	swap cld sa dd
	ldt Lp1265
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	jpl i Lp1266
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1267
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1268
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1269
	stf ,x 7
	saa 46
	swap cld sa dd
	ldt Lp1270
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1271
	stf ,x 7
	saa 37
	swap cld sa dd
	ldt Lp1272
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1273
	stf ,x 7
	saa 36
	swap cld sa dd
	ldt Lp1274
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1275
	stf ,x 7
	saa 44
	swap cld sa dd
	ldt Lp1276
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1277
	stf ,x 7
	saa 46
	swap cld sa dd
	jmp Lk96
Lp1250:	.word _5ENTR
Lp1251:	.word Lt194
Lp1252:	.word Lr169
Lp1253:	.word _5ERET
Lp1254:	.word Ll829
Lp1255:	.word Lv159
Lp1257:	.word Lr153
Lp1258:	.word Lr154
Lp1259:	.word Lr115
Lp1260:	.word _5LEAV
Lp1261:	.word Lt195
Lp1262:	.word Lt196
Lp1263:	.word _5UTBY
Lp1264:	.word Lt197
Lp1265:	.word Lt198
Lp1266:	.word Lr108
Lp1267:	.word Lt199
Lp1268:	.word Lt200
Lp1269:	.word Lt201
Lp1270:	.word Lt202
Lp1271:	.word Lt203
Lp1272:	.word Lt204
Lp1273:	.word Lt205
Lp1274:	.word Lt206
Lp1275:	.word Lt207
Lp1276:	.word Lt208
Lp1277:	.word Lt209
Lk96:
	ldt Lp1278
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1281
	stf ,x 7
	saa 36
	swap cld sa dd
	ldt Lp1282
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1283
	stf ,x 7
	saa 23
	swap cld sa dd
	ldt Lp1284
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1285
	stf ,x 7
	saa 46
	swap cld sa dd
	ldt Lp1286
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1287
	stf ,x 7
	saa 31
	swap cld sa dd
	ldt Lp1288
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1289
	stf ,x 7
	saa 34
	swap cld sa dd
	ldt Lp1290
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1291
	stf ,x 7
	saa 35
	swap cld sa dd
	ldt Lp1292
	stf ,x 10
	jpl i Lp1263
	jpl i Lp1253
	jpl i Lp1260
Ll829:
Ll828:
	saa 2
	swap cld sa dd
	ldt Lp1294
	ldx ,b -126
	stf ,x 6
	jpl i Lp1252
	jpl i Lp1253
	sat 1
	skp da eql st
	jmp Ll833
	saa 1
	sta i Lp1297
	lda i Lp1298
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	jpl i Lp1299
	jpl i Lp1253
	sta ,b -119
	ldx ,b -126
	sta ,x 6
	jpl i Lp1300
	jpl i Lp1280
	jpl i Lp1260
Ll833:
Ll832:
	saa 3
	swap cld sa dd
	ldt Lp1301
	ldx ,b -126
	stf ,x 6
	jpl i Lp1295
	jpl i Lp1280
	sat 1
	skp da eql st
	jmp Ll835
	lda i Lp1303
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	jpl i Lp1299
	jpl i Lp1280
	sta ,b -119
	jmp Lk97
Lp1278:	.word Lt210
Lp1280:	.word _5ERET
Lp1281:	.word Lt211
Lp1282:	.word Lt212
Lp1283:	.word Lt213
Lp1284:	.word Lt214
Lp1285:	.word Lt215
Lp1286:	.word Lt216
Lp1287:	.word Lt217
Lp1288:	.word Lt218
Lp1289:	.word Lt219
Lp1290:	.word Lt220
Lp1291:	.word Lt221
Lp1292:	.word Lt222
Lp1294:	.word Lt223
Lp1295:	.word Lr169
Lp1297:	.word Lv170
Lp1298:	.word _KWHO
Lp1299:	.word Lr95
Lp1300:	.word Lr112
Lp1301:	.word Lt224
Lp1303:	.word _KROOMS
Lk97:
	ldx ,b -126
	sta ,x 6
	jpl i Lp1300
	jpl i Lp1280
	jpl i Lp1306
Ll835:
Ll834:
	saa 2
	swap cld sa dd
	ldt Lp1307
	ldx ,b -126
	stf ,x 6
	jpl i Lp1295
	jpl i Lp1280
	sat 1
	skp da eql st
	jmp Ll837
	lda i Lp1310
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	jpl i Lp1299
	jpl i Lp1280
	sta ,b -119
	ldx ,b -126
	sta ,x 6
	jpl i Lp1300
	jpl i Lp1280
	jpl i Lp1306
Ll837:
Ll836:
	saa 4
	swap cld sa dd
	ldt Lp1312
	ldx ,b -126
	stf ,x 6
	jpl i Lp1295
	jpl i Lp1280
	sat 1
	skp da eql st
	jmp Ll839
	lda i Lp1314
	jaf Ll841
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1316
	stf ,x 7
	saa 33
	swap cld sa dd
	ldt Lp1317
	stf ,x 10
	jpl i Lp1318
	jpl i Lp1280
	jpl i Lp1306
Ll841:
Ll840:
	saa 7
	sta ,b -122
	lda i Lp1319
	sub ,b -122
	sta ,b -121
	sat 1
	skp da lst st
	jmp Ll843
	saa 1
	sta i Lp1321
	lda i Lp1322
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	jpl i Lp1299
	jpl i Lp1280
	sta ,b -119
	ldx ,b -126
	sta ,x 6
	jpl i Lp1300
	jpl i Lp1280
	jpl i Lp1306
Ll843:
Ll842:
	lda ,b -121
	ldt i Lp1323
	skp dt lst sa
	jmp Ll845
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1325
	stf ,x 7
	saa 31
	swap cld sa dd
	ldt Lp1326
	stf ,x 10
	jpl i Lp1318
	jpl i Lp1280
	jpl i Lp1306
Ll845:
Ll844:
	lda i Lp1322
	ldx ,b -126
	sta ,x 6
	lda ,b -122
	sta ,x 7
	lda ,b -121
	sta ,x 8
	jpl i Lp1327
	jpl i Lp1280
	sta ,b -119
	ldx ,b -126
	sta ,x 6
	jpl i Lp1300
	jpl i Lp1280
	jpl i Lp1306
Ll839:
Ll838:
	saa 3
	swap cld sa dd
	ldt Lp1328
	ldx ,b -126
	stf ,x 6
	jpl i Lp1295
	jpl i Lp1305
	sat 1
	skp da eql st
	jmp Ll847
	saa 6
	sta ,b -122
	lda i Lp1319
	sub ,b -122
	sta ,b -121
	sat 1
	jmp Lk98
Lp1305:	.word _5ERET
Lp1306:	.word _5LEAV
Lp1307:	.word Lt225
Lp1310:	.word _KMAP
Lp1312:	.word Lt226
Lp1314:	.word Lv108
Lp1316:	.word Lt227
Lp1317:	.word Lt228
Lp1318:	.word _5UTBY
Lp1319:	.word Lv103
Lp1321:	.word Lv171
Lp1322:	.word _KTOPIC
Lp1323:	.word Lv48
Lp1325:	.word Lt229
Lp1326:	.word Lt230
Lp1327:	.word Lr96
Lp1328:	.word Lt231
Lk98:
	skp da lst st
	jmp Ll849
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1331
	stf ,x 7
	saa 23
	swap cld sa dd
	ldt Lp1332
	stf ,x 10
	jpl i Lp1318
	jpl i Lp1305
	jpl i Lp1306
Ll849:
Ll848:
	lda ,b -121
	ldt i Lp1336
	skp dt lst sa
	jmp Ll851
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1338
	stf ,x 7
	saa 26
	swap cld sa dd
	ldt Lp1339
	stf ,x 10
	jpl i Lp1318
	jpl i Lp1305
	jpl i Lp1306
Ll851:
Ll850:
	lda i Lp1314
	jaz Ll853
	lda i Lp1341
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	jpl i Lp1342
	jpl i Lp1305
	sta ,b -119
	ldx ,b -126
	sta ,x 6
	jpl i Lp1343
	jpl i Lp1305
Ll853:
Ll852:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1344
	jpl i Lp1305
	stz i Lp1314
	ldd Lp1345
	std i Lp1346
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1347
	stf ,x 7
	saa 7
	swap cld sa dd
	ldt Lp1348
	stf ,x 10
	jpl i Lp1318
	jpl i Lp1305
	jpl i Lp1349
	jpl i Lp1305
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1350
	stf ,x 7
	saa 3
	swap cld sa dd
	ldt Lp1351
	stf ,x 10
	jpl i Lp1318
	jpl i Lp1305
	jpl i Lp1352
	jpl i Lp1305
	jpl i Lp1306
Ll847:
Ll846:
	saa 3
	swap cld sa dd
	ldt Lp1353
	ldx ,b -126
	stf ,x 6
	jpl i Lp1354
	jpl i Lp1305
	sat 1
	skp da eql st
	jmp Ll855
	saa 6
	sta ,b -122
	lda i Lp1319
	sub ,b -122
	sta ,b -121
	sat 1
	skp da lst st
	jmp Ll857
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1357
	stf ,x 7
	saa 18
	swap cld sa dd
	ldt Lp1358
	stf ,x 10
	jpl i Lp1318
	jpl i Lp1334
	jpl i Lp1335
Ll857:
Ll856:
	lda ,b -121
	ldt i Lp1336
	jmp Lk99
Lp1331:	.word Lt232
Lp1332:	.word Lt233
Lp1334:	.word _5ERET
Lp1335:	.word _5LEAV
Lp1336:	.word Lv47
Lp1338:	.word Lt234
Lp1339:	.word Lt235
Lp1341:	.word _KLEAVE
Lp1342:	.word Lr95
Lp1343:	.word Lr112
Lp1344:	.word Lr106
Lp1345:	.word 0
	.word 0
Lp1346:	.word Lv107
Lp1347:	.word Lt236
Lp1348:	.word Lt237
Lp1349:	.word Lr108
Lp1350:	.word Lt238
Lp1351:	.word Lt239
Lp1352:	.word Lr111
Lp1353:	.word Lt240
Lp1354:	.word Lr169
Lp1357:	.word Lt241
Lp1358:	.word Lt242
Lk99:
	skp dt lst sa
	jmp Ll859
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1360
	stf ,x 7
	saa 21
	swap cld sa dd
	ldt Lp1361
	stf ,x 10
	jpl i Lp1362
	jpl i Lp1334
	jpl i Lp1335
Ll859:
Ll858:
	saa 1
	sta i Lp1365
	jpl i Lp1366
	jpl i Lp1334
	lda i Lp1367
	jaf Ll861
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1369
	jpl i Lp1334
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1370
	stf ,x 7
	saa 6
	swap cld sa dd
	ldt Lp1371
	stf ,x 10
	jpl i Lp1362
	jpl i Lp1334
	jpl i Lp1372
	jpl i Lp1334
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1373
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1374
	stf ,x 10
	jpl i Lp1362
	jpl i Lp1334
	jpl i Lp1352
	jpl i Lp1334
	jpl i Lp1335
Ll861:
Ll860:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1376
	jpl i Lp1334
	sta ,b -119
	ldx ,b -126
	sta ,x 6
	jpl i Lp1343
	jpl i Lp1334
	jpl i Lp1335
Ll855:
Ll854:
	saa 0
	swap cld sa dd
	ldt Lp1378
	ldx ,b -126
	stf ,x 6
	jpl i Lp1354
	jpl i Lp1334
	sat 1
	skp da ueq st
	jmp Ll917
	saa 5
	swap cld sa dd
	ldt Lp1381
	ldx ,b -126
	stf ,x 6
	jpl i Lp1354
	jpl i Lp1334
	sat 1
	skp da eql st
	jmp Ll863
Ll917:
	lda i Lp1383
	jaf Ll865
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1385
	stf ,x 7
	saa 30
	swap cld sa dd
	ldt Lp1386
	stf ,x 10
	jpl i Lp1362
	jpl i Lp1363
	jpl i Lp1364
Ll865:
Ll864:
	lda i Lp1387
	sat 3
	skp da lst st
	jmp Ll867
	jpl i Lp1389
	jpl i Lp1363
	jpl i Lp1364
Ll867:
Ll866:
	ldx i Lp1387
	aax -1
	ldt Lp1390
	lbyt
	aaa -48
	sta ,b -122
	sat 1
	jmp Lk100
Lp1360:	.word Lt243
Lp1361:	.word Lt244
Lp1362:	.word _5UTBY
Lp1363:	.word _5ERET
Lp1364:	.word _5LEAV
Lp1365:	.word Lv111
Lp1366:	.word Lr168
Lp1367:	.word Lv108
Lp1369:	.word Lr109
Lp1370:	.word Lt245
Lp1371:	.word Lt246
Lp1372:	.word Lr110
Lp1373:	.word Lt247
Lp1374:	.word Lt248
Lp1376:	.word Lr98
Lp1378:	.word Lt249
Lp1381:	.word Lt250
Lp1383:	.word Lv159
Lp1385:	.word Lt251
Lp1386:	.word Lt252
Lp1387:	.word Lv103
Lp1389:	.word Lr141
Lp1390:	.word Lv50
Lk100:
	skp da lst st
	jmp Ll869
	jpl i Lp1389
	jpl i Lp1363
	jpl i Lp1364
Ll869:
Ll868:
	lda ,b -122
	sat 4
	skp dt lst sa
	jmp Ll871
	jpl i Lp1389
	jpl i Lp1363
	jpl i Lp1364
Ll871:
Ll870:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp1396
	jpl i Lp1363
	jpl i Lp1364
Ll863:
Ll862:
	saa 4
	swap cld sa dd
	ldt Lp1397
	ldx ,b -126
	stf ,x 6
	jpl i Lp1398
	jpl i Lp1363
	sat 1
	skp da eql st
	jmp Ll873
	lda i Lp1400
	sat 1
	skp da eql st
	jmp Ll875
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1402
	stf ,x 7
	saa 26
	swap cld sa dd
	ldt Lp1403
	stf ,x 10
	jpl i Lp1362
	jpl i Lp1363
	jpl i Lp1364
Ll875:
Ll874:
	ldx i Lp1400
	stz ,x i Lp1405
	stz ,x i Lp1406
	stz ,x i Lp1407
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp1396
	jpl i Lp1363
	lda i Lp1383
	jaz Ll877
	jpl i Lp1409
	jpl i Lp1363
	jpl i Lp1410
	jpl i Lp1363
	jpl i Lp1411
	jpl i Lp1363
Ll877:
Ll876:
	jpl i Lp1364
Ll873:
Ll872:
	saa 3
	swap cld sa dd
	ldt Lp1412
	ldx ,b -126
	stf ,x 6
	jpl i Lp1398
	jpl i Lp1363
	sat 1
	skp da eql st
	jmp i Lp1413
	lda i Lp1367
	jaf Ll881
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1415
	stf ,x 7
	saa 33
	swap cld sa dd
	ldt Lp1416
	stf ,x 10
	jpl i Lp1362
	jpl i Lp1363
	jpl i Lp1364
Ll881:
Ll880:
	saa 6
	sta ,b -122
	lda i Lp1387
	sub ,b -122
	sta ,b -121
	sat 1
	skp da lst st
	jmp Ll883
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1418
	stf ,x 7
	saa 37
	swap cld sa dd
	ldt Lp1419
	stf ,x 10
	jpl i Lp1404
	jpl i Lp1393
	jpl i Lp1394
Ll883:
Ll882:
	saa -1
	sta ,b -118
	stz ,b -120
	lda ,b -121
	aaa -1
	sta ,b -117
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll887
Ll886:
	lda ,b -118
	jmp Lk101
Lp1393:	.word _5ERET
Lp1394:	.word _5LEAV
Lp1396:	.word Lr140
Lp1397:	.word Lt253
Lp1398:	.word Lr169
Lp1400:	.word Lv130
Lp1402:	.word Lt254
Lp1403:	.word Lt255
Lp1404:	.word _5UTBY
Lp1405:	.word Lv125
Lp1406:	.word Lv121
Lp1407:	.word Lv129
Lp1409:	.word Lr137
Lp1410:	.word Lr136
Lp1411:	.word Lr115
Lp1412:	.word Lt256
Lp1413:	.word Ll879
Lp1415:	.word Lt257
Lp1416:	.word Lt258
Lp1418:	.word Lt259
Lp1419:	.word Lt260
Lk101:
	jap Ll889
	lda ,b -122
	add ,b -120
	copy sa dx
	ldt Lp1422
	lbyt
	sax 0
	ldt Lp1423
	sta ,b -116
	lbyt
	copy sa dt
	lda ,b -116
	skp da eql st
	jmp Ll891
	lda ,b -120
	sta ,b -118
Ll891:
Ll890:
Ll889:
Ll888:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -117
	skp dx eql st
	jmp Ll886
Ll887:
Ll884:
Ll885:
	lda ,b -118
	sat 1
	skp da lst st
	jmp Ll893
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1426
	stf ,x 7
	saa 30
	swap cld sa dd
	ldt Lp1427
	stf ,x 10
	jpl i Lp1404
	jpl i Lp1393
	jpl i Lp1394
Ll893:
Ll892:
	lda ,b -121
	sub ,b -118
	aaa -1
	sat 1
	skp da lst st
	jmp Ll895
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1432
	stf ,x 7
	saa 22
	swap cld sa dd
	ldt Lp1433
	stf ,x 10
	jpl i Lp1404
	jpl i Lp1393
	jpl i Lp1394
Ll895:
Ll894:
	stz ,b -120
	lda ,b -118
	aaa -1
	sta ,b -116
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll899
Ll898:
	lda ,b -122
	add ,b -120
	copy sa dx
	ldt Lp1422
	lbyt
	sax 0
	ldt Lp1435
	sta ,b -115
	lbyt
	copy sa dt
	lda ,b -115
	skp da eql st
	jmp Ll901
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1437
	stf ,x 7
	saa 32
	swap cld sa dd
	ldt Lp1438
	stf ,x 10
	jpl i Lp1404
	jpl i Lp1393
	jpl i Lp1394
Ll901:
Ll900:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -116
	skp dx eql st
	jmp Ll898
Ll899:
Ll896:
Ll897:
	lda ,b -121
	sub ,b -118
	aaa -1
	sta i Lp1439
	sat 76
	skp dt lst sa
	jmp Ll903
	saa 76
	sta i Lp1439
Ll903:
Ll902:
	saa 1
	sta ,b -120
	ldt i Lp1439
	skp dt gre sa
	jmp Ll907
Ll906:
	lda ,b -122
	add ,b -118
	add ,b -120
	ldx ,b -120
	aax -1
	stx ,b -115
	copy sa dx
	ldt Lp1422
	lbyt
	jmp Lk102
Lp1422:	.word Lv50
Lp1423:	.word Lv52
Lp1426:	.word Lt261
Lp1427:	.word Lt262
Lp1432:	.word Lt263
Lp1433:	.word Lt264
Lp1435:	.word Lv53
Lp1437:	.word Lt265
Lp1438:	.word Lt266
Lp1439:	.word Lv135
Lk102:
	ldx ,b -115
	ldt Lp1442
	sbyt
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp1439
	skp dx eql st
	jmp Ll906
Ll907:
Ll904:
Ll905:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	lda ,b -121
	sub ,b -118
	aaa -1
	sta ,x 8
	jpl i Lp1443
	jpl i Lp1444
	sta ,b -119
	ldx ,b -126
	sta ,x 6
	jpl i Lp1445
	jpl i Lp1444
	jpl i Lp1446
Ll879:
Ll878:
	saa 4
	swap cld sa dd
	ldt Lp1447
	ldx ,b -126
	stf ,x 6
	jpl i Lp1448
	jpl i Lp1444
	sat 1
	skp da eql st
	jmp Ll909
	lda i Lp1450
	jaf Ll911
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1452
	stf ,x 7
	saa 19
	swap cld sa dd
	ldt Lp1453
	stf ,x 10
	jpl i Lp1467
	jpl i Lp1468
	jpl i Lp1469
Ll911:
Ll910:
	lda i Lp1455
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	jpl i Lp1456
	jpl i Lp1468
	sta ,b -119
	ldx ,b -126
	sta ,x 6
	jpl i Lp1445
	jpl i Lp1468
	stz i Lp1450
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1457
	stf ,x 7
	saa 13
	swap cld sa dd
	ldt Lp1458
	stf ,x 10
	jpl i Lp1467
	jpl i Lp1468
	jpl i Lp1469
Ll909:
Ll908:
	saa 3
	swap cld sa dd
	ldt Lp1459
	ldx ,b -126
	stf ,x 6
	jpl i Lp1448
	jpl i Lp1468
	sat 1
	skp da ueq st
	jmp Ll918
	saa 3
	swap cld sa dd
	ldt Lp1461
	ldx ,b -126
	stf ,x 6
	jpl i Lp1448
	jpl i Lp1468
	sat 1
	skp da eql st
	jmp Ll913
Ll918:
	lda i Lp1450
	jaz Ll915
	lda i Lp1455
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	jpl i Lp1456
	jpl i Lp1468
	sta ,b -119
	ldx ,b -126
	sta ,x 6
	jpl i Lp1445
	jpl i Lp1468
Ll915:
Ll914:
	stz i Lp1464
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1465
	stf ,x 7
	saa 3
	swap cld sa dd
	ldt Lp1466
	stf ,x 10
	jmp Lk103
Lp1442:	.word Lv134
Lp1443:	.word Lr97
Lp1444:	.word _5ERET
Lp1445:	.word Lr112
Lp1446:	.word _5LEAV
Lp1447:	.word Lt267
Lp1448:	.word Lr169
Lp1450:	.word Lv108
Lp1452:	.word Lt268
Lp1453:	.word Lt269
Lp1454:	.word _5UTBY
Lp1455:	.word _KLEAVE
Lp1456:	.word Lr95
Lp1457:	.word Lt270
Lp1458:	.word Lt271
Lp1459:	.word Lt272
Lp1461:	.word Lt273
Lp1464:	.word Lv114
Lp1465:	.word Lt274
Lp1466:	.word Lt275
Lk103:
	jpl i Lp1454
	jpl i Lp1444
	jpl i Lp1446
Ll913:
Ll912:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1470
	stf ,x 7
	saa 27
	swap cld sa dd
	ldt Lp1471
	stf ,x 10
	jpl i Lp1454
	jpl i Lp1444
	jpl i Lp1446
Lp1467:	.word _5UTBY
Lp1468:	.word _5ERET
Lp1469:	.word _5LEAV
Lp1470:	.word Lt276
Lp1471:	.word Lt277
Lt194:
	.word 0x4845
	.word 0x4c50
Lt195:
	.word 0x414c
	.word 0x3135
Lt196:
	.word 0x4348
	.word 0x4154
	.word 0x2063
	.word 0x6f6d
	.word 0x6d61
	.word 0x6e64
	.word 0x733a
	.word 0x2400
Lt197:
	.word 0x414c
	.word 0x3131
Lt198:
	.word 0x796f
	.word 0x7520
	.word 0x6172
	.word 0x6520
	.word 0x696e
	.word 0x2000
Lt199:
	.word 0x414c
	.word 0x3100
Lt200:
	.word 0x2400
Lt201:
	.word 0x414c
	.word 0x3437
Lt202:
	.word 0x2020
	.word 0x2f6a
	.word 0x6f69
	.word 0x6e20
	.word 0x3c72
	.word 0x6f6f
	.word 0x6d3e
	.word 0x2020
	.word 0x206a
	.word 0x6f69
	.word 0x6e20
	.word 0x616e
	.word 0x6f74
	.word 0x6865
	.word 0x7220
	.word 0x726f
	.word 0x6f6d
	.word 0x2c20
	.word 0x7368
	.word 0x6f72
	.word 0x7420
	.word 0x6e61
	.word 0x6d65
	.word 0x2400
Lt203:
	.word 0x414c
	.word 0x3338
Lt204:
	.word 0x2020
	.word 0x2f6e
	.word 0x6963
	.word 0x6b20
	.word 0x3c6e
	.word 0x616d
	.word 0x653e
	.word 0x2020
	.word 0x2063
	.word 0x6861
	.word 0x6e67
	.word 0x6520
	.word 0x796f
	.word 0x7572
	.word 0x206e
	.word 0x6963
	.word 0x6b6e
	.word 0x616d
	.word 0x6524
Lt205:
	.word 0x414c
	.word 0x3337
Lt206:
	.word 0x2020
	.word 0x2f77
	.word 0x686f
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2077
	.word 0x686f
	.word 0x2069
	.word 0x7320
	.word 0x696e
	.word 0x2074
	.word 0x6869
	.word 0x7320
	.word 0x726f
	.word 0x6f6d
	.word 0x2400
Lt207:
	.word 0x414c
	.word 0x3435
Lt208:
	.word 0x2020
	.word 0x2f6c
	.word 0x6973
	.word 0x7420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2072
	.word 0x6f6f
	.word 0x6d73
	.word 0x2c20
	.word 0x616e
	.word 0x6420
	.word 0x686f
	.word 0x7720
	.word 0x6d61
	.word 0x6e79
	.word 0x2069
	.word 0x6e20
	.word 0x6561
	.word 0x6368
	.word 0x2400
Lt209:
	.word 0x414c
	.word 0x3437
Lt210:
	.word 0x2020
	.word 0x2f6d
	.word 0x6170
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2074
	.word 0x6865
	.word 0x206d
	.word 0x6163
	.word 0x6869
	.word 0x6e65
	.word 0x7320
	.word 0x616e
	.word 0x6420
	.word 0x7468
	.word 0x6569
	.word 0x7220
	.word 0x7472
	.word 0x756e
	.word 0x6b73
	.word 0x2400
Lt211:
	.word 0x414c
	.word 0x3337
Lt212:
	.word 0x2020
	.word 0x2f74
	.word 0x6f70
	.word 0x6963
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2073
	.word 0x686f
	.word 0x7720
	.word 0x7468
	.word 0x6520
	.word 0x726f
	.word 0x6f6d
	.word 0x2074
	.word 0x6f70
	.word 0x6963
	.word 0x2400
Lt213:
	.word 0x414c
	.word 0x3234
Lt214:
	.word 0x2020
	.word 0x2f74
	.word 0x6f70
	.word 0x6963
	.word 0x203c
	.word 0x7465
	.word 0x7874
	.word 0x3e20
	.word 0x2073
	.word 0x6574
	.word 0x2069
	.word 0x7424
Lt215:
	.word 0x414c
Lt216:
	.word 0x2020
	.word 0x2f74
	.word 0x656c
	.word 0x6c20
	.word 0x3c6e
	.word 0x616d
	.word 0x653e
	.word 0x203c
	.word 0x7465
	.word 0x7874
	.word 0x3e20
	.word 0x2061
	.word 0x206d
	.word 0x6573
	.word 0x7361
	.word 0x6765
	.word 0x2074
	.word 0x6f20
	.word 0x6f6e
	.word 0x6520
	.word 0x7065
	.word 0x7273
	.word 0x6f6e
	.word 0x2400
Lt217:
	.word 0x414c
	.word 0x3332
Lt218:
	.word 0x2020
	.word 0x2f6c
	.word 0x6561
	.word 0x7665
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x206c
	.word 0x6561
	.word 0x7665
	.word 0x2074
	.word 0x6865
	.word 0x2072
	.word 0x6f6f
	.word 0x6d24
Lt219:
	.word 0x414c
Lt220:
	.word 0x2020
	.word 0x2f65
	.word 0x7869
	.word 0x7420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2045
	.word 0x7869
	.word 0x7420
	.word 0x6368
	.word 0x6174
	.word 0x2070
	.word 0x726f
	.word 0x6772
	.word 0x616d
	.word 0x2400
Lt221:
	.word 0x414c
	.word 0x3336
Lt222:
	.word 0x2020
	.word 0x616e
	.word 0x7974
	.word 0x6869
	.word 0x6e67
	.word 0x2065
	.word 0x6c73
	.word 0x6520
	.word 0x6973
	.word 0x2073
	.word 0x6169
	.word 0x6420
	.word 0x746f
	.word 0x2074
	.word 0x6865
	.word 0x2072
	.word 0x6f6f
	.word 0x6d24
Lt223:
	.word 0x5748
	.word 0x4f00
Lt224:
	.word 0x4c49
	.word 0x5354
Lt225:
	.word 0x4d41
	.word 0x5000
Lt226:
	.word 0x544f
	.word 0x5049
	.word 0x4300
Lt227:
	.word 0x414c
	.word 0x3334
Lt228:
	.word 0x6e6f
	.word 0x7420
	.word 0x696e
	.word 0x2061
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x7965
	.word 0x7420
	.word 0x2d20
	.word 0x7761
	.word 0x6974
	.word 0x206f
	.word 0x7220
	.word 0x2f6a
	.word 0x6f69
	.word 0x6e24
Lt229:
	.word 0x414c
	.word 0x3332
Lt230:
	.word 0x7468
	.word 0x6174
	.word 0x2074
	.word 0x6f70
	.word 0x6963
	.word 0x2069
	.word 0x7320
	.word 0x746f
	.word 0x6f20
	.word 0x6c6f
	.word 0x6e67
	.word 0x2028
	.word 0x6d61
	.word 0x7820
	.word 0x3634
	.word 0x2924
Lt231:
	.word 0x4a4f
	.word 0x494e
Lt232:
	.word 0x414c
	.word 0x3234
Lt233:
	.word 0x2f6a
	.word 0x6f69
	.word 0x6e20
	.word 0x6e65
	.word 0x6564
	.word 0x7320
	.word 0x6120
	.word 0x726f
	.word 0x6f6d
	.word 0x206e
	.word 0x616d
	.word 0x6524
Lt234:
	.word 0x414c
	.word 0x3237
Lt235:
	.word 0x7468
	.word 0x6174
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x6e61
	.word 0x6d65
	.word 0x2069
	.word 0x7320
	.word 0x746f
	.word 0x6f20
	.word 0x6c6f
	.word 0x6e67
	.word 0x2400
Lt236:
	.word 0x414c
	.word 0x3800
Lt237:
	.word 0x6a6f
	.word 0x696e
	.word 0x696e
	.word 0x6720
Lt238:
	.word 0x414c
	.word 0x3400
Lt239:
	.word 0x2e2e
	.word 0x2e24
Lt240:
	.word 0x4e49
	.word 0x434b
Lt241:
	.word 0x414c
	.word 0x3139
Lt242:
	.word 0x2f6e
	.word 0x6963
	.word 0x6b20
	.word 0x6e65
	.word 0x6564
	.word 0x7320
	.word 0x6120
	.word 0x6e61
	.word 0x6d65
	.word 0x2400
Lt243:
	.word 0x414c
	.word 0x3232
Lt244:
	.word 0x7468
	.word 0x6174
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x6973
	.word 0x2074
	.word 0x6f6f
	.word 0x206c
	.word 0x6f6e
	.word 0x6724
Lt245:
	.word 0x414c
	.word 0x3700
Lt246:
	.word 0x7472
	.word 0x7969
	.word 0x6e67
	.word 0x2000
Lt247:
	.word 0x414c
	.word 0x3100
Lt248:
	.word 0x2400
Lt249:
	.word 0x5700
Lt250:
	.word 0x5749
	.word 0x4e44
	.word 0x4f57
Lt251:
	.word 0x414c
Lt252:
	.word 0x7769
	.word 0x6e64
	.word 0x6f77
	.word 0x7320
	.word 0x6e65
	.word 0x6564
	.word 0x2061
	.word 0x2073
	.word 0x6372
	.word 0x6565
	.word 0x6e20
	.word 0x7465
	.word 0x726d
	.word 0x696e
	.word 0x616c
	.word 0x2400
Lt253:
	.word 0x434c
	.word 0x4f53
	.word 0x4500
Lt254:
	.word 0x414c
Lt255:
	.word 0x7468
	.word 0x6520
	.word 0x726f
	.word 0x6f6d
	.word 0x2077
	.word 0x696e
	.word 0x646f
	.word 0x7720
	.word 0x7374
	.word 0x6179
	.word 0x7320
	.word 0x6f70
	.word 0x656e
	.word 0x2400
Lt256:
	.word 0x5445
	.word 0x4c4c
Lt257:
	.word 0x414c
	.word 0x3334
Lt258:
	.word 0x6e6f
	.word 0x7420
	.word 0x696e
	.word 0x2061
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x7965
	.word 0x7420
	.word 0x2d20
	.word 0x7761
	.word 0x6974
	.word 0x206f
	.word 0x7220
	.word 0x2f6a
	.word 0x6f69
	.word 0x6e24
Lt259:
	.word 0x414c
Lt260:
	.word 0x2f74
	.word 0x656c
	.word 0x6c20
	.word 0x4e41
	.word 0x4d45
	.word 0x2077
	.word 0x6861
	.word 0x7420
	.word 0x746f
	.word 0x2073
	.word 0x6179
	.word 0x202d
	.word 0x206f
	.word 0x7220
	.word 0x4431
	.word 0x3032
	.word 0x214e
	.word 0x414d
	.word 0x4524
Lt261:
	.word 0x414c
Lt262:
	.word 0x7768
	.word 0x6f20
	.word 0x746f
	.word 0x3f20
	.word 0x2f74
	.word 0x656c
	.word 0x6c20
	.word 0x4e41
	.word 0x4d45
	.word 0x2077
	.word 0x6861
	.word 0x7420
	.word 0x746f
	.word 0x2073
	.word 0x6179
	.word 0x2400
Lt263:
	.word 0x414c
Lt264:
	.word 0x6e6f
	.word 0x7468
	.word 0x696e
	.word 0x6720
	.word 0x746f
	.word 0x2073
	.word 0x6179
	.word 0x2074
	.word 0x6f20
	.word 0x7468
	.word 0x656d
	.word 0x2400
Lt265:
	.word 0x414c
Lt266:
	.word 0x6120
	.word 0x6e61
	.word 0x6d65
	.word 0x2063
	.word 0x616e
	.word 0x6e6f
	.word 0x7420
	.word 0x6861
	.word 0x7665
	.word 0x2061
	.word 0x2073
	.word 0x6c61
	.word 0x7368
	.word 0x2069
	.word 0x6e20
	.word 0x6974
	.word 0x2400
Lt267:
	.word 0x4c45
	.word 0x4156
	.word 0x4500
Lt268:
	.word 0x414c
	.word 0x3230
Lt269:
	.word 0x6e6f
	.word 0x7420
	.word 0x696e
	.word 0x2074
	.word 0x6865
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x7965
	.word 0x7424
Lt270:
	.word 0x414c
	.word 0x3134
Lt271:
	.word 0x6c65
	.word 0x6674
	.word 0x2074
	.word 0x6865
	.word 0x2072
	.word 0x6f6f
	.word 0x6d24
Lt272:
	.word 0x4558
	.word 0x4954
Lt273:
	.word 0x5155
	.word 0x4954
Lt274:
	.word 0x414c
	.word 0x3400
Lt275:
	.word 0x6279
	.word 0x6524
Lt276:
	.word 0x414c
	.word 0x3238
Lt277:
	.word 0x6e6f
	.word 0x2073
	.word 0x7563
	.word 0x6820
	.word 0x636f
	.word 0x6d6d
	.word 0x616e
	.word 0x6420
	.word 0x2d20
	.word 0x7472
	.word 0x7920
	.word 0x2f68
	.word 0x656c
	.word 0x7024
Lr171:			# SHOWPROMPT
Ll929:
	copy ad1 sl dx
	jpl i Lp1472
	.word 1
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1473
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1474
	stf ,x 10
	jpl i Lp1475
	jpl i Lp1476
	jpl i Lp1477
	jpl i Lp1476
	lda i Lp1478
	jaz Ll920
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1480
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1481
	stf ,x 10
	jpl i Lp1475
	jpl i Lp1476
	saa 1
	sta ,b -122
	ldt i Lp1482
	skp dt gre sa
	jmp Ll924
Ll923:
	ldx ,b -122
	aax -1
	ldt Lp1484
	lbyt
	sax 0
	ldt Lp1485
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1486
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1485
	stf ,x 10
	jpl i Lp1475
	jpl i Lp1476
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp1482
	skp dx eql st
	jmp Ll923
Ll924:
Ll921:
Ll922:
Ll920:
Ll919:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1487
	stf ,x 7
	saa 1
	swap cld sa dd
	ldt Lp1488
	stf ,x 10
	jpl i Lp1475
	jpl i Lp1476
	saa 1
	sta ,b -122
	ldt i Lp1489
	skp dt gre sa
	jmp Ll928
Ll927:
	ldx ,b -122
	aax -1
	ldt Lp1491
	lbyt
	sax 0
	ldt Lp1485
	sbyt
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1492
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1485
	stf ,x 10
	jpl i Lp1475
	jpl i Lp1476
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp1489
	skp dx eql st
	jmp Ll927
Ll928:
Ll925:
Ll926:
	jpl i Lp1493
Lp1472:	.word _5ENTR
Lp1473:	.word Lt278
Lp1474:	.word Lt279
Lp1475:	.word _5UTBY
Lp1476:	.word _5ERET
Lp1477:	.word Lr110
Lp1478:	.word Lv108
Lp1480:	.word Lt280
Lp1481:	.word Lt281
Lp1482:	.word Lv55
Lp1484:	.word Lv54
Lp1485:	.word Lv51
Lp1486:	.word Lt282
Lp1487:	.word Lt283
Lp1488:	.word Lt284
Lp1489:	.word Lv103
Lp1491:	.word Lv50
Lp1492:	.word Lt285
Lp1493:	.word _5LEAV
Lt278:
	.word 0x414c
	.word 0x3100
Lt279:
	.word 0x5b00
Lt280:
	.word 0x414c
	.word 0x3100
Lt281:
	.word 0x2f00
Lt282:
	.word 0x414c
	.word 0x3100
Lt283:
	.word 0x414c
	.word 0x3200
Lt284:
	.word 0x5d20
Lt285:
	.word 0x414c
	.word 0x3100
	.space 8
	.globl _CHATCLI
	.stabs "_CHATCLI",0x2a,0,0,0
_CHATCLI:
	sax 0
	jpl i Lp1494
	.word 7
	.word Lv42
	.word 1001
	.word 0
	.word 0
	saa 1
	sax 1
	sta ,x i Lp1495
	saa 1
	sta i Lp1496
	ldx ,b -126
	stz ,x 6
	jpl i Lp1497
	jpl i Lp1498
	sta ,b -118
	ldx ,b -126
	lda ,x 7
	sta i Lp1499
	lda ,b -118
	sta i Lp1500
	jaz Ll931
	saa 6
	swap cld sa dd
	ldt Lp1502
	stf ,x 6
	lda i Lp1500
	sta ,x 9
	jpl i Lp1503
	jpl i Lp1498
	jpl i Lp1504
Ll931:
Ll930:
	jpl i Lp1505
	jpl i Lp1498
	saa 1
	sta ,b -120
	ldt i Lp1506
	skp dt gre sa
	jmp Ll935
Ll934:
	ldx ,b -120
	aax -1
	stx ,b -118
	ldx ,b -120
	aax -1
	stx ,b -117
	ldx ,b -118
	ldt Lp1508
	lbyt
	ldx ,b -117
	ldt Lp1509
	sbyt
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp1506
	skp dx eql st
	jmp Ll934
Ll935:
Ll932:
Ll933:
	ldx ,b -126
	stz ,x 6
	lda i Lp1506
	sta ,x 7
	jpl i Lp1510
	jpl i Lp1498
	jpl i Lp1511
	jpl i Lp1498
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp1512
	jpl i Lp1498
	.word 0154760
	std i Lp1513
	saa 1
	sta i Lp1514
	ldd i Lp1513
	copy sd dt
	copy sa dl
	ldd Lp1515
	rand st dd
	rand sl da
	skp da ueq
	skp dd eql
	jmp Ll937
	stz i Lp1514
Ll937:
Ll936:
	ldd i Lp1513
	copy sd dt
	copy sa dl
	ldd Lp1517
	rand st dd
	rand sl da
	skp da ueq
	skp dd eql
	jmp Ll939
	stz i Lp1514
Ll939:
Ll938:
	lda i Lp1514
	jaz Ll941
	saa 1
	ldx ,b -126
	sta ,x 6
	saa -1
	sta ,x 7
	saa 127
	swap cld sa dd
	ldt Lp1520
	stf ,x 8
	jpl i Lp1521
	jpl i Lp1498
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp1522
	jpl i Lp1498
Ll942:
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp1523
	jpl i Lp1498
	sta ,b -119
	skp lst sa
	jmp Ll943
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk106
Lp1494:	.word _5INIT
Lp1495:	.word Lv125
Lp1496:	.word Lv130
Lp1497:	.word _XMPFOPN
Lp1498:	.word _5ERET
Lp1499:	.word Lv93
Lp1500:	.word Lv94
Lp1502:	.word Lt286
Lp1503:	.word Lr100
Lp1504:	.word _5QUIT
Lp1505:	.word Lr105
Lp1506:	.word Lv61
Lp1508:	.word Lv60
Lp1509:	.word Lv50
Lp1510:	.word Lr106
Lp1511:	.word _BLANKSC
Lp1512:	.word _MON16
Lp1513:	.word Lv156
Lp1514:	.word Lv159
Lp1515:	.word 0
	.word 16384
Lp1517:	.word 0
	.word 2048
Lp1520:	.word Lv155
Lp1521:	.word _MON3
Lp1522:	.word _MON71
Lp1523:	.word _MON66
Lk106:
	jpl i Lp1525
	jpl i Lp1498
	sta ,b -119
	jmp Ll942
Ll943:
Ll941:
Ll940:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1527
	stf ,x 7
	saa 7
	swap cld sa dd
	ldt Lp1528
	stf ,x 10
	jpl i Lp1529
	jpl i Lp1498
	jpl i Lp1530
	jpl i Lp1498
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1531
	stf ,x 7
	saa 3
	swap cld sa dd
	ldt Lp1532
	stf ,x 10
	jpl i Lp1529
	jpl i Lp1498
	jpl i Lp1533
	jpl i Lp1498
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1534
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1535
	stf ,x 10
	jpl i Lp1529
	jpl i Lp1498
	jpl i Lp1536
	jpl i Lp1498
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1537
	stf ,x 7
	saa 36
	swap cld sa dd
	ldt Lp1538
	stf ,x 10
	jpl i Lp1529
	jpl i Lp1498
	stz i Lp1539
	saa 1
	sta i Lp1540
	lda i Lp1514
	jaz Ll945
	jpl i Lp1542
	jpl i Lp1498
	jpl i Lp1543
	jpl i Lp1498
	jmp Ll944
Ll945:
	jpl i Lp1545
	jpl i Lp1498
Ll944:
	jpl i Lp1546
	jpl i Lp1498
	jpl i Lp1547
	jpl i Lp1498
	lda i Lp1514
	jaz Ll947
Ll948:
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp1523
	jpl i Lp1498
	sta ,b -119
	skp lst sa
	jmp Ll949
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp1525
	jpl i Lp1498
	sta ,b -119
	jmp Ll948
Ll949:
	stz i Lp1539
	saa 1
	sta i Lp1540
	jpl i Lp1551
	jpl i Lp1498
	jpl i Lp1543
	jpl i Lp1498
Ll947:
Ll946:
Ll950:
	jpl i Lp1552
	jpl i Lp1498
	stz i Lp1553
Ll952:
	stz i Lp1554
	jmp Ll954
Ll955:
	copy sl dx
	stx ,b -118
	sta ,b -123
	ldt i Lp1556
	skp da ueq st
	jmp Ll957
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1558
	stf ,x 7
	saa 20
	swap cld sa dd
	jmp Lk107
Lp1525:	.word _MON1
Lp1527:	.word Lt287
Lp1528:	.word Lt288
Lp1529:	.word _5UTBY
Lp1530:	.word Lr108
Lp1531:	.word Lt289
Lp1532:	.word Lt290
Lp1533:	.word Lr110
Lp1534:	.word Lt291
Lp1535:	.word Lt292
Lp1536:	.word Lr111
Lp1537:	.word Lt293
Lp1538:	.word Lt294
Lp1539:	.word Lv103
Lp1540:	.word Lv147
Lp1542:	.word Lr138
Lp1543:	.word Lr115
Lp1545:	.word Lr171
Lp1546:	.word Lr164
Lp1547:	.word Lr165
Lp1551:	.word Lr136
Lp1552:	.word Lr168
Lp1553:	.word Lv113
Lp1554:	.word Lv104
Lp1556:	.word Lv27
Lp1558:	.word Lt295
Lk107:
	ldt Lp1559
	stf ,x 10
	jpl i Lp1529
	jpl i Lp1561
Ll957:
Ll956:
	stz i Lp1562
	jmp i ,b -118
Ll954:
	stz i Lp1562
	lda i Lp1563
	jaz Ll959
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp1565
	jpl Ll955
	sta ,b -119
	skp lst sa
	jmp Ll961
	lda i Lp1567
	ldx ,b -126
	sta ,x 6
	jpl i Lp1525
	jpl Ll955
	sta i Lp1562
Ll961:
Ll960:
	jmp Ll958
Ll959:
	lda i Lp1567
	ldx ,b -126
	sta ,x 6
	jpl i Lp1525
	jpl Ll955
	sta i Lp1562
Ll958:
	lda i Lp1562
	sta i Lp1554
	and i Lp1570
	sta i Lp1554
	lda i Lp1571
	jaz Ll963
	lda i Lp1554
	jaz Ll965
	jpl i Lp1574
	jpl Ll955
	stz i Lp1554
Ll965:
Ll964:
Ll963:
Ll962:
	lda i Lp1554
	sat 23
	skp da eql st
	jmp Ll967
	lda i Lp1563
	jaz Ll969
	jpl i Lp1577
	jpl Ll955
Ll969:
Ll968:
	stz i Lp1554
Ll967:
Ll966:
	lda i Lp1554
	ldt i Lp1578
	skp da eql st
	jmp Ll971
	saa 1
	sta i Lp1553
	lda i Lp1563
	jaf Ll973
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1581
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1582
	stf ,x 10
	jpl i Lp1529
	jpl Ll955
Ll973:
Ll972:
Ll971:
Ll970:
	lda i Lp1554
	jaz Ll953
	lda i Lp1553
	jaf Ll953
	lda i Lp1563
	jaz Ll975
	lda i Lp1554
	sat 8
	skp da ueq st
	jmp Ll1022
	sat 127
	skp da eql st
	jmp Ll977
Ll1022:
	lda i Lp1539
	skp lst sa
	jmp Ll979
	aaa -1
	sta i Lp1539
	saa 1
	sta i Lp1540
Ll979:
Ll978:
Ll977:
Ll976:
Ll975:
Ll974:
	lda i Lp1554
	sat 31
	skp dt lst sa
	jmp Ll981
	sat 127
	skp da lst st
	jmp Ll981
	lda i Lp1539
	ldt i Lp1589
	skp da lst st
	jmp Ll983
	lda i Lp1554
	ldx i Lp1539
	ldt Lp1591
	sbyt
	copy ad1 sx da
	sta i Lp1539
	saa 1
	sta i Lp1540
Ll983:
Ll982:
Ll981:
Ll980:
	lda i Lp1563
	jaz Ll985
	lda i Lp1553
	jmp Lk108
Lp1559:	.word Lt296
Lp1561:	.word _5ERET
Lp1562:	.word Lv105
Lp1563:	.word Lv159
Lp1565:	.word _MON66
Lp1567:	.word Lv21
Lp1570:	.word Lv25
Lp1571:	.word Lv115
Lp1574:	.word Lr155
Lp1577:	.word Lr141
Lp1578:	.word Lv26
Lp1581:	.word Lt297
Lp1582:	.word Lt298
Lp1589:	.word Lv49
Lp1591:	.word Lv50
Lp1592:	.word Lv103
Lp1593:	.word Lv147
Lk108:
	jaf Ll987
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp1565
	jpl i Lp1597
	sta ,b -119
	skp gre sa
	jmp Ll989
	jpl i Lp1599
	jpl i Lp1597
	jpl i Lp1600
	jpl i Lp1597
Ll989:
Ll988:
Ll987:
Ll986:
Ll985:
Ll984:
	jmp i Lp1601
Ll953:
	lda i Lp1602
	jaz Ll991
	lda i Lp1592
	skp lst sa
	jmp Ll991
	sax 0
	ldt Lp1591
	lbyt
	sat 47
	skp da eql st
	jmp Ll993
	jpl i Lp1605
	jpl i Lp1597
	jmp Ll992
Ll993:
	lda i Lp1607
	jaz Ll995
	lda i Lp1609
	sat 1
	skp da eql st
	jmp Ll997
	lda i Lp1611
	ldx ,b -126
	sta ,x 6
	lda i Lp1592
	sta ,x 7
	jpl i Lp1612
	jpl i Lp1597
	sta ,b -121
	ldx ,b -126
	sta ,x 6
	jpl i Lp1613
	jpl i Lp1597
	jmp Ll996
Ll997:
	lda i Lp1592
	sta i Lp1615
	sat 76
	skp dt lst sa
	jmp Ll999
	saa 76
	sta i Lp1615
Ll999:
Ll998:
	saa 1
	sta ,b -120
	ldt i Lp1615
	skp dt gre sa
	jmp Ll1003
Ll1002:
	ldx ,b -120
	aax -1
	stx ,b -117
	ldx ,b -120
	aax -1
	stx ,b -116
	ldx ,b -117
	ldt Lp1591
	lbyt
	ldx ,b -116
	ldt Lp1618
	sbyt
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp1615
	skp dx eql st
	jmp Ll1002
Ll1003:
Ll1000:
Ll1001:
	lda i Lp1609
	ldx ,b -126
	sta ,x 6
	lda i Lp1592
	sta ,x 7
	jpl i Lp1619
	jpl i Lp1632
	sta ,b -121
	ldx ,b -126
	sta ,x 6
	jpl i Lp1613
	jpl i Lp1632
Ll996:
	jmp Ll994
Ll995:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1621
	stf ,x 7
	saa 19
	swap cld sa dd
	ldt Lp1622
	stf ,x 10
	jpl i Lp1623
	jpl i Lp1632
Ll994:
Ll992:
Ll991:
Ll990:
	lda i Lp1602
	jaz Ll1005
	stz i Lp1592
	saa 1
	sta i Lp1593
Ll1005:
Ll1004:
	lda i Lp1602
	jaf Ll1023
	lda i Lp1626
	skp lst sa
	jmp Ll1007
Ll1023:
	lda i Lp1563
	jaz Ll1009
	lda i Lp1626
	skp lst sa
	jmp Ll1011
	jmp Lk109
Lp1597:	.word Ll955
Lp1599:	.word Lr136
Lp1600:	.word Lr115
Lp1601:	.word Ll952
Lp1602:	.word Lv113
Lp1605:	.word Lr170
Lp1607:	.word Lv108
Lp1609:	.word Lv130
Lp1611:	.word _KSAY
Lp1612:	.word Lr95
Lp1613:	.word Lr112
Lp1615:	.word Lv135
Lp1618:	.word Lv134
Lp1619:	.word Lr124
Lp1621:	.word Lt299
Lp1622:	.word Lt300
Lp1623:	.word _5UTBY
Lp1626:	.word Lv39
Lp1628:	.word Lv159
Lk109:
	jpl i Lp1631
	jpl i Lp1597
	saa 23
	ldx ,b -126
	sta ,x 6
	jpl i Lp1633
	jpl i Lp1597
	jaf Ll1013
	jpl i Lp1635
	jpl i Lp1597
Ll1013:
Ll1012:
Ll1011:
Ll1010:
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp1633
	jpl i Lp1597
	jaf Ll1015
	jpl i Lp1637
	jpl i Lp1597
Ll1015:
Ll1014:
	saa 22
	ldx ,b -126
	sta ,x 6
	jpl i Lp1633
	jpl i Lp1597
	jaf Ll1017
	jpl i Lp1599
	jpl i Lp1597
Ll1017:
Ll1016:
	jpl i Lp1600
	jpl i Lp1597
	jmp Ll1008
Ll1009:
	jpl i Lp1642
	jpl i Lp1597
Ll1008:
Ll1007:
Ll1006:
	lda i Lp1626
	jaf Ll1019
	lda i Lp1644
	jaf Ll1019
	lda i Lp1602
	jaf Ll1019
	jpl i Lp1645
	jpl i Lp1597
	jmp Ll1018
Ll1019:
	stz i Lp1647
Ll1018:
	lda i Lp1648
	jaz Ll951
	jmp i Lp1650
Ll951:
	jpl i Lp1651
	jpl i Lp1597
	lda i Lp1628
	jaz Ll1021
	saa 1
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 127
	swap cld sa dd
	ldt Lp1653
	stf ,x 8
	jpl i Lp1654
	jpl i Lp1597
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp1655
	jpl i Lp1597
	jpl i Lp1656
	jpl i Lp1597
	jpl i Lp1657
	jpl i Lp1597
Ll1021:
Ll1020:
	jpl i Lp1658
Lp1631:	.word Lr134
Lp1632:	.word Ll955
Lp1633:	.word Lr131
Lp1635:	.word Lr137
Lp1637:	.word Lr135
Lp1642:	.word Lr171
Lp1644:	.word Lv103
Lp1645:	.word Lr167
Lp1647:	.word Lv37
Lp1648:	.word Lv114
Lp1650:	.word Ll950
Lp1651:	.word Lr166
Lp1653:	.word Lv155
Lp1654:	.word _MON3
Lp1655:	.word _MON72
Lp1656:	.word _BLANKSC
Lp1657:	.word _RESETSC
Lp1658:	.word _5QUIT
Lt286:
	.word 0x786d
	.word 0x7066
	.word 0x6f70
	.word 0x6e00
Lt287:
	.word 0x414c
	.word 0x3800
Lt288:
	.word 0x6a6f
	.word 0x696e
	.word 0x696e
	.word 0x6720
Lt289:
	.word 0x414c
	.word 0x3400
Lt290:
	.word 0x2061
	.word 0x7320
Lt291:
	.word 0x414c
	.word 0x3100
Lt292:
	.word 0x2400
Lt293:
	.word 0x414c
	.word 0x3337
Lt294:
	.word 0x5479
	.word 0x7065
	.word 0x202f
	.word 0x4845
	.word 0x4c50
	.word 0x2066
	.word 0x6f72
	.word 0x2068
	.word 0x656c
	.word 0x7020
	.word 0x616e
	.word 0x6420
	.word 0x636f
	.word 0x6d6d
	.word 0x616e
	.word 0x6420
	.word 0x6c69
	.word 0x7374
	.word 0x2400
Lt295:
	.word 0x414c
	.word 0x3231
Lt296:
	.word 0x7465
	.word 0x726d
	.word 0x696e
	.word 0x616c
	.word 0x2072
	.word 0x6561
	.word 0x6420
	.word 0x6661
	.word 0x696c
	.word 0x6564
	.word 0x2400
Lt297:
	.word 0x414c
	.word 0x3100
Lt298:
	.word 0x2400
Lt299:
	.word 0x414c
	.word 0x3230
Lt300:
	.word 0x6e6f
	.word 0x7420
	.word 0x696e
	.word 0x2074
	.word 0x6865
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x7965
	.word 0x7424
