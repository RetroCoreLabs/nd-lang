# module CHATSV: ND-100 code for nd100-as, written by plancc
	.text
Lv31:			# KADMSTAT
	.word 0x0020
Lv32:			# KADMREPL
	.word 0x0021
Lv33:			# KADMSTOP
	.word 0x0022
Lv34:			# KADMTRUNK
	.word 0x0023
Lv35:			# KADMUNTRNK
	.word 0x0024
Lv36:			# KADMINIT
	.word 0x0026
Lv37:			# KADMNAME
	.word 0x0027
Lv38:			# KADMTRUNKS
	.word 0x0025
Lv39:			# KADMLOCK
	.word 0x0028
Lv40:			# KADMOPEN
	.word 0x0029
Lv41:			# KADMDROP
	.word 0x002a
Lv42:			# KADMMBRS
	.word 0x002b
Lv43:			# MAXSEEN
	.word 0x0040
Lv44:			# STOPWANTED
	.word 0x0000
Lv45:			# WAITFLAGS
	.word 0x0000
	.globl _SENDFLA
_SENDFLA:
Lv46:			# SENDFLAGS
	.word 0x0000
Lv47:			# MAXSEATS
	.word 0x0010
Lv48:			# NAMELEN
	.word 0x0010
	.globl _MEMBERM
	.stabs "_MEMBERM",0xa4,0,0,-2
_MEMBERM:
Lv49:			# MEMBERMAGIC
	.space 32
Lv50:			# MAXNAMELEN
	.word 0x0010
Lv51:			# IDWIDE
	.word 0x0006
Lv52:			# LINEBREAK
	.word 0x000a
	.globl _MEMBERN
	.stabs "_MEMBERN",0xa4,0,0,-8
_MEMBERN:
Lv53:			# MEMBERNAME
	.space 129
	.globl _MEMBERL
	.stabs "_MEMBERL",0xa4,0,0,-1
_MEMBERL:
Lv54:			# MEMBERLEN
	.space 16
	.globl _MEMBERU
	.stabs "_MEMBERU",0xa4,0,0,-1
_MEMBERU:
Lv55:			# MEMBERUSED
	.space 16
Lv56:			# MEMBERDEAD
	.space 16
	.globl _MBRROOM
	.stabs "_MBRROOM",0xa4,0,0,-8
_MBRROOM:
Lv57:			# MBRROOM
	.space 129
	.globl _LENMBRR
	.stabs "_LENMBRR",0xa4,0,0,-1
_LENMBRR:
Lv58:			# LENMBRROOM
	.space 16
Lv59:			# HOMEROOM
	.word 0x4c4f
	.word 0x4242
	.word 0x5900
Lv60:			# LENHOMEROOM
	.word 0x0005
Lv61:			# MAXVERLEN
	.word 0x0008
Lv62:			# MEMBERVER
	.space 65
Lv63:			# MEMBERVERLEN
	.space 16
Lv64:			# SERVERVERSION
	.word 0x5330
	.word 0x322d
	.word 0x3133
	.word 0x3430
Lv65:			# LENSERVERVER
	.word 0x0008
Lv66:			# VERSEPBYTE
	.word 0x7c00
Lv67:			# MAXTOPICS
	.word 0x0008
Lv68:			# TOPICROOM
	.space 65
Lv69:			# TOPICRMLEN
	.space 8
Lv70:			# MAXTOPICLEN
	.word 0x0040
Lv71:			# TOPICTEXT
	.space 257
Lv72:			# TOPICTEXTLEN
	.space 8
Lv73:			# MAXHISTROOMS
	.word 0x0008
Lv74:			# HISTNEXT
	.space 8
Lv75:			# HISTDEFAULT
	.word 0x00c8
Lv76:			# MAXHISTSIZE
	.word 0x00c8
Lv77:			# HISTSIZE
	.space 8
Lv78:			# HISTPAGES
	.word 0x0000
	.word 0x0000
Lv79:			# HISTDEV
	.space 8
Lv80:			# HISTWORDS
	.word 0x0100
Lv81:			# HISTBLOCK
	.space 256
Lv82:			# HISTSTAMP
	.word 0x69f7
Lv83:			# HISTHDRNEW
	.word 0x000a
Lv84:			# HISTHDROLD
	.word 0x0003
Lv85:			# HISTCAL
	.space 7
Lv86:			# HISTNAME
	.space 11
Lv87:			# HISTUSER
	.word 0x2853
	.word 0x5953
	.word 0x5445
	.word 0x4d29
Lv88:			# LENHISTUSER
	.word 0x0008
Lv89:			# HISTSTEM
	.word 0x4348
	.word 0x4154
	.word 0x4800
Lv90:			# HISTTYPE
	.word 0x4441
	.word 0x5441
Lv91:			# DEADFOUND
	.word 0x0000
Lv92:			# BADRUNS
	.word 0x0000
Lv93:			# MAXBADRUNS
	.word 0x0014
Lv94:			# MAXNOISY
	.word 0x0005
Lv95:			# STACK
	.space 1001
Lv96:			# INBUFSIZE
	.word 0x0100
	.globl _INBUF
_INBUF:
Lv97:			# INBUF
	.space 128
Lv98:			# NAMEFLAT
	.space 8
	.globl _OUTBUF
_OUTBUF:
Lv99:			# OUTBUF
	.space 128
Lv100:			# SPACEBYTE
	.word 0x2000
Lv101:			# OPENPAREN
	.word 0x2800
Lv102:			# CLOSEPAREN
	.word 0x2900
Lv103:			# ATBYTE
	.word 0x4000
Lv104:			# DIGITZERO
	.word 0x0030
Lv105:			# ONEBYTE
	.word 0x2000
Lv106:			# SLASHBYTE
	.word 0x2f00
Lv107:			# ZEROBYTE
	.word 0x3000
Lv108:			# BANGBYTE
	.word 0x2100
Lv109:			# COLONBYTE
	.word 0x3a00
Lv110:			# QUOTEBYTE
	.word 0x2200
Lv111:			# STATUSWORD
	.word 0x5345
	.word 0x4154
	.word 0x5320
	.globl _MYPORT
_MYPORT:
Lv112:			# MYPORT
	.space 1
Lv113:			# MSGTYPE
	.space 1
Lv114:			# NEMPTYLET
	.space 1
Lv115:			# NBOUNCED
	.space 1
Lv116:			# NREFUSED
	.space 1
Lv117:			# NRELAYED
	.space 1
Lv118:			# NFORWARDED
	.space 1
Lv119:			# NFWDBAD
	.space 1
Lv120:			# NDUPES
	.space 1
Lv121:			# MYLINEID
	.space 1
Lv122:			# SEENSYS
	.space 64
Lv123:			# SEENID
	.space 64
Lv124:			# SEENAT
	.space 1
Lv125:			# SEENUSED
	.space 1
Lv126:			# ADMINPORT
	.space 1
Lv127:			# ADMNAME
	.word 0x4348
	.word 0x4154
	.word 0x2d41
	.word 0x444d
	.word 0x494e
Lv128:			# LENADMNAME
	.word 0x000a
Lv129:			# TRKNAME
	.word 0x4348
	.word 0x4154
	.word 0x2d54
	.word 0x5255
	.word 0x4e4b
Lv130:			# LENTRKNAME
	.word 0x000a
Lv131:			# TRUNKPORT
	.space 1
Lv132:			# LETTERBUF
	.space 32
Lv133:			# SYSNAME
	.space 8
Lv134:			# LENSYSNAME
	.word 0x0000
Lv135:			# PEERNAME
	.space 8
Lv136:			# DBYTE
	.word 0x4400
Lv137:			# MAXPEERS
	.word 0x0008
Lv138:			# PEERSYSTEM
	.space 8
Lv139:			# PNAME
	.space 65
Lv140:			# PNAMELEN
	.space 8
Lv141:			# PEERSTATE
	.space 8
Lv142:			# PEERHEARD
	.space 8
Lv143:			# PEERFIXED
	.space 8
Lv144:			# PEERLEARNED
	.word 0x0000
Lv145:			# PEERASKED
	.word 0x0001
Lv146:			# PEERSOPEN
	.word 0x0001
Lv147:			# PEERUNKNOWN
	.word 0x0000
Lv148:			# PEERUP
	.word 0x0001
Lv149:			# PEERDOWN
	.word 0x0002
Lv150:			# PEERDEADAFTER
	.word 0x003c
Lv151:			# PEERFIRSTWAIT
	.word 0x000f
Lv152:			# PEERMAXWAIT
	.word 0x012c
Lv153:			# PEERWAIT
	.space 8
Lv154:			# PEERCOUNT
	.space 8
Lv155:			# MAXREMOTE
	.word 0x0020
Lv156:			# RMTSYSTEM
	.space 32
Lv157:			# RMTNAME
	.space 257
Lv158:			# RMTNAMELEN
	.space 32
Lv159:			# RMTROOM
	.space 257
Lv160:			# RMTROOMLEN
	.space 32
Lv161:			# OLDUSED
	.space 32
Lv162:			# OLDNM
	.space 257
Lv163:			# OLDNMLEN
	.space 32
Lv164:			# OLDRM
	.space 257
Lv165:			# OLDRMLEN
	.space 32
Lv166:			# ANNNAME
	.space 8
Lv167:			# ANNNAMELEN
	.word 0x0000
Lv168:			# ANNROOM
	.space 8
Lv169:			# ANNROOMLEN
	.word 0x0000
Lv170:			# PEERPINGAT
	.word 0x0014
Lv171:			# PORTSOPEN
	.word 0x0000
Lv172:			# FROMADMIN
	.word 0x0000
Lv173:			# FROMTRUNK
	.word 0x0000
Lv174:			# SENDERSYSTEM
	.word 0x0000
Lv175:			# SENDERPORTNO
	.word 0x0000
Lv176:			# SENDERRTINFO
	.word 0x0000
Lv177:			# SENDEREXTRA
	.word 0x0000
Lv178:			# MYSYSTEM
	.word 0x0000
Lv179:			# DMSENT
	.word 0x0000
Lv180:			# DMBAD
	.word 0x0000
Lv181:			# DIRCOUNT
	.word 0x0000
Lv182:			# DIRLOCAL
	.word 0x0000
Lv183:			# DIRREMOTE
	.word 0x0000
Lv184:			# DIRSYSTEM
	.word 0x0000
Lv185:			# SLEEPUNITS
	.space 1
Lv186:			# SLEEPKIND
	.space 1
Lv187:			# SLEEPWHY
	.space 1
Lv188:			# LASTTICK
	.word 0x0000
	.word 0x0000
Lv189:			# NOWTICKS
	.word 0x0000
	.word 0x0000
Lv190:			# TICKUNITS
	.word 0x0000
	.word 0x0032
Lv191:			# WAKESPIN
	.word 0x0000
Lv192:			# WAKESPINMAX
	.word 0x0014
Lv193:			# DOORBELLON
	.word 0x0001
Lv194:			# WASMEMBER
	.space 1
Lv195:			# NOWMEMBER
	.space 1
Lv196:			# LETTERSERVICE
	.space 1
Lv197:			# REMOTEPORTHASH
	.space 1
Lv198:			# NBYTES
	.space 1
Lv199:			# RECEIVESTAT
	.space 1
Lv200:			# READLENGTH
	.space 1
Lv201:			# READAMOUNT
	.space 1
Lv202:			# PAYLOADAT
	.space 1
Lv203:			# WRITTENLENGTH
	.space 1
Lv204:			# RETURNSTATUS
	.space 1
Lv205:			# SENDERMAGIC
	.space 2
Lv206:			# MYMAGIC
	.word 0x0000
	.word 0x0000
Lv207:			# UNIQUENAME
	.word 0x0001
Lv208:			# LOGNAME
	.word 0x4348
	.word 0x4154
	.word 0x4c47
	.word 0x3200
Lv209:			# LOGTYPE
	.word 0x5359
	.word 0x4d42
Lv210:			# LOGAPPEND
	.word 0x0005
Lv211:			# LOGBROKEN
	.word 0x0000
Lv212:			# LOGDIGITS
	.space 5
Lv213:			# LOGMINUS
	.word 0x002d
Lv214:			# LOGCR
	.word 0x000d
Lv215:			# LOGLF
	.word 0x000a
Lv216:			# LOGFULL
	.word 0x4348
	.word 0x4154
	.word 0x4c47
	.word 0x323a
	.word 0x5359
	.word 0x4d42
Lv217:			# LENLOGFULL
	.word 0x000c
Lv218:			# SIZENAMEBUF
	.word 0x0040
Lv219:			# NAMEBUF
	.space 32
Lv220:			# BLANKBYTE
	.word 0x2000
Lv221:			# STARTADDR
	.word 0x0000
	.word 0x0000
Lv222:			# NOOFPAGES
	.word 0x0000
	.word 0x0000
Lr71:			# MAKELOG
Ll8:
	copy ad1 sl dx
	jpl i Lp0
	.word 3
	saa 1
	sta ,b -122
	ldt i Lp1
	skp dt gre sa
	jmp Ll3
Ll2:
	ldx ,b -122
	aax -1
	stx ,b -121
	sax 0
	ldt Lp3
	lbyt
	ldx ,b -121
	ldt Lp4
	sbyt
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp1
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	saa 1
	sta ,b -122
	ldt i Lp5
	skp dt gre sa
	jmp Ll7
Ll6:
	ldx ,b -122
	aax -1
	stx ,b -121
	ldx ,b -122
	aax -1
	stx ,b -120
	ldx ,b -121
	ldt Lp7
	lbyt
	ldx ,b -120
	ldt Lp4
	sbyt
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp5
	skp dx eql st
	jmp Ll6
Ll7:
Ll4:
Ll5:
	lda Lp8
	sta ,b -121
	copy sb da
	aaa -121
	ldx ,b -126
	sta ,x 6
	saa 63
	swap cld sa dd
	ldt Lp4
	stf ,x 7
	lda Lp9
	sta ,x 10
	lda Lp10
	sta ,x 11
	jpl i Lp11
	jpl i Lp12
	jpl i Lp13
Lp0:	.word _5ENTR
Lp1:	.word Lv218
Lp3:	.word Lv220
Lp4:	.word Lv219
Lp5:	.word Lv217
Lp7:	.word Lv216
Lp8:	.word 145
Lp9:	.word Lv221
Lp10:	.word Lv222
Lp11:	.word _5MON_P
Lp12:	.word _5ERET
Lp13:	.word _5LEAV
Lr72:			# LOGOPEN
Ll21:
	copy ad1 sl dx
	jpl i Lp14
	.word 6
	lda i Lp15
	jaz Ll10
	saa 0
	jpl i Lp17
Ll10:
Ll9:
	stz ,b -121
	jmp Ll11
Ll12:
	copy sl dx
	stx ,b -119
	sta ,b -123
	saa 1
	sta ,b -120
	jmp i ,b -119
Ll11:
	stz ,b -120
	saa 6
	swap cld sa dd
	ldt Lp19
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp20
	stf ,x 9
	lda i Lp21
	sta ,x 12
	jpl i Lp22
	jpl Ll12
	sta ,b -121
	lda ,b -120
	jaz Ll14
	jmp Ll15
Ll16:
	copy sl dx
	stx ,b -118
	sta ,b -123
	jmp i ,b -118
Ll15:
	jpl i Lp25
	jpl Ll16
	jmp Ll17
Ll18:
	copy sl dx
	stx ,b -117
	sta ,b -123
	saa 1
	sta ,b -120
	jmp i ,b -117
Ll17:
	stz ,b -120
	saa 6
	swap cld sa dd
	ldt Lp19
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp20
	stf ,x 9
	lda i Lp21
	sta ,x 12
	jpl i Lp22
	jpl Ll18
	sta ,b -121
Ll14:
Ll13:
	lda ,b -120
	jaz Ll20
	saa 1
	sta i Lp15
	saa 0
	jpl i Lp17
Ll20:
Ll19:
	lda ,b -121
	jpl i Lp17
Lp14:	.word _5ENTR
Lp15:	.word Lv211
Lp17:	.word _5LEAV
Lp19:	.word Lv208
Lp20:	.word Lv209
Lp21:	.word Lv210
Lp22:	.word _MON50
Lp25:	.word Lr71
Lr73:			# LOGPUT
Ll22:
	copy ad1 sl dx
	jpl i Lp28
	.word 3
	lda ,b -121
	and Lp29
	sta ,b -120
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	jpl i Lp30
	jpl i Lp31
	jpl i Lp32
Lp28:	.word _5ENTR
Lp29:	.word 127
Lp30:	.word _MON2
Lp31:	.word _5ERET
Lp32:	.word _5LEAV
Lr74:			# LOGLINE
Ll41:
	copy ad1 sl dx
	jpl i Lp33
	.word 15
	lda ,b -120
	aaa 1
	sta ,b -112
	jpl i Lp34
	jpl i Lp35
	sta ,b -118
	jaf Ll24
	jpl i Lp37
Ll24:
Ll23:
	jmp Ll25
Ll26:
	copy sl dx
	stx ,b -109
	sta ,b -123
	saa 1
	sta ,b -110
	jmp i ,b -109
Ll25:
	stz ,b -110
	saa 1
	sta ,b -117
	ldt ,b -112
	skp dt gre sa
	jmp Ll30
Ll29:
	ldx ,b -117
	aax -1
	ldt ,b -122
	lbyt
	sta ,b -111
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -111
	sta ,x 7
	jpl i Lp40
	jpl Ll26
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -112
	skp dx eql st
	jmp Ll29
Ll30:
Ll27:
Ll28:
	lda ,b -119
	sta ,b -116
	jap Ll32
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda i Lp42
	sta ,x 7
	jpl i Lp40
	jpl Ll26
	saa 0
	sub ,b -116
	sta ,b -116
Ll32:
Ll31:
	stz ,b -113
Ll33:
	lda ,b -116
	.word 0154760
	sat 10
	rdiv st
	sta ,b -115
	mpy Lp43
	sta ,b -108
	lda ,b -116
	sub ,b -108
	sta ,b -114
	sax 0
	ldt Lp44
	lbyt
	add ,b -114
	ldx ,b -113
	ldt Lp45
	sbyt
	copy ad1 sx da
	sta ,b -113
	lda ,b -115
	sta ,b -116
	skp lst sa
	jmp Ll34
	jmp Ll33
Ll34:
	saa 1
	sta ,b -117
	ldt ,b -113
	skp dt gre sa
	jmp Ll38
Ll37:
	lda ,b -113
	sub ,b -117
	copy sa dx
	ldt Lp45
	lbyt
	sta ,b -111
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -111
	sta ,x 7
	jpl i Lp40
	jpl Ll26
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -113
	skp dx eql st
	jmp Ll37
Ll38:
Ll35:
Ll36:
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda i Lp48
	sta ,x 7
	jpl i Lp40
	jpl Ll26
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda i Lp49
	sta ,x 7
	jpl i Lp40
	jpl Ll26
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	jmp Lk3
Lp33:	.word _5ENTR
Lp34:	.word Lr72
Lp35:	.word _5ERET
Lp37:	.word _5LEAV
Lp40:	.word Lr73
Lp42:	.word Lv213
Lp43:	.word 10
Lp44:	.word Lv107
Lp45:	.word Lv212
Lp48:	.word Lv214
Lp49:	.word Lv215
Lk3:
	jpl i Lp50
	jpl Ll26
	lda ,b -110
	jaz Ll40
	saa 1
	sta i Lp52
Ll40:
Ll39:
	jpl i Lp37
Lp50:	.word _MON43
Lp52:	.word Lv211
Lr75:			# SAMENAME
Ll54:
	copy ad1 sl dx
	jpl i Lp54
	.word 7
	ldx ,b -122
	lda ,x i Lp55
	ldt ,b -120
	skp da ueq st
	jmp Ll43
	saa 0
	jpl i Lp57
Ll43:
Ll42:
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll47
Ll46:
	lda ,b -122
	sha 4
	add ,b -118
	copy sa dx
	ldt Lp59
	lbyt
	sta ,b -117
	lda ,b -121
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp60
	lbyt
	sta ,b -116
	lda ,b -117
	sat 96
	skp dt lst sa
	jmp Ll49
	aaa -32
	sta ,b -117
Ll49:
Ll48:
	lda ,b -116
	sat 96
	skp dt lst sa
	jmp Ll51
	aaa -32
	sta ,b -116
Ll51:
Ll50:
	copy sa dt
	lda ,b -117
	skp da ueq st
	jmp Ll53
	saa 0
	jpl i Lp57
Ll53:
Ll52:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll46
Ll47:
Ll44:
Ll45:
	saa 1
	jpl i Lp57
Lp54:	.word _5ENTR
Lp55:	.word Lv54-1
Lp57:	.word _5LEAV
Lp59:	.word Lv53-8
Lp60:	.word Lv97
Lr76:			# FINDBYMAGIC
Ll63:
	copy ad1 sl dx
	jpl i Lp64
	.word 5
	saa 1
	sta ,b -119
	ldt i Lp65
	skp dt gre sa
	jmp Ll58
Ll57:
	ldx ,b -119
	lda ,x i Lp67
	jaz Ll60
	copy sx da
	sha 1
	sta ,b -118
	ldd ,b -122
	copy sd dt
	copy sa dl
	ldx ,b -118
	ldd ,x i Lp69
	skp da ueq sl
	skp dd eql st
	jmp Ll62
	lda ,b -119
	jpl i Lp71
Ll62:
Ll61:
Ll60:
Ll59:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp65
	skp dx eql st
	jmp Ll57
Ll58:
Ll55:
Ll56:
	saa 0
	jpl i Lp71
Lp64:	.word _5ENTR
Lp65:	.word Lv47
Lp67:	.word Lv55-1
Lp69:	.word Lv49-2
Lp71:	.word _5LEAV
Lr77:			# FINDBYNAME
Ll72:
	copy ad1 sl dx
	jpl i Lp72
	.word 4
	saa 1
	sta ,b -119
	ldt i Lp73
	skp dt gre sa
	jmp Ll67
Ll66:
	ldx ,b -119
	lda ,x i Lp75
	jaz Ll69
	copy sx da
	ldx ,b -126
	sta ,x 6
	lda ,b -122
	sta ,x 7
	lda ,b -121
	sta ,x 8
	jpl i Lp77
	jpl i Lp78
	sat 1
	skp da eql st
	jmp Ll71
	lda ,b -119
	jpl i Lp80
Ll71:
Ll70:
Ll69:
Ll68:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp73
	skp dx eql st
	jmp Ll66
Ll67:
Ll64:
Ll65:
	saa 0
	jpl i Lp80
Lp72:	.word _5ENTR
Lp73:	.word Lv47
Lp75:	.word Lv55-1
Lp77:	.word Lr75
Lp78:	.word _5ERET
Lp80:	.word _5LEAV
Lr78:			# FREESLOT
Ll79:
	copy ad1 sl dx
	jpl i Lp81
	.word 2
	saa 1
	sta ,b -121
	ldt i Lp82
	skp dt gre sa
	jmp Ll76
Ll75:
	ldx ,b -121
	lda ,x i Lp84
	jaf Ll78
	copy sx da
	jpl i Lp86
Ll78:
Ll77:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp82
	skp dx eql st
	jmp Ll75
Ll76:
Ll73:
Ll74:
	saa 0
	jpl i Lp86
Lp81:	.word _5ENTR
Lp82:	.word Lv47
Lp84:	.word Lv55-1
Lp86:	.word _5LEAV
Lr79:			# BUILDMESSAGE
Ll88:
	copy ad1 sl dx
	jpl i Lp87
	.word 8
	lda ,b -122
	sax 0
	ldt Lp88
	sbyt
	lda ,b -120
	sax 1
	ldt Lp88
	sbyt
	saa 2
	sta ,b -115
	saa 1
	sta ,b -116
	ldt ,b -120
	skp dt gre sa
	jmp Ll83
Ll82:
	lda ,b -121
	add ,b -116
	aaa -1
	copy sa dx
	ldt Lp90
	lbyt
	ldx ,b -115
	ldt Lp88
	sbyt
	copy ad1 sx da
	sta ,b -115
	ldx ,b -116
	copy ad1 sx da
	sta ,b -116
	ldt ,b -120
	skp dx eql st
	jmp Ll82
Ll83:
Ll80:
Ll81:
	ldx ,b -115
	ldt Lp88
	saa 0
	sbyt
	aax 1
	lda ,b -118
	ldt Lp88
	sbyt
	lda ,b -115
	aaa 2
	sta ,b -115
	saa 1
	sta ,b -116
	ldt ,b -118
	skp dt gre sa
	jmp Ll87
Ll86:
	lda ,b -119
	add ,b -116
	aaa -1
	copy sa dx
	ldt Lp90
	lbyt
	ldx ,b -115
	ldt Lp88
	sbyt
	copy ad1 sx da
	sta ,b -115
	ldx ,b -116
	copy ad1 sx da
	sta ,b -116
	ldt ,b -118
	skp dx eql st
	jmp Ll86
Ll87:
Ll84:
Ll85:
	lda ,b -115
	jpl i Lp92
Lp87:	.word _5ENTR
Lp88:	.word Lv99
Lp90:	.word Lv97
Lp92:	.word _5LEAV
Lr80:			# PUTNUMBER
Ll97:
	copy ad1 sl dx
	jpl i Lp93
	.word 8
	lda ,b -121
	sta ,b -117
	lda ,b -122
	sta ,b -119
	stz ,b -116
	.word 0154760
	ldt Lp94
	rdiv st
	sta ,b -118
	skp lst sa
	jmp Ll90
	sax 0
	ldt Lp96
	lbyt
	add ,b -118
	ldx ,b -117
	ldt Lp97
	sbyt
	copy ad1 sx da
	sta ,b -117
	saa 1
	sta ,b -116
	lda ,b -118
	mpy Lp98
	sta ,b -115
	lda ,b -119
	sub ,b -115
	sta ,b -119
Ll90:
Ll89:
	lda ,b -119
	.word 0154760
	ldt Lp99
	rdiv st
	sta ,b -118
	skp gre sa
	jmp Ll98
	lda ,b -116
	jaz Ll92
Ll98:
	sax 0
	ldt Lp96
	lbyt
	add ,b -118
	ldx ,b -117
	ldt Lp97
	sbyt
	copy ad1 sx da
	sta ,b -117
	saa 1
	sta ,b -116
	lda ,b -118
	mpy Lp102
	sta ,b -115
	lda ,b -119
	sub ,b -115
	sta ,b -119
Ll92:
Ll91:
	lda ,b -119
	.word 0154760
	sat 100
	rdiv st
	sta ,b -118
	skp gre sa
	jmp Ll99
	lda ,b -116
	jaz Ll94
Ll99:
	sax 0
	ldt Lp96
	lbyt
	add ,b -118
	ldx ,b -117
	ldt Lp97
	sbyt
	copy ad1 sx da
	sta ,b -117
	saa 1
	sta ,b -116
	lda ,b -118
	mpy Lp105
	sta ,b -115
	lda ,b -119
	sub ,b -115
	sta ,b -119
Ll94:
Ll93:
	lda ,b -119
	.word 0154760
	sat 10
	rdiv st
	sta ,b -118
	skp gre sa
	jmp Ll100
	lda ,b -116
	jaz Ll96
Ll100:
	sax 0
	ldt Lp96
	lbyt
	add ,b -118
	ldx ,b -117
	ldt Lp97
	sbyt
	copy ad1 sx da
	sta ,b -117
	lda ,b -118
	mpy Lp108
	sta ,b -115
	lda ,b -119
	sub ,b -115
	sta ,b -119
Ll96:
Ll95:
	sax 0
	ldt Lp96
	lbyt
	add ,b -119
	ldx ,b -117
	ldt Lp97
	sbyt
	copy ad1 sx da
	sta ,b -117
	jpl i Lp109
Lp93:	.word _5ENTR
Lp94:	.word 10000
Lp96:	.word Lv107
Lp97:	.word Lv99
Lp98:	.word 10000
Lp99:	.word 1000
Lp102:	.word 1000
Lp105:	.word 100
Lp108:	.word 10
Lp109:	.word _5LEAV
Lr81:			# PUTSYSLABEL
Ll125:
	copy ad1 sl dx
	jpl i Lp110
	.word 8
	lda ,b -121
	sta ,b -119
	lda ,b -122
	ldt i Lp111
	skp da eql st
	jmp Ll102
	lda i Lp113
	skp lst sa
	jmp Ll104
	saa 1
	sta ,b -118
	ldt i Lp113
	skp dt gre sa
	jmp Ll108
Ll107:
	ldx ,b -118
	aax -1
	ldt Lp116
	lbyt
	ldx ,b -119
	ldt Lp117
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt i Lp113
	skp dx eql st
	jmp Ll107
Ll108:
Ll105:
Ll106:
	lda ,b -119
	jpl i Lp118
Ll104:
Ll103:
	jmp Ll101
Ll102:
	stz ,b -116
	saa 1
	sta ,b -118
	ldt i Lp120
	skp dt gre sa
	jmp Ll112
Ll111:
	ldx ,b -118
	lda ,x i Lp122
	ldt ,b -122
	skp da eql st
	jmp Ll114
	lda ,b -116
	jaf Ll116
	copy sx da
	sta ,b -116
Ll116:
Ll115:
Ll114:
Ll113:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt i Lp120
	skp dx eql st
	jmp Ll111
Ll112:
Ll109:
Ll110:
	lda ,b -116
	skp lst sa
	jmp Ll118
	copy sa dx
	lda ,x i Lp126
	skp lst sa
	jmp Ll120
	saa 1
	sta ,b -117
	lda ,x i Lp126
	sta ,b -115
	copy sa dt
	lda ,b -117
	skp dt gre sa
	jmp Ll124
Ll123:
	lda ,b -116
	sha 4
	add ,b -117
	copy sa dx
	ldt Lp129
	lbyt
	ldx ,b -119
	ldt Lp117
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -115
	skp dx eql st
	jmp Ll123
Ll124:
Ll121:
Ll122:
	lda ,b -119
	jpl i Lp118
Ll120:
Ll119:
Ll118:
Ll117:
Ll101:
	sax 0
	ldt Lp130
	lbyt
	ldx ,b -119
	ldt Lp117
	sbyt
	copy ad1 sx da
	sta ,b -119
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp131
	jpl i Lp132
	sta ,b -119
	jpl i Lp118
Lp110:	.word _5ENTR
Lp111:	.word Lv178
Lp113:	.word Lv134
Lp116:	.word Lv133
Lp117:	.word Lv99
Lp118:	.word _5LEAV
Lp120:	.word Lv137
Lp122:	.word Lv138-1
Lp126:	.word Lv140-1
Lp129:	.word Lv139-8
Lp130:	.word Lv136
Lp131:	.word Lr80
Lp132:	.word _5ERET
Lr82:			# PUTPEERDIGITS
Ll134:
	copy ad1 sl dx
	jpl i Lp133
	.word 8
	lda ,b -121
	sta ,b -117
	lda ,b -122
	sta ,b -119
	stz ,b -116
	.word 0154760
	ldt Lp134
	rdiv st
	sta ,b -118
	skp lst sa
	jmp Ll127
	sax 0
	ldt Lp136
	lbyt
	add ,b -118
	ldx ,b -117
	ldt Lp137
	sbyt
	copy ad1 sx da
	sta ,b -117
	saa 1
	sta ,b -116
	lda ,b -118
	mpy Lp138
	sta ,b -115
	lda ,b -119
	sub ,b -115
	sta ,b -119
Ll127:
Ll126:
	lda ,b -119
	.word 0154760
	ldt Lp139
	rdiv st
	sta ,b -118
	skp gre sa
	jmp Ll135
	lda ,b -116
	jaz Ll129
Ll135:
	sax 0
	ldt Lp136
	lbyt
	add ,b -118
	ldx ,b -117
	ldt Lp137
	sbyt
	copy ad1 sx da
	sta ,b -117
	saa 1
	sta ,b -116
	lda ,b -118
	mpy Lp142
	sta ,b -115
	lda ,b -119
	sub ,b -115
	sta ,b -119
Ll129:
Ll128:
	lda ,b -119
	.word 0154760
	sat 100
	rdiv st
	sta ,b -118
	skp gre sa
	jmp Ll136
	lda ,b -116
	jaz Ll131
Ll136:
	sax 0
	ldt Lp136
	lbyt
	add ,b -118
	ldx ,b -117
	ldt Lp137
	sbyt
	copy ad1 sx da
	sta ,b -117
	saa 1
	sta ,b -116
	lda ,b -118
	mpy Lp145
	sta ,b -115
	lda ,b -119
	sub ,b -115
	sta ,b -119
Ll131:
Ll130:
	lda ,b -119
	.word 0154760
	sat 10
	rdiv st
	sta ,b -118
	skp gre sa
	jmp Ll137
	lda ,b -116
	jaz Ll133
Ll137:
	sax 0
	ldt Lp136
	lbyt
	add ,b -118
	ldx ,b -117
	ldt Lp137
	sbyt
	copy ad1 sx da
	sta ,b -117
	lda ,b -118
	mpy Lp148
	sta ,b -115
	lda ,b -119
	sub ,b -115
	sta ,b -119
Ll133:
Ll132:
	sax 0
	ldt Lp136
	lbyt
	add ,b -119
	ldx ,b -117
	ldt Lp137
	sbyt
	copy ad1 sx da
	sta ,b -117
	jpl i Lp149
Lp133:	.word _5ENTR
Lp134:	.word 10000
Lp136:	.word Lv107
Lp137:	.word Lv135
Lp138:	.word 10000
Lp139:	.word 1000
Lp142:	.word 1000
Lp145:	.word 100
Lp148:	.word 10
Lp149:	.word _5LEAV
Lr83:			# PUTWORD
Ll142:
	copy ad1 sl dx
	jpl i Lp150
	.word 8
	lda ,b -120
	aaa 1
	sta ,b -115
	lda ,b -119
	sta ,b -116
	saa 1
	sta ,b -117
	ldt ,b -115
	skp dt gre sa
	jmp Ll141
Ll140:
	ldx ,b -117
	aax -1
	ldt ,b -122
	lbyt
	ldx ,b -116
	ldt Lp152
	sbyt
	copy ad1 sx da
	sta ,b -116
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -115
	skp dx eql st
	jmp Ll140
Ll141:
Ll138:
Ll139:
	lda ,b -116
	jpl i Lp153
Lp150:	.word _5ENTR
Lp152:	.word Lv99
Lp153:	.word _5LEAV
Lr84:			# SHOWNAME
Ll147:
	copy ad1 sl dx
	jpl i Lp154
	.word 6
	saa 1
	sta ,b -120
	ldt ,b -121
	skp dt gre sa
	jmp Ll146
Ll145:
	lda ,b -122
	add ,b -120
	aaa -1
	copy sa dx
	ldt Lp156
	lbyt
	sta ,b -119
	stz ,b -118
Ll148:
	ldx ,b -118
	sat 0
	skp dt gre sx
	jmp Ll149
	lda ,b -119
	ldt Lp158
	sbyt
	copy ad1 sx da
	sta ,b -118
	jmp Ll148
Ll149:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp159
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp158
	stf ,x 10
	jpl i Lp160
	jpl i Lp161
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -121
	skp dx eql st
	jmp Ll145
Ll146:
Ll143:
Ll144:
	jpl i Lp162
Lp154:	.word _5ENTR
Lp156:	.word Lv97
Lp158:	.word Lv105
Lp159:	.word Lt0
Lp160:	.word _5UTBY
Lp161:	.word _5ERET
Lp162:	.word _5LEAV
Lt0:
	.word 0x414c
	.word 0x3100
Lr85:			# BUILDSTATUS
Ll184:
	copy ad1 sl dx
	jpl i Lp163
	.word 10
	stz ,b -118
	saa 1
	sta ,b -121
	ldt i Lp164
	skp dt gre sa
	jmp Ll153
Ll152:
	ldx ,b -121
	lda ,x i Lp166
	sat 1
	skp da eql st
	jmp Ll155
	lda ,b -118
	aaa 1
	sta ,b -118
Ll155:
Ll154:
	copy ad1 sx da
	sta ,b -121
	ldt i Lp164
	skp dx eql st
	jmp Ll152
Ll153:
Ll150:
Ll151:
	lda i Lp168
	sax 0
	ldt Lp169
	sbyt
	sax 1
	ldt Lp169
	saa 0
	sbyt
	saa 2
	sta ,b -119
	copy sa dx
	ldt Lp169
	saa 0
	sbyt
	aax 1
	ldt Lp169
	saa 0
	sbyt
	lda ,b -119
	aaa 2
	sta ,b -117
	sta ,b -119
	stz ,b -120
Ll158:
	ldx ,b -120
	ldt Lp170
	lbyt
	ldx ,b -119
	ldt Lp169
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	sat 5
	skp dx eql st
	jmp Ll158
Ll159:
Ll156:
Ll157:
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp171
	jpl i Lp172
	sta ,b -119
	sax 0
	ldt Lp173
	lbyt
	ldx ,b -119
	ldt Lp169
	sbyt
	copy ad1 sx da
	sta ,b -119
	lda i Lp164
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp171
	jpl i Lp172
	sta ,b -119
	saa 7
	swap cld sa dd
	ldt Lp174
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp175
	jpl i Lp172
	sta ,b -119
	saa 1
	sta ,b -120
	ldt i Lp176
	skp dt gre sa
	jmp Ll163
Ll162:
	ldx ,b -120
	aax -1
	ldt Lp178
	lbyt
	ldx ,b -119
	ldt Lp169
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp176
	skp dx eql st
	jmp Ll162
Ll163:
Ll160:
Ll161:
	saa 9
	swap cld sa dd
	ldt Lp179
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp175
	jpl i Lp172
	sta ,b -119
	lda i Lp180
	ldx ,b -126
	jmp Lk15
Lp163:	.word _5ENTR
Lp164:	.word Lv47
Lp166:	.word Lv55-1
Lp168:	.word Lv32
Lp169:	.word Lv99
Lp170:	.word Lv111
Lp171:	.word Lr80
Lp172:	.word _5ERET
Lp173:	.word Lv106
Lp174:	.word Lt1
Lp175:	.word Lr83
Lp176:	.word Lv65
Lp178:	.word Lv64
Lp179:	.word Lt2
Lp180:	.word Lv75
Lk15:
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp171
	jpl i Lp172
	sta ,b -119
	stz ,b -115
	saa 1
	sta ,b -121
	ldt i Lp183
	skp dt gre sa
	jmp Ll167
Ll166:
	ldx ,b -121
	lda ,x i Lp185
	skp lst sa
	jmp Ll169
	lda ,x i Lp187
	add ,b -115
	sta ,b -115
Ll169:
Ll168:
	copy ad1 sx da
	sta ,b -121
	ldt i Lp183
	skp dx eql st
	jmp Ll166
Ll167:
Ll164:
Ll165:
	saa 6
	swap cld sa dd
	ldt Lp188
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp175
	jpl i Lp172
	sta ,b -119
	lda ,b -115
	.word 0154760
	sat 2
	rdiv st
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp171
	jpl i Lp172
	sta ,b -119
	saa 1
	swap cld sa dd
	ldt Lp190
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp175
	jpl i Lp172
	sta ,b -119
	saa 7
	swap cld sa dd
	ldt Lp191
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp175
	jpl i Lp172
	sta ,b -119
	lda i Lp192
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp171
	jpl i Lp172
	sta ,b -119
	saa 7
	swap cld sa dd
	ldt Lp193
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp175
	jpl i Lp172
	sta ,b -119
	lda i Lp194
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp171
	jpl i Lp172
	sta ,b -119
	saa 6
	swap cld sa dd
	ldt Lp195
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp175
	jpl i Lp172
	sta ,b -119
	lda i Lp196
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp171
	jpl i Lp172
	sta ,b -119
	saa 4
	swap cld sa dd
	ldt Lp197
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp175
	jpl i Lp172
	sta ,b -119
	lda i Lp198
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp181
	jpl i Lp182
	sta ,b -119
	jmp Lk16
Lp181:	.word Lr80
Lp182:	.word _5ERET
Lp183:	.word Lv73
Lp185:	.word Lv69-1
Lp187:	.word Lv77-1
Lp188:	.word Lt3
Lp190:	.word Lt4
Lp191:	.word Lt5
Lp192:	.word Lv114
Lp193:	.word Lt6
Lp194:	.word Lv115
Lp195:	.word Lt7
Lp196:	.word Lv117
Lp197:	.word Lt8
Lp198:	.word Lv118
Lk16:
	saa 7
	swap cld sa dd
	ldt Lp199
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp200
	jpl i Lp182
	sta ,b -119
	lda i Lp202
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp181
	jpl i Lp182
	sta ,b -119
	saa 5
	swap cld sa dd
	ldt Lp204
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp200
	jpl i Lp182
	sta ,b -119
	lda i Lp205
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp181
	jpl i Lp182
	sta ,b -119
	saa 7
	swap cld sa dd
	ldt Lp206
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp200
	jpl i Lp182
	sta ,b -119
	lda i Lp207
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp181
	jpl i Lp182
	sta ,b -119
	saa 1
	sta ,b -121
	ldt i Lp183
	skp dt gre sa
	jmp Ll173
Ll172:
	ldx ,b -121
	lda ,x i Lp185
	skp lst sa
	jmp Ll175
	lda ,b -119
	sub ,b -117
	ldt Lp210
	skp da lst st
	jmp Ll177
	sax 0
	ldt Lp212
	lbyt
	ldx ,b -119
	ldt Lp213
	sbyt
	copy ad1 sx da
	sta ,b -119
	saa 1
	sta ,b -120
	ldx ,b -121
	lda ,x i Lp185
	sta ,b -113
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll181
Ll180:
	lda ,b -121
	sha 4
	add ,b -120
	copy sa dx
	ldt Lp215
	lbyt
	ldx ,b -119
	ldt Lp213
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -113
	skp dx eql st
	jmp Ll180
Ll181:
Ll178:
Ll179:
	sax 0
	ldt Lp212
	lbyt
	ldx ,b -119
	ldt Lp213
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -121
	lda ,x i Lp187
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp220
	jpl i Lp221
	sta ,b -119
	sax 0
	ldt Lp216
	lbyt
	ldx ,b -119
	ldt Lp213
	sbyt
	copy ad1 sx da
	jmp Lk17
Lp199:	.word Lt9
Lp200:	.word Lr83
Lp201:	.word _5ERET
Lp202:	.word Lv119
Lp203:	.word Lr80
Lp204:	.word Lt10
Lp205:	.word Lv120
Lp206:	.word Lt11
Lp207:	.word Lv116
Lp210:	.word 215
Lp212:	.word Lv100
Lp213:	.word Lv99
Lp215:	.word Lv68-8
Lp216:	.word Lv106
Lk17:
	sta ,b -119
	ldx ,b -121
	lda ,x i Lp217
	sta ,b -114
	ldt ,x i Lp218
	skp dt lst sa
	jmp Ll183
	lda ,x i Lp218
	sta ,b -114
Ll183:
Ll182:
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp203
	jpl i Lp201
	sta ,b -119
Ll177:
Ll176:
Ll175:
Ll174:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp222
	skp dx eql st
	jmp Ll172
Ll173:
Ll170:
Ll171:
	lda ,b -119
	sub ,b -117
	sta ,b -116
	sax 3
	ldt Lp213
	sbyt
	lda ,b -119
	jpl i Lp223
Lp217:	.word Lv74-1
Lp218:	.word Lv77-1
Lp220:	.word Lr80
Lp221:	.word _5ERET
Lp222:	.word Lv73
Lp223:	.word _5LEAV
Lt1:
	.word 0x2020
	.word 0x6275
	.word 0x696c
	.word 0x6420
Lt2:
	.word 0x2020
	.word 0x6465
	.word 0x6661
	.word 0x756c
	.word 0x7420
Lt3:
	.word 0x2020
	.word 0x6469
	.word 0x736b
	.word 0x2000
Lt4:
	.word 0x4b42
Lt5:
	.word 0x2020
	.word 0x656d
	.word 0x7074
	.word 0x7920
Lt6:
	.word 0x2062
	.word 0x6f75
	.word 0x6e63
	.word 0x6520
Lt7:
	.word 0x2072
	.word 0x656c
	.word 0x6179
	.word 0x2000
Lt8:
	.word 0x2066
	.word 0x7764
	.word 0x2000
Lt9:
	.word 0x2066
	.word 0x7764
	.word 0x6261
	.word 0x6420
Lt10:
	.word 0x2064
	.word 0x7570
	.word 0x6520
Lt11:
	.word 0x2072
	.word 0x6566
	.word 0x7573
	.word 0x6520
Lr86:			# BUILDADMTEXT
Ll189:
	copy ad1 sl dx
	jpl i Lp224
	.word 7
	lda ,b -120
	aaa 1
	sta ,b -116
	lda i Lp225
	sax 0
	ldt Lp226
	sbyt
	sax 1
	ldt Lp226
	saa 0
	sbyt
	saa 2
	sta ,b -117
	copy sa dx
	ldt Lp226
	saa 0
	sbyt
	aax 1
	lda ,b -116
	ldt Lp226
	sbyt
	lda ,b -117
	aaa 2
	sta ,b -117
	saa 1
	sta ,b -118
	ldt ,b -116
	skp dt gre sa
	jmp Ll188
Ll187:
	ldx ,b -118
	aax -1
	ldt ,b -122
	lbyt
	ldx ,b -117
	ldt Lp226
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -116
	skp dx eql st
	jmp Ll187
Ll188:
Ll185:
Ll186:
	lda ,b -117
	jpl i Lp228
Lp224:	.word _5ENTR
Lp225:	.word Lv32
Lp226:	.word Lv99
Lp228:	.word _5LEAV
Lr87:			# TRUNKNUMBER
Ll200:
	copy ad1 sl dx
	jpl i Lp229
	.word 7
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll191
	saa 0
	jpl i Lp231
Ll191:
Ll190:
	stz ,b -117
	saa 1
	sta ,b -119
	ldt ,b -121
	skp dt gre sa
	jmp Ll195
Ll194:
	lda ,b -122
	add ,b -119
	aaa -1
	copy sa dx
	ldt Lp233
	lbyt
	sta ,b -118
	sat 48
	skp da lst st
	jmp Ll197
	saa 0
	jpl i Lp231
Ll197:
Ll196:
	lda ,b -118
	sat 57
	skp dt lst sa
	jmp Ll199
	saa 0
	jpl i Lp231
Ll199:
Ll198:
	lda ,b -117
	mpy Lp236
	sta ,b -116
	lda ,b -118
	aaa -48
	add ,b -116
	sta ,b -117
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -121
	skp dx eql st
	jmp Ll194
Ll195:
Ll192:
Ll193:
	lda ,b -117
	jpl i Lp231
Lp229:	.word _5ENTR
Lp231:	.word _5LEAV
Lp233:	.word Lv97
Lp236:	.word 10
Lr88:			# BUILDWELCOME
Ll205:
	copy ad1 sl dx
	jpl i Lp237
	.word 7
	lda i Lp238
	sax 0
	ldt Lp239
	sbyt
	lda ,b -121
	sax 1
	ldt Lp239
	sbyt
	saa 2
	sta ,b -118
	saa 1
	sta ,b -119
	ldt ,b -121
	skp dt gre sa
	jmp Ll204
Ll203:
	lda ,b -122
	add ,b -119
	aaa -1
	copy sa dx
	ldt Lp241
	lbyt
	ldx ,b -118
	ldt Lp239
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -121
	skp dx eql st
	jmp Ll203
Ll204:
Ll201:
Ll202:
	ldx ,b -118
	ldt Lp239
	saa 0
	sbyt
	aax 1
	ldt Lp239
	saa 0
	sbyt
	lda ,b -118
	aaa 2
	sta ,b -117
	sta ,b -118
	lda i Lp242
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp243
	jpl i Lp244
	sta ,b -118
	sub ,b -117
	sta ,b -116
	ldx ,b -117
	aax -1
	ldt Lp239
	sbyt
	lda ,b -118
	jpl i Lp245
Lp237:	.word _5ENTR
Lp238:	.word _KWELCOM
Lp239:	.word Lv99
Lp241:	.word Lv97
Lp242:	.word Lv178
Lp243:	.word Lr81
Lp244:	.word _5ERET
Lp245:	.word _5LEAV
Lr89:			# BUILDNAMEREPLY
Ll212:
	copy ad1 sl dx
	jpl i Lp246
	.word 5
	lda i Lp247
	sax 0
	ldt Lp248
	sbyt
	sax 1
	ldt Lp248
	saa 0
	sbyt
	saa 2
	sta ,b -120
	copy sa dx
	ldt Lp248
	saa 0
	sbyt
	aax 1
	ldt Lp248
	saa 0
	sbyt
	lda ,b -120
	aaa 2
	sta ,b -119
	sta ,b -120
	lda i Lp249
	skp lst sa
	jmp Ll207
	saa 19
	swap cld sa dd
	ldt Lp251
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	jpl i Lp252
	jpl i Lp253
	sta ,b -120
	saa 1
	sta ,b -121
	ldt i Lp249
	skp dt gre sa
	jmp Ll211
Ll210:
	ldx ,b -121
	aax -1
	ldt Lp255
	lbyt
	ldx ,b -120
	ldt Lp248
	sbyt
	copy ad1 sx da
	sta ,b -120
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp249
	skp dx eql st
	jmp Ll210
Ll211:
Ll208:
Ll209:
	jmp Ll206
Ll207:
	saa 40
	swap cld sa dd
	ldt Lp257
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	jpl i Lp252
	jpl i Lp253
	sta ,b -120
	lda i Lp258
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp259
	jpl i Lp253
	sta ,b -120
Ll206:
	lda ,b -120
	sub ,b -119
	sta ,b -118
	sax 3
	ldt Lp248
	sbyt
	lda ,b -120
	jpl i Lp260
Lp246:	.word _5ENTR
Lp247:	.word Lv32
Lp248:	.word Lv99
Lp249:	.word Lv134
Lp251:	.word Lt12
Lp252:	.word Lr83
Lp253:	.word _5ERET
Lp255:	.word Lv133
Lp257:	.word Lt13
Lp258:	.word Lv178
Lp259:	.word Lr81
Lp260:	.word _5LEAV
Lt12:
	.word 0x7468
	.word 0x6973
	.word 0x206d
	.word 0x6163
	.word 0x6869
	.word 0x6e65
	.word 0x2069
	.word 0x7320
	.word 0x6e6f
	.word 0x7720
Lt13:
	.word 0x7468
	.word 0x6973
	.word 0x206d
	.word 0x6163
	.word 0x6869
	.word 0x6e65
	.word 0x2068
	.word 0x6173
	.word 0x206e
	.word 0x6f20
	.word 0x6e61
	.word 0x6d65
	.word 0x202d
	.word 0x2069
	.word 0x7420
	.word 0x616e
	.word 0x7377
	.word 0x6572
	.word 0x7320
	.word 0x746f
	.word 0x2000
Lr90:			# BUILDTRUNKS
Ll245:
	copy ad1 sl dx
	jpl i Lp261
	.word 10
	lda i Lp262
	sax 0
	ldt Lp263
	sbyt
	sax 1
	ldt Lp263
	saa 0
	sbyt
	saa 2
	sta ,b -119
	copy sa dx
	ldt Lp263
	saa 0
	sbyt
	aax 1
	ldt Lp263
	saa 0
	sbyt
	lda ,b -119
	aaa 2
	sta ,b -118
	sta ,b -119
	saa 1
	sta ,b -121
	ldt i Lp264
	skp dt gre sa
	jmp i Lp265
Ll215:
	ldx ,b -121
	lda ,x i Lp266
	skp da ueq
	jmp i Lp267
	lda ,b -119
	sub ,b -118
	skp lst sa
	jmp Ll220
	lda i Lp269
	ldx ,b -119
	ldt Lp263
	sbyt
	copy ad1 sx da
	sta ,b -119
Ll220:
Ll219:
	lda ,b -119
	sta ,b -115
	ldx ,b -121
	lda ,x i Lp266
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp270
	jpl i Lp271
	sta ,b -119
Ll221:
	lda ,b -119
	sub ,b -115
	ldt i Lp272
	skp da lst st
	jmp Ll222
	sax 0
	ldt Lp274
	lbyt
	ldx ,b -119
	ldt Lp263
	sbyt
	copy ad1 sx da
	sta ,b -119
	jmp Ll221
Ll222:
	lda ,b -119
	sta ,b -115
	ldx ,b -121
	lda ,x i Lp275
	skp lst sa
	jmp Ll224
	saa 1
	sta ,b -120
	lda ,x i Lp275
	sta ,b -114
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll228
Ll227:
	lda ,b -121
	sha 4
	add ,b -120
	copy sa dx
	ldt Lp278
	lbyt
	ldx ,b -119
	ldt Lp263
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -114
	skp dx eql st
	jmp Ll227
Ll228:
Ll225:
Ll226:
Ll224:
Ll223:
Ll229:
	lda ,b -119
	sub ,b -115
	sta ,b -113
	lda i Lp279
	aaa 1
	copy sa dt
	lda ,b -113
	skp da lst st
	jmp Ll230
	sax 0
	ldt Lp274
	lbyt
	ldx ,b -119
	ldt Lp263
	sbyt
	copy ad1 sx da
	sta ,b -119
	jmp Ll229
Ll230:
	ldx ,b -121
	lda ,x i Lp281
	sta ,b -116
	ldt i Lp282
	skp da eql st
	jmp Ll232
	saa 1
	jmp Lk23
Lp261:	.word _5ENTR
Lp262:	.word Lv32
Lp263:	.word Lv99
Lp264:	.word Lv137
Lp265:	.word Ll216
Lp266:	.word Lv138-1
Lp267:	.word Ll218
Lp269:	.word Lv52
Lp270:	.word Lr80
Lp271:	.word _5ERET
Lp272:	.word Lv51
Lp274:	.word Lv100
Lp275:	.word Lv140-1
Lp278:	.word Lv139-8
Lp279:	.word Lv50
Lp281:	.word Lv141-1
Lp282:	.word Lv148
Lk23:
	swap cld sa dd
	ldt Lp284
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp285
	jpl i Lp271
	sta ,b -119
Ll232:
Ll231:
	lda ,b -116
	ldt i Lp287
	skp da eql st
	jmp Ll234
	saa 3
	swap cld sa dd
	ldt Lp289
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp285
	jpl i Lp271
	sta ,b -119
Ll234:
Ll233:
	lda ,b -116
	ldt i Lp290
	skp da eql st
	jmp Ll236
	saa 6
	swap cld sa dd
	ldt Lp292
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp285
	jpl i Lp271
	sta ,b -119
Ll236:
Ll235:
	ldx ,b -121
	lda ,x i Lp293
	ldt i Lp294
	skp da eql st
	jmp Ll238
	sax 0
	ldt Lp274
	lbyt
	ldx ,b -119
	ldt Lp263
	sbyt
	copy ad1 sx da
	sta ,b -119
	saa 8
	swap cld sa dd
	ldt Lp296
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp285
	jpl i Lp271
	sta ,b -119
Ll238:
Ll237:
Ll218:
Ll217:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp264
	skp dx eql st
	jmp i Lp297
Ll216:
Ll213:
Ll214:
	lda ,b -119
	ldt ,b -118
	skp da eql st
	jmp Ll240
	saa 8
	swap cld sa dd
	ldt Lp299
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp285
	jpl i Lp271
	sta ,b -119
Ll240:
Ll239:
	lda i Lp300
	jaf Ll242
	lda ,b -119
	sub ,b -118
	skp lst sa
	jmp Ll244
	lda i Lp269
	ldx ,b -119
	ldt Lp263
	sbyt
	copy ad1 sx da
	sta ,b -119
Ll244:
Ll243:
	saa 7
	swap cld sa dd
	ldt Lp303
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp285
	jpl i Lp271
	sta ,b -119
Ll242:
Ll241:
	lda ,b -119
	sub ,b -118
	sta ,b -117
	sax 3
	ldt Lp263
	sbyt
	lda ,b -119
	jpl i Lp304
Lp284:	.word Lt14
Lp285:	.word Lr83
Lp287:	.word Lv149
Lp289:	.word Lt15
Lp290:	.word Lv147
Lp292:	.word Lt16
Lp293:	.word Lv143-1
Lp294:	.word Lv144
Lp296:	.word Lt17
Lp297:	.word Ll215
Lp299:	.word Lt18
Lp300:	.word Lv146
Lp303:	.word Lt19
Lp304:	.word _5LEAV
Lt14:
	.word 0x7570
Lt15:
	.word 0x646f
	.word 0x776e
Lt16:
	.word 0x756e
	.word 0x6b6e
	.word 0x6f77
	.word 0x6e00
Lt17:
	.word 0x286c
	.word 0x6561
	.word 0x726e
	.word 0x6564
	.word 0x2900
Lt18:
	.word 0x6e6f
	.word 0x2074
	.word 0x7275
	.word 0x6e6b
	.word 0x7300
Lt19:
	.word 0x5b6c
	.word 0x6f63
	.word 0x6b65
	.word 0x645d
Lr91:			# BUILDSEATS
Ll278:
	copy ad1 sl dx
	jpl i Lp305
	.word 10
	lda i Lp306
	sax 0
	ldt Lp307
	sbyt
	sax 1
	ldt Lp307
	saa 0
	sbyt
	saa 2
	sta ,b -119
	copy sa dx
	ldt Lp307
	saa 0
	sbyt
	aax 1
	ldt Lp307
	saa 0
	sbyt
	lda ,b -119
	aaa 2
	sta ,b -118
	sta ,b -119
	saa 1
	sta ,b -121
	ldt i Lp308
	skp dt gre sa
	jmp i Lp309
Ll248:
	ldx ,b -121
	lda ,x i Lp310
	sat 1
	skp da eql st
	jmp i Lp311
	lda ,b -119
	sub ,b -118
	skp lst sa
	jmp Ll253
	lda i Lp313
	ldx ,b -119
	ldt Lp307
	sbyt
	copy ad1 sx da
	sta ,b -119
Ll253:
Ll252:
	lda ,b -119
	sta ,b -116
	ldx ,b -121
	lda ,x i Lp314
	skp lst sa
	jmp Ll255
	saa 1
	sta ,b -120
	lda ,x i Lp314
	sta ,b -115
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll259
Ll258:
	lda ,b -121
	sha 4
	add ,b -120
	copy sa dx
	ldt Lp317
	lbyt
	ldx ,b -119
	ldt Lp307
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -115
	skp dx eql st
	jmp Ll258
Ll259:
Ll256:
Ll257:
Ll255:
Ll254:
Ll260:
	lda ,b -119
	sub ,b -116
	sta ,b -114
	lda i Lp318
	aaa 1
	copy sa dt
	lda ,b -114
	skp da lst st
	jmp Ll261
	sax 0
	ldt Lp320
	lbyt
	ldx ,b -119
	ldt Lp307
	sbyt
	copy ad1 sx da
	sta ,b -119
	jmp Ll260
Ll261:
	lda ,b -119
	sta ,b -116
	ldx ,b -121
	lda ,x i Lp321
	skp lst sa
	jmp Ll263
	saa 1
	sta ,b -120
	lda ,x i Lp321
	sta ,b -114
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll267
Ll266:
	lda ,b -121
	sha 4
	add ,b -120
	copy sa dx
	ldt Lp324
	lbyt
	ldx ,b -119
	ldt Lp307
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -114
	jmp Lk25
Lp305:	.word _5ENTR
Lp306:	.word Lv32
Lp307:	.word Lv99
Lp308:	.word Lv47
Lp309:	.word Ll249
Lp310:	.word Lv55-1
Lp311:	.word Ll251
Lp313:	.word Lv52
Lp314:	.word Lv54-1
Lp317:	.word Lv53-8
Lp318:	.word Lv50
Lp320:	.word Lv100
Lp321:	.word Lv58-1
Lp324:	.word Lv57-8
Lk25:
	skp dx eql st
	jmp Ll266
Ll267:
Ll264:
Ll265:
Ll263:
Ll262:
Ll268:
	lda ,b -119
	sub ,b -116
	sta ,b -113
	lda i Lp318
	aaa 1
	copy sa dt
	lda ,b -113
	skp da lst st
	jmp Ll269
	sax 0
	ldt Lp320
	lbyt
	ldx ,b -119
	ldt Lp307
	sbyt
	copy ad1 sx da
	sta ,b -119
	jmp Ll268
Ll269:
	ldx ,b -121
	lda ,x i Lp326
	skp lst sa
	jmp Ll271
	saa 1
	sta ,b -120
	lda ,x i Lp326
	sta ,b -113
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll275
Ll274:
	lda ,b -121
	sha 3
	add ,b -120
	copy sa dx
	ldt Lp329
	lbyt
	ldx ,b -119
	ldt Lp307
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -113
	skp dx eql st
	jmp Ll274
Ll275:
Ll272:
Ll273:
Ll271:
Ll270:
Ll251:
Ll250:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp308
	skp dx eql st
	jmp i Lp330
Ll249:
Ll246:
Ll247:
	lda ,b -119
	ldt ,b -118
	skp da eql st
	jmp Ll277
	saa 9
	swap cld sa dd
	ldt Lp332
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp333
	jpl i Lp334
	sta ,b -119
Ll277:
Ll276:
	sub ,b -118
	sta ,b -117
	sax 3
	ldt Lp307
	sbyt
	lda ,b -119
	jpl i Lp335
Lp326:	.word Lv63-1
Lp329:	.word Lv62-4
Lp330:	.word Ll248
Lp332:	.word Lt20
Lp333:	.word Lr83
Lp334:	.word _5ERET
Lp335:	.word _5LEAV
Lt20:
	.word 0x6e6f
	.word 0x206d
	.word 0x656d
	.word 0x6265
	.word 0x7273
Lr92:			# BUILDMAP
Ll295:
	copy ad1 sl dx
	jpl i Lp336
	.word 7
	lda i Lp337
	sax 0
	ldt Lp338
	sbyt
	sax 1
	ldt Lp338
	saa 0
	sbyt
	saa 2
	sta ,b -120
	copy sa dx
	ldt Lp338
	saa 0
	sbyt
	aax 1
	ldt Lp338
	saa 0
	sbyt
	lda ,b -120
	aaa 2
	sta ,b -119
	sta ,b -120
	saa 7
	swap cld sa dd
	ldt Lp339
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	jpl i Lp340
	jpl i Lp341
	sta ,b -120
	lda i Lp342
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp343
	jpl i Lp341
	sta ,b -120
	saa 2
	swap cld sa dd
	ldt Lp344
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	jpl i Lp340
	jpl i Lp341
	sta ,b -120
	sta ,b -116
	saa 1
	sta ,b -121
	ldt i Lp345
	skp dt gre sa
	jmp Ll282
Ll281:
	ldx ,b -121
	lda ,x i Lp347
	jaz Ll284
	lda ,b -120
	ldt ,b -116
	skp dt lst sa
	jmp Ll286
	sax 0
	ldt Lp350
	lbyt
	ldx ,b -120
	ldt Lp338
	sbyt
	copy ad1 sx da
	sta ,b -120
	sax 0
	ldt Lp350
	lbyt
	ldx ,b -120
	ldt Lp338
	sbyt
	copy ad1 sx da
	sta ,b -120
Ll286:
Ll285:
	ldx ,b -121
	lda ,x i Lp347
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp343
	jpl i Lp359
	sta ,b -120
	sax 0
	ldt Lp350
	lbyt
	ldx ,b -120
	ldt Lp338
	sbyt
	copy ad1 sx da
	sta ,b -120
	ldx ,b -121
	lda ,x i Lp351
	sta ,b -117
	ldt i Lp352
	skp da eql st
	jmp Ll288
	saa 1
	swap cld sa dd
	ldt Lp354
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	jpl i Lp358
	jpl i Lp359
	sta ,b -120
Ll288:
Ll287:
	lda ,b -117
	ldt i Lp355
	skp da eql st
	jmp Ll290
	saa 3
	swap cld sa dd
	ldt Lp357
	ldx ,b -126
	stf ,x 6
	jmp Lk27
Lp336:	.word _5ENTR
Lp337:	.word _KMAP
Lp338:	.word Lv99
Lp339:	.word Lt21
Lp340:	.word Lr83
Lp341:	.word _5ERET
Lp342:	.word Lv178
Lp343:	.word Lr81
Lp344:	.word Lt22
Lp345:	.word Lv137
Lp347:	.word Lv138-1
Lp350:	.word Lv100
Lp351:	.word Lv141-1
Lp352:	.word Lv148
Lp354:	.word Lt23
Lp355:	.word Lv149
Lp357:	.word Lt24
Lk27:
	lda ,b -120
	sta ,x 9
	jpl i Lp340
	jpl i Lp341
	sta ,b -120
Ll290:
Ll289:
	lda ,b -117
	ldt i Lp360
	skp da eql st
	jmp Ll292
	saa 6
	swap cld sa dd
	ldt Lp362
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	jpl i Lp340
	jpl i Lp341
	sta ,b -120
Ll292:
Ll291:
Ll284:
Ll283:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp345
	skp dx eql st
	jmp Ll281
Ll282:
Ll279:
Ll280:
	lda ,b -120
	ldt ,b -116
	skp da eql st
	jmp Ll294
	saa 9
	swap cld sa dd
	ldt Lp364
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	jpl i Lp340
	jpl i Lp341
	sta ,b -120
Ll294:
Ll293:
	sub ,b -119
	sta ,b -118
	sax 3
	ldt Lp338
	sbyt
	lda ,b -120
	jpl i Lp365
Lp358:	.word Lr83
Lp359:	.word _5ERET
Lp360:	.word Lv147
Lp362:	.word Lt25
Lp364:	.word Lt26
Lp365:	.word _5LEAV
Lt21:
	.word 0x7468
	.word 0x6973
	.word 0x2069
	.word 0x7320
Lt22:
	.word 0x202d
	.word 0x2000
Lt23:
	.word 0x7570
Lt24:
	.word 0x646f
	.word 0x776e
Lt25:
	.word 0x756e
	.word 0x6b6e
	.word 0x6f77
	.word 0x6e00
Lt26:
	.word 0x6f6e
	.word 0x2069
	.word 0x7473
	.word 0x206f
	.word 0x776e
Lr93:			# FORGETREMOTE
Ll302:
	copy ad1 sl dx
	jpl i Lp366
	.word 2
	saa 1
	sta ,b -121
	ldt i Lp367
	skp dt gre sa
	jmp Ll299
Ll298:
	ldx ,b -121
	lda ,x i Lp369
	ldt ,b -122
	skp da eql st
	jmp Ll301
	stz ,x i Lp369
	stz ,x i Lp371
	stz ,x i Lp372
Ll301:
Ll300:
	copy ad1 sx da
	sta ,b -121
	ldt i Lp367
	skp dx eql st
	jmp Ll298
Ll299:
Ll296:
Ll297:
	jpl i Lp373
Lp366:	.word _5ENTR
Lp367:	.word Lv155
Lp369:	.word Lv156-1
Lp371:	.word Lv158-1
Lp372:	.word Lv160-1
Lp373:	.word _5LEAV
Lr94:			# BUILDMEMBERS
Ll323:
	copy ad1 sl dx
	jpl i Lp374
	.word 9
	lda i Lp375
	sax 0
	ldt Lp376
	sbyt
	sax 1
	ldt Lp376
	saa 0
	sbyt
	saa 2
	sta ,b -119
	copy sa dx
	ldt Lp376
	saa 0
	sbyt
	aax 1
	ldt Lp376
	saa 0
	sbyt
	lda ,b -119
	aaa 2
	sta ,b -118
	sta ,b -119
	stz ,b -117
	saa 1
	sta ,b -121
	ldt i Lp377
	skp dt gre sa
	jmp Ll306
Ll305:
	ldx ,b -121
	lda ,x i Lp379
	sat 1
	skp da eql st
	jmp Ll308
	lda ,x i Lp381
	add ,x i Lp382
	aaa 1
	sta ,b -116
	lda ,b -117
	skp lst sa
	jmp Ll310
	lda ,b -116
	aaa 1
	sta ,b -116
Ll310:
Ll309:
	lda ,b -117
	add ,b -116
	ldt Lp384
	skp dt gre sa
	jmp Ll312
	lda ,b -117
	skp lst sa
	jmp Ll314
	sax 0
	ldt Lp387
	lbyt
	ldx ,b -119
	ldt Lp376
	sbyt
	copy ad1 sx da
	sta ,b -119
	lda ,b -117
	aaa 1
	sta ,b -117
Ll314:
Ll313:
	saa 1
	sta ,b -120
	ldx ,b -121
	lda ,x i Lp381
	sta ,b -115
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll318
Ll317:
	lda ,b -121
	sha 4
	add ,b -120
	copy sa dx
	ldt Lp389
	lbyt
	ldx ,b -119
	ldt Lp376
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -115
	skp dx eql st
	jmp Ll317
Ll318:
Ll315:
Ll316:
	sax 0
	ldt Lp390
	lbyt
	ldx ,b -119
	ldt Lp376
	sbyt
	copy ad1 sx da
	sta ,b -119
	saa 1
	sta ,b -120
	ldx ,b -121
	lda ,x i Lp382
	sta ,b -114
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll322
Ll321:
	lda ,b -121
	sha 4
	add ,b -120
	copy sa dx
	ldt Lp392
	lbyt
	ldx ,b -119
	ldt Lp376
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -114
	jmp Lk30
Lp374:	.word _5ENTR
Lp375:	.word _KTRKMBR
Lp376:	.word Lv99
Lp377:	.word Lv47
Lp379:	.word Lv55-1
Lp381:	.word Lv54-1
Lp382:	.word Lv58-1
Lp384:	.word 250
Lp387:	.word Lv100
Lp389:	.word Lv53-8
Lp390:	.word Lv106
Lp392:	.word Lv57-8
Lk30:
	skp dx eql st
	jmp Ll321
Ll322:
Ll319:
Ll320:
	lda ,b -117
	add ,b -116
	sta ,b -117
Ll312:
Ll311:
Ll308:
Ll307:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp377
	skp dx eql st
	jmp Ll305
Ll306:
Ll303:
Ll304:
	lda ,b -117
	sax 3
	ldt Lp376
	sbyt
	lda ,b -119
	jpl i Lp393
Lp393:	.word _5LEAV
Lr95:			# TAKEMEMBERS
Ll358:
	copy ad1 sl dx
	jpl i Lp394
	.word 14
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp395
	jpl i Lp396
	lda ,b -121
	sta ,b -119
	lda ,b -121
	add ,b -120
	sta ,b -118
Ll324:
	lda ,b -119
	ldt ,b -118
	skp da lst st
	jmp i Lp397
Ll326:
	lda ,b -119
	ldt ,b -118
	skp da lst st
	jmp Ll327
	copy sa dx
	ldt Lp399
	lbyt
	sax 0
	ldt Lp400
	sta ,b -110
	lbyt
	copy sa dt
	lda ,b -110
	skp da eql st
	jmp Ll327
	lda ,b -119
	aaa 1
	sta ,b -119
	jmp Ll326
Ll327:
	lda ,b -119
	sta ,b -117
Ll328:
	lda ,b -119
	ldt ,b -118
	skp da lst st
	jmp Ll329
	copy sa dx
	ldt Lp399
	lbyt
	sax 0
	ldt Lp402
	sta ,b -110
	lbyt
	copy sa dt
	lda ,b -110
	skp da ueq st
	jmp Ll329
	ldx ,b -119
	ldt Lp399
	lbyt
	sax 0
	ldt Lp400
	sta ,b -110
	lbyt
	copy sa dt
	lda ,b -110
	skp da ueq st
	jmp Ll329
	lda ,b -119
	aaa 1
	sta ,b -119
	jmp Ll328
Ll329:
	lda ,b -119
	sub ,b -117
	sta ,b -116
	stz ,b -111
	stz ,b -114
	lda ,b -119
	ldt ,b -118
	skp da lst st
	jmp Ll331
	copy sa dx
	ldt Lp399
	lbyt
	sax 0
	ldt Lp402
	sta ,b -110
	lbyt
	copy sa dt
	lda ,b -110
	skp da eql st
	jmp Ll333
	lda ,b -119
	aaa 1
	sta ,b -119
	sta ,b -115
Ll334:
	lda ,b -119
	ldt ,b -118
	skp da lst st
	jmp Ll335
	copy sa dx
	ldt Lp399
	lbyt
	sax 0
	ldt Lp400
	sta ,b -110
	lbyt
	copy sa dt
	lda ,b -110
	skp da ueq st
	jmp Ll335
	lda ,b -119
	aaa 1
	sta ,b -119
	jmp Ll334
Ll335:
	lda ,b -119
	sub ,b -115
	sta ,b -114
	saa 1
	sta ,b -111
Ll333:
Ll332:
Ll331:
Ll330:
	lda ,b -111
	jaz Ll337
	lda ,b -116
	skp lst sa
	jmp Ll339
	ldt i Lp408
	jmp Lk32
Lp394:	.word _5ENTR
Lp395:	.word Lr93
Lp396:	.word _5ERET
Lp397:	.word Ll325
Lp399:	.word Lv97
Lp400:	.word Lv100
Lp402:	.word Lv106
Lp408:	.word Lv50
Lk32:
	skp dt gre sa
	jmp Ll339
	lda ,b -114
	skp lst sa
	jmp Ll339
	skp dt gre sa
	jmp Ll339
	stz ,b -113
	saa 1
	sta ,b -112
	ldt i Lp410
	skp dt gre sa
	jmp Ll343
Ll342:
	ldx ,b -112
	lda ,x i Lp412
	jaf Ll345
	lda ,b -113
	jaf Ll347
	copy sx da
	sta ,b -113
Ll347:
Ll346:
Ll345:
Ll344:
	ldx ,b -112
	copy ad1 sx da
	sta ,b -112
	ldt i Lp410
	skp dx eql st
	jmp Ll342
Ll343:
Ll340:
Ll341:
	lda ,b -113
	jaz Ll349
	lda ,b -122
	ldx ,b -113
	sta ,x i Lp412
	saa 1
	sta ,b -112
	ldt ,b -116
	skp dt gre sa
	jmp Ll353
Ll352:
	lda ,b -117
	add ,b -112
	aaa -1
	sta ,b -110
	lda ,b -113
	sha 4
	add ,b -112
	sta ,b -109
	ldx ,b -110
	ldt Lp399
	lbyt
	ldx ,b -109
	ldt Lp417
	sbyt
	ldx ,b -112
	copy ad1 sx da
	sta ,b -112
	ldt ,b -116
	skp dx eql st
	jmp Ll352
Ll353:
Ll350:
Ll351:
	lda ,b -116
	ldx ,b -113
	sta ,x i Lp418
	saa 1
	sta ,b -112
	ldt ,b -114
	skp dt gre sa
	jmp Ll357
Ll356:
	lda ,b -115
	add ,b -112
	aaa -1
	sta ,b -110
	lda ,b -113
	sha 4
	add ,b -112
	sta ,b -109
	ldx ,b -110
	ldt Lp399
	lbyt
	ldx ,b -109
	ldt Lp420
	sbyt
	ldx ,b -112
	copy ad1 sx da
	sta ,b -112
	ldt ,b -114
	skp dx eql st
	jmp Ll356
Ll357:
Ll354:
Ll355:
	lda ,b -114
	ldx ,b -113
	sta ,x i Lp421
Ll349:
Ll348:
Ll339:
Ll338:
Ll337:
Ll336:
	jmp i Lp422
Ll325:
	jpl i Lp423
Lp410:	.word Lv155
Lp412:	.word Lv156-1
Lp417:	.word Lv157-8
Lp418:	.word Lv158-1
Lp420:	.word Lv159-8
Lp421:	.word Lv160-1
Lp422:	.word Ll324
Lp423:	.word _5LEAV
Lr96:			# SAMEROOM
Ll367:
	copy ad1 sl dx
	jpl i Lp424
	.word 7
	ldx ,b -122
	lda ,x i Lp425
	ldx ,b -121
	ldt ,x i Lp425
	skp da ueq st
	jmp Ll360
	saa 0
	jpl i Lp427
Ll360:
Ll359:
	saa 1
	sta ,b -119
	ldx ,b -122
	lda ,x i Lp425
	sta ,b -118
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll364
Ll363:
	lda ,b -122
	sha 4
	add ,b -119
	sta ,b -117
	lda ,b -121
	sha 4
	add ,b -119
	sta ,b -116
	ldx ,b -117
	ldt Lp429
	lbyt
	ldx ,b -116
	ldt Lp429
	sta ,b -117
	lbyt
	copy sa dt
	lda ,b -117
	skp da ueq st
	jmp Ll366
	saa 0
	jpl i Lp427
Ll366:
Ll365:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll363
Ll364:
Ll361:
Ll362:
	saa 1
	jpl i Lp427
Lp424:	.word _5ENTR
Lp425:	.word Lv58-1
Lp427:	.word _5LEAV
Lp429:	.word Lv57-8
Lr97:			# FINDTOPIC
Ll382:
	copy ad1 sl dx
	jpl i Lp431
	.word 8
	saa 1
	sta ,b -120
	ldt i Lp432
	skp dt gre sa
	jmp Ll371
Ll370:
	ldx ,b -120
	lda ,x i Lp434
	ldx ,b -122
	ldt ,x i Lp435
	skp da eql st
	jmp Ll373
	saa 1
	sta ,b -118
	saa 1
	sta ,b -119
	ldx ,b -120
	lda ,x i Lp434
	sta ,b -117
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll377
Ll376:
	lda ,b -120
	sha 4
	add ,b -119
	sta ,b -116
	lda ,b -122
	sha 4
	add ,b -119
	sta ,b -115
	ldx ,b -116
	ldt Lp438
	lbyt
	ldx ,b -115
	ldt Lp439
	sta ,b -116
	lbyt
	copy sa dt
	lda ,b -116
	skp da ueq st
	jmp Ll379
	stz ,b -118
Ll379:
Ll378:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -117
	skp dx eql st
	jmp Ll376
Ll377:
Ll374:
Ll375:
	lda ,b -118
	jaz Ll381
	lda ,b -120
	jpl i Lp442
Ll381:
Ll380:
Ll373:
Ll372:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp432
	skp dx eql st
	jmp Ll370
Ll371:
Ll368:
Ll369:
	saa 0
	jpl i Lp442
Lp431:	.word _5ENTR
Lp432:	.word Lv67
Lp434:	.word Lv69-1
Lp435:	.word Lv58-1
Lp438:	.word Lv68-8
Lp439:	.word Lv57-8
Lp442:	.word _5LEAV
Lr98:			# CLAIMTOPIC
Ll395:
	copy ad1 sl dx
	jpl i Lp443
	.word 7
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp444
	jpl i Lp445
	sta ,b -120
	jaz Ll384
	jpl i Lp447
Ll384:
Ll383:
	saa 1
	sta ,b -120
	ldt i Lp448
	skp dt gre sa
	jmp Ll388
Ll387:
	ldx ,b -120
	lda ,x i Lp450
	jaf Ll390
	saa 1
	sta ,b -119
	ldx ,b -122
	lda ,x i Lp452
	sta ,b -118
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll394
Ll393:
	lda ,b -122
	sha 4
	add ,b -119
	sta ,b -117
	lda ,b -120
	sha 4
	add ,b -119
	sta ,b -116
	ldx ,b -117
	ldt Lp454
	lbyt
	ldx ,b -116
	ldt Lp455
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll393
Ll394:
Ll391:
Ll392:
	ldx ,b -122
	lda ,x i Lp452
	ldx ,b -120
	sta ,x i Lp450
	stz ,x i Lp456
	lda i Lp457
	sta ,x i Lp458
	stz ,x i Lp459
	copy sx da
	jpl i Lp447
Ll390:
Ll389:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp448
	skp dx eql st
	jmp Ll387
Ll388:
Ll385:
Ll386:
	saa 0
	jpl i Lp447
Lp443:	.word _5ENTR
Lp444:	.word Lr97
Lp445:	.word _5ERET
Lp447:	.word _5LEAV
Lp448:	.word Lv67
Lp450:	.word Lv69-1
Lp452:	.word Lv58-1
Lp454:	.word Lv57-8
Lp455:	.word Lv68-8
Lp456:	.word Lv72-1
Lp457:	.word Lv75
Lp458:	.word Lv77-1
Lp459:	.word Lv74-1
Lr99:			# FINDROOMNAMED
Ll412:
	copy ad1 sl dx
	jpl i Lp460
	.word 8
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll397
	saa 0
	jpl i Lp462
Ll397:
Ll396:
	saa 1
	sta ,b -119
	ldt i Lp463
	skp dt gre sa
	jmp Ll401
Ll400:
	ldx ,b -119
	lda ,x i Lp465
	ldt ,b -121
	skp da eql st
	jmp Ll403
	saa 1
	sta ,b -117
	saa 1
	sta ,b -118
	skp dt gre sa
	jmp Ll407
Ll406:
	lda ,b -119
	sha 4
	add ,b -118
	sta ,b -116
	lda ,b -122
	add ,b -118
	aaa -1
	sta ,b -115
	ldx ,b -116
	ldt Lp468
	lbyt
	ldx ,b -115
	ldt Lp469
	sta ,b -116
	lbyt
	copy sa dt
	lda ,b -116
	skp da ueq st
	jmp Ll409
	stz ,b -117
Ll409:
Ll408:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll406
Ll407:
Ll404:
Ll405:
	lda ,b -117
	jaz Ll411
	lda ,b -119
	jpl i Lp462
Ll411:
Ll410:
Ll403:
Ll402:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp463
	skp dx eql st
	jmp Ll400
Ll401:
Ll398:
Ll399:
	saa 0
	jpl i Lp462
Lp460:	.word _5ENTR
Lp462:	.word _5LEAV
Lp463:	.word Lv67
Lp465:	.word Lv69-1
Lp468:	.word Lv68-8
Lp469:	.word Lv97
Lr100:			# CLAIMROOMNAMED
Ll429:
	copy ad1 sl dx
	jpl i Lp472
	.word 7
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp473
	jpl i Lp474
	sta ,b -119
	jaz Ll414
	jpl i Lp476
Ll414:
Ll413:
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll416
	saa 0
	jpl i Lp476
Ll416:
Ll415:
	lda ,b -121
	sat 16
	skp dt lst sa
	jmp Ll418
	saa 0
	jpl i Lp476
Ll418:
Ll417:
	saa 1
	sta ,b -119
	ldt i Lp479
	skp dt gre sa
	jmp Ll422
Ll421:
	ldx ,b -119
	lda ,x i Lp481
	jaf Ll424
	saa 1
	sta ,b -118
	ldt ,b -121
	skp dt gre sa
	jmp Ll428
Ll427:
	lda ,b -122
	add ,b -118
	aaa -1
	sta ,b -117
	lda ,b -119
	sha 4
	add ,b -118
	sta ,b -116
	ldx ,b -117
	ldt Lp484
	lbyt
	ldx ,b -116
	ldt Lp485
	sbyt
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll427
Ll428:
Ll425:
Ll426:
	lda ,b -121
	ldx ,b -119
	sta ,x i Lp481
	stz ,x i Lp486
	lda i Lp487
	sta ,x i Lp488
	stz ,x i Lp489
	copy sx da
	jpl i Lp476
Ll424:
Ll423:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp479
	skp dx eql st
	jmp Ll421
Ll422:
Ll419:
Ll420:
	saa 0
	jpl i Lp476
Lp472:	.word _5ENTR
Lp473:	.word Lr99
Lp474:	.word _5ERET
Lp476:	.word _5LEAV
Lp479:	.word Lv67
Lp481:	.word Lv69-1
Lp484:	.word Lv97
Lp485:	.word Lv68-8
Lp486:	.word Lv72-1
Lp487:	.word Lv75
Lp488:	.word Lv77-1
Lp489:	.word Lv74-1
Lr101:			# MAKEHISTFILE
Ll446:
	copy ad1 sl dx
	jpl i Lp490
	.word 4
	saa 1
	sta ,b -121
	ldt i Lp491
	skp dt gre sa
	jmp Ll433
Ll432:
	ldx ,b -121
	aax -1
	stx ,b -119
	sax 0
	ldt Lp493
	lbyt
	ldx ,b -119
	ldt Lp494
	sbyt
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp491
	skp dx eql st
	jmp Ll432
Ll433:
Ll430:
Ll431:
	stz ,b -120
	saa 1
	sta ,b -121
	ldt i Lp495
	skp dt gre sa
	jmp Ll437
Ll436:
	ldx ,b -121
	aax -1
	ldt Lp497
	lbyt
	ldx ,b -120
	ldt Lp494
	sbyt
	copy ad1 sx da
	sta ,b -120
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp495
	skp dx eql st
	jmp Ll436
Ll437:
Ll434:
Ll435:
	saa 1
	sta ,b -121
Ll440:
	ldx ,b -121
	aax -1
	ldt Lp498
	lbyt
	ldx ,b -120
	ldt Lp494
	sbyt
	copy ad1 sx da
	sta ,b -120
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	sat 5
	skp dx eql st
	jmp Ll440
Ll441:
Ll438:
Ll439:
	lda i Lp499
	add ,b -122
	ldx ,b -120
	ldt Lp494
	sbyt
	copy ad1 sx da
	sta ,b -120
	sax 0
	ldt Lp500
	lbyt
	ldx ,b -120
	ldt Lp494
	sbyt
	copy ad1 sx da
	sta ,b -120
	saa 1
	sta ,b -121
Ll444:
	ldx ,b -121
	aax -1
	ldt Lp501
	lbyt
	ldx ,b -120
	ldt Lp494
	sbyt
	copy ad1 sx da
	sta ,b -120
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	sat 4
	skp dx eql st
	jmp Ll444
Ll445:
Ll442:
Ll443:
	ldx ,b -122
	lda ,x i Lp502
	.word 0154760
	std i Lp503
	lda Lp504
	sta ,b -119
	copy sb da
	aaa -119
	ldx ,b -126
	sta ,x 6
	saa 63
	swap cld sa dd
	ldt Lp494
	stf ,x 7
	lda Lp505
	sta ,x 10
	lda Lp503
	sta ,x 11
	jpl i Lp506
	jpl i Lp507
	jpl i Lp508
Lp490:	.word _5ENTR
Lp491:	.word Lv218
Lp493:	.word Lv220
Lp494:	.word Lv219
Lp495:	.word Lv88
Lp497:	.word Lv87
Lp498:	.word Lv89
Lp499:	.word Lv104
Lp500:	.word Lv109
Lp501:	.word Lv90
Lp502:	.word Lv77-1
Lp503:	.word Lv78
Lp504:	.word 145
Lp505:	.word Lv221
Lp506:	.word _5MON_P
Lp507:	.word _5ERET
Lp508:	.word _5LEAV
Lr102:			# HISTOPEN
Ll467:
	copy ad1 sl dx
	jpl i Lp509
	.word 10
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll448
	saa 0
	jpl i Lp511
Ll448:
Ll447:
	ldx ,b -122
	lda ,x i Lp512
	jaz Ll450
	lda ,x i Lp512
	jpl i Lp527
Ll450:
Ll449:
	saa 1
	sta ,b -119
	ldt i Lp514
	skp dt gre sa
	jmp Ll454
Ll453:
	ldx ,b -119
	aax -1
	stx ,b -117
	ldx ,b -119
	aax -1
	stx ,b -116
	ldx ,b -117
	ldt Lp516
	lbyt
	ldx ,b -116
	ldt Lp517
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp514
	skp dx eql st
	jmp Ll453
Ll454:
Ll451:
Ll452:
	saa 1
	sta ,b -119
Ll457:
	ldx ,b -119
	aax -1
	lda i Lp514
	add ,b -119
	aaa -1
	sta ,b -117
	ldt Lp518
	lbyt
	ldx ,b -117
	ldt Lp517
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	sat 5
	skp dx eql st
	jmp Ll457
Ll458:
Ll455:
Ll456:
	lda i Lp519
	add ,b -122
	ldx i Lp514
	aax 5
	ldt Lp517
	sbyt
	stz ,b -120
	jmp Ll459
Ll460:
	copy sl dx
	stx ,b -117
	sta ,b -123
	saa 1
	sta ,b -118
	jmp i ,b -117
Ll459:
	stz ,b -118
	lda i Lp514
	aaa 5
	swap cld sa dd
	ldt Lp517
	stf ,b -115
	ldf ,b -115
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp521
	stf ,x 9
	saa 2
	sta ,x 12
	jpl i Lp522
	jpl Ll460
	sta ,b -120
	lda ,b -118
	jaz Ll462
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp524
	jpl Ll460
	jmp Ll463
Ll464:
	copy sl dx
	stx ,b -116
	sta ,b -123
	saa 1
	sta ,b -118
	jmp i ,b -116
Ll463:
	stz ,b -118
	lda i Lp514
	aaa 5
	swap cld sa dd
	ldt Lp517
	stf ,b -115
	ldf ,b -115
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp521
	stf ,x 9
	saa 2
	sta ,x 12
	jpl i Lp522
	jpl Ll464
	sta ,b -120
Ll462:
Ll461:
	lda ,b -118
	jmp Lk40
Lp509:	.word _5ENTR
Lp511:	.word _5LEAV
Lp512:	.word Lv79-1
Lp514:	.word Lv88
Lp516:	.word Lv87
Lp517:	.word Lv86
Lp518:	.word Lv89
Lp519:	.word Lv104
Lp521:	.word Lv90
Lp522:	.word _MON50
Lp524:	.word Lr101
Lk40:
	jaz Ll466
	stz ,b -120
Ll466:
Ll465:
	lda ,b -120
	ldx ,b -122
	sta ,x i Lp512
	jpl i Lp511
Lp527:	.word _5LEAV
Lr103:			# HISTSAVE
Ll486:
	copy ad1 sl dx
	jpl i Lp528
	.word 12
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll469
	jpl i Lp530
Ll469:
Ll468:
	ldx ,b -126
	sta ,x 6
	jpl i Lp531
	jpl i Lp532
	sta ,b -118
	saa 17
	swap cld sa dd
	ldt Lp533
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	jpl i Lp534
	jpl i Lp532
	saa 17
	swap cld sa dd
	ldt Lp535
	ldx ,b -126
	stf ,x 6
	lda ,b -118
	sta ,x 9
	jpl i Lp534
	jpl i Lp532
	lda ,b -118
	jaf Ll471
	jpl i Lp530
Ll471:
Ll470:
	ldx ,b -121
	lda ,x i Lp537
	sta ,b -113
	lda ,b -119
	sta ,b -112
	lda ,b -113
	sat 16
	skp dt lst sa
	jmp Ll473
	saa 16
	sta ,b -113
Ll473:
Ll472:
	add i Lp539
	add ,b -112
	ldt i Lp540
	skp dt lst sa
	jmp Ll475
	copy st da
	sub i Lp539
	sub ,b -113
	sta ,b -112
Ll475:
Ll474:
	ldx ,b -122
	lda ,x i Lp542
	sta ,b -115
	sax 0
	sta ,x i Lp543
	lda ,b -113
	sax 1
	sta ,x i Lp543
	lda ,b -112
	sax 2
	sta ,x i Lp543
	saa 6
	swap cld sa dd
	ldt Lp544
	ldx ,b -126
	stf ,x 6
	jpl i Lp545
	jpl i Lp532
	lda i Lp546
	sax 3
	sta ,x i Lp543
	sax 1
	lda ,x i Lp544
	sax 4
	sta ,x i Lp543
	sax 2
	lda ,x i Lp544
	sax 5
	sta ,x i Lp543
	sax 3
	lda ,x i Lp544
	sax 6
	sta ,x i Lp543
	sax 4
	lda ,x i Lp544
	sax 7
	sta ,x i Lp543
	sax 5
	lda ,x i Lp544
	sax 8
	sta ,x i Lp543
	sax 6
	lda ,x i Lp544
	sax 9
	sta ,x i Lp543
	lda i Lp539
	sta ,b -116
	saa 1
	sta ,b -117
	ldt ,b -113
	skp dt gre sa
	jmp Ll479
Ll478:
	lda ,b -121
	sha 4
	add ,b -117
	copy sa dx
	ldt Lp548
	lbyt
	ldx ,b -116
	sta ,x i Lp543
	copy ad1 sx da
	sta ,b -116
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -113
	skp dx eql st
	jmp Ll478
Ll479:
Ll476:
Ll477:
	saa 1
	sta ,b -117
	jmp Lk42
Lp528:	.word _5ENTR
Lp530:	.word _5LEAV
Lp531:	.word Lr102
Lp532:	.word _5ERET
Lp533:	.word Lt27
Lp534:	.word Lr74
Lp535:	.word Lt28
Lp537:	.word Lv54-1
Lp539:	.word Lv83
Lp540:	.word Lv80
Lp542:	.word Lv74-1
Lp543:	.word Lv81
Lp544:	.word Lv85
Lp545:	.word _MN113
Lp546:	.word Lv82
Lp548:	.word Lv53-8
Lk42:
	ldt ,b -112
	skp dt gre sa
	jmp Ll483
Ll482:
	lda ,b -120
	add ,b -117
	aaa -1
	copy sa dx
	ldt Lp550
	lbyt
	ldx ,b -116
	sta ,x i Lp543
	copy ad1 sx da
	sta ,b -116
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -112
	skp dx eql st
	jmp Ll482
Ll483:
Ll480:
Ll481:
	lda ,b -115
	.word 0154760
	ldx ,b -122
	ldt ,x i Lp551
	rdiv st
	mpy ,x i Lp551
	sta ,b -111
	lda ,b -115
	sub ,b -111
	sta ,b -114
	jmp Ll484
Ll485:
	copy sl dx
	stx ,b -111
	sta ,b -123
	stz ,b -118
	jmp i ,b -111
Ll484:
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	lda Lp553
	swap cld sa dd
	ldt Lp543
	stf ,x 8
	lda ,b -114
	sta ,x 11
	lda i Lp540
	sta ,x 12
	jpl i Lp554
	jpl Ll485
	lda ,b -115
	aaa 1
	ldx ,b -122
	sta ,x i Lp542
	jpl i Lp530
Lp550:	.word Lv97
Lp551:	.word Lv77-1
Lp553:	.word 255
Lp554:	.word _MN120
Lt27:
	.word 0x5356
	.word 0x2068
	.word 0x6973
	.word 0x7420
	.word 0x736c
	.word 0x6f74
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt28:
	.word 0x5356
	.word 0x2068
	.word 0x6973
	.word 0x7420
	.word 0x6465
	.word 0x7620
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lr104:			# SAMEROOMAS
Ll495:
	copy ad1 sl dx
	jpl i Lp556
	.word 7
	ldx ,b -122
	lda ,x i Lp557
	ldx ,b -121
	ldt ,x i Lp558
	skp da ueq st
	jmp Ll488
	saa 0
	jpl i Lp560
Ll488:
Ll487:
	saa 1
	sta ,b -119
	ldx ,b -122
	lda ,x i Lp557
	sta ,b -118
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll492
Ll491:
	lda ,b -122
	sha 4
	add ,b -119
	sta ,b -117
	lda ,b -121
	sha 4
	add ,b -119
	sta ,b -116
	ldx ,b -117
	ldt Lp562
	lbyt
	ldx ,b -116
	ldt Lp563
	sta ,b -117
	lbyt
	copy sa dt
	lda ,b -117
	skp da ueq st
	jmp Ll494
	saa 0
	jpl i Lp560
Ll494:
Ll493:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll491
Ll492:
Ll489:
Ll490:
	saa 1
	jpl i Lp560
Lp556:	.word _5ENTR
Lp557:	.word Lv58-1
Lp558:	.word Lv160-1
Lp560:	.word _5LEAV
Lp562:	.word Lv57-8
Lp563:	.word Lv159-8
Lr105:			# BUILDWHO
Ll530:
	copy ad1 sl dx
	jpl i Lp565
	.word 10
	lda i Lp566
	sax 0
	ldt Lp567
	sbyt
	sax 1
	ldt Lp567
	saa 0
	sbyt
	saa 2
	sta ,b -118
	copy sa dx
	ldt Lp567
	saa 0
	sbyt
	aax 1
	ldt Lp567
	saa 0
	sbyt
	lda ,b -118
	aaa 2
	sta ,b -117
	sta ,b -118
	stz ,b -116
	saa 1
	sta ,b -120
	ldt i Lp568
	skp dt gre sa
	jmp Ll499
Ll498:
	ldx ,b -120
	lda ,x i Lp570
	sat 1
	skp da eql st
	jmp Ll501
	copy sx da
	ldx ,b -126
	sta ,x 6
	lda ,b -122
	sta ,x 7
	jpl i Lp572
	jpl i Lp573
	jaz Ll503
	ldx ,b -120
	lda ,x i Lp575
	sta ,b -115
	lda ,b -116
	skp lst sa
	jmp Ll505
	lda ,b -115
	aaa 1
	sta ,b -115
Ll505:
Ll504:
	lda ,b -116
	add ,b -115
	ldt Lp577
	skp dt gre sa
	jmp Ll507
	lda ,b -116
	skp lst sa
	jmp Ll509
	sax 0
	ldt Lp580
	lbyt
	ldx ,b -118
	ldt Lp567
	sbyt
	copy ad1 sx da
	sta ,b -118
	lda ,b -116
	aaa 1
	sta ,b -116
Ll509:
Ll508:
	saa 1
	sta ,b -119
	ldx ,b -120
	lda ,x i Lp575
	sta ,b -114
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll513
Ll512:
	lda ,b -120
	sha 4
	add ,b -119
	copy sa dx
	ldt Lp582
	lbyt
	ldx ,b -118
	ldt Lp567
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -114
	skp dx eql st
	jmp Ll512
Ll513:
Ll510:
Ll511:
	ldx ,b -120
	lda ,x i Lp575
	add ,b -116
	sta ,b -116
Ll507:
Ll506:
Ll503:
Ll502:
Ll501:
Ll500:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp568
	skp dx eql st
	jmp Ll498
Ll499:
Ll496:
Ll497:
	saa 1
	sta ,b -120
	ldt i Lp583
	skp dt gre sa
	jmp Ll517
Ll516:
	ldx ,b -120
	lda ,x i Lp585
	jaz Ll519
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jmp Lk45
Lp565:	.word _5ENTR
Lp566:	.word _KWHO
Lp567:	.word Lv99
Lp568:	.word Lv47
Lp570:	.word Lv55-1
Lp572:	.word Lr96
Lp573:	.word _5ERET
Lp575:	.word Lv54-1
Lp577:	.word 250
Lp580:	.word Lv100
Lp582:	.word Lv53-8
Lp583:	.word Lv155
Lp585:	.word Lv156-1
Lk45:
	jpl i Lp587
	jpl i Lp573
	jaz Ll521
	ldx ,b -120
	lda ,x i Lp590
	aaa 8
	sta ,b -115
	add ,b -116
	ldt Lp591
	skp dt gre sa
	jmp Ll523
	lda ,b -116
	skp lst sa
	jmp Ll525
	sax 0
	ldt Lp580
	lbyt
	ldx ,b -118
	ldt Lp567
	sbyt
	copy ad1 sx da
	sta ,b -118
	lda ,b -116
	aaa 1
	sta ,b -116
Ll525:
Ll524:
	saa 1
	sta ,b -119
	ldx ,b -120
	lda ,x i Lp590
	sta ,b -113
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll529
Ll528:
	lda ,b -120
	sha 4
	add ,b -119
	copy sa dx
	ldt Lp595
	lbyt
	ldx ,b -118
	ldt Lp567
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -113
	skp dx eql st
	jmp Ll528
Ll529:
Ll526:
Ll527:
	sax 0
	ldt Lp596
	lbyt
	ldx ,b -118
	ldt Lp567
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -120
	lda ,x i Lp585
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp597
	jpl i Lp573
	sta ,b -118
	sub ,b -117
	sta ,b -116
Ll523:
Ll522:
Ll521:
Ll520:
Ll519:
Ll518:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp583
	skp dx eql st
	jmp Ll516
Ll517:
Ll514:
Ll515:
	lda ,b -118
	sub ,b -117
	sta ,b -116
	sax 3
	ldt Lp567
	sbyt
	lda ,b -118
	jpl i Lp598
Lp587:	.word Lr104
Lp590:	.word Lv158-1
Lp591:	.word 250
Lp595:	.word Lv157-8
Lp596:	.word Lv103
Lp597:	.word Lr81
Lp598:	.word _5LEAV
Lr106:			# BUILDTOPIC
Ll543:
	copy ad1 sl dx
	jpl i Lp599
	.word 7
	lda i Lp600
	sax 0
	ldt Lp601
	sbyt
	ldx ,b -122
	lda ,x i Lp602
	sax 1
	ldt Lp601
	sbyt
	saa 2
	sta ,b -119
	saa 1
	sta ,b -120
	ldx ,b -122
	lda ,x i Lp602
	sta ,b -116
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll534
Ll533:
	lda ,b -122
	sha 4
	add ,b -120
	copy sa dx
	ldt Lp604
	lbyt
	ldx ,b -119
	ldt Lp601
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -116
	skp dx eql st
	jmp Ll533
Ll534:
Ll531:
Ll532:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp605
	jpl i Lp606
	sta ,b -118
	stz ,b -117
	jaz Ll536
	copy sa dx
	lda ,x i Lp608
	sta ,b -117
Ll536:
Ll535:
	ldx ,b -119
	ldt Lp601
	saa 0
	sbyt
	aax 1
	lda ,b -117
	ldt Lp601
	sbyt
	lda ,b -119
	aaa 2
	sta ,b -119
	lda ,b -118
	jaz Ll538
	saa 1
	sta ,b -120
	ldt ,b -117
	skp dt gre sa
	jmp Ll542
Ll541:
	lda ,b -118
	sha 6
	add ,b -120
	copy sa dx
	ldt Lp611
	lbyt
	ldx ,b -119
	ldt Lp601
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -117
	skp dx eql st
	jmp Ll541
Ll542:
Ll539:
Ll540:
Ll538:
Ll537:
	lda ,b -119
	jpl i Lp612
Lp599:	.word _5ENTR
Lp600:	.word _KTOPIC
Lp601:	.word Lv99
Lp602:	.word Lv58-1
Lp604:	.word Lv57-8
Lp605:	.word Lr97
Lp606:	.word _5ERET
Lp608:	.word Lv72-1
Lp611:	.word Lv71-32
Lp612:	.word _5LEAV
Lr107:			# BUILDROOMS
Ll582:
	copy ad1 sl dx
	jpl i Lp613
	.word 13
	lda i Lp614
	sax 0
	ldt Lp615
	sbyt
	sax 1
	ldt Lp615
	saa 0
	sbyt
	saa 2
	sta ,b -119
	copy sa dx
	ldt Lp615
	saa 0
	sbyt
	aax 1
	ldt Lp615
	saa 0
	sbyt
	lda ,b -119
	aaa 2
	sta ,b -119
	stz ,b -118
	saa 1
	sta ,b -121
	ldt i Lp616
	skp dt gre sa
	jmp i Lp617
Ll546:
	ldx ,b -121
	lda ,x i Lp618
	sat 1
	skp da eql st
	jmp i Lp619
	stz ,b -113
	copy sx da
	sat 1
	skp dt lst sa
	jmp Ll551
	saa 1
	sta ,b -120
	lda ,b -121
	aaa -1
	sta ,b -112
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll555
Ll554:
	ldx ,b -120
	lda ,x i Lp618
	sat 1
	skp da eql st
	jmp Ll557
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp623
	jpl i Lp624
	jaz Ll559
	saa 1
	sta ,b -113
Ll559:
Ll558:
Ll557:
Ll556:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -112
	skp dx eql st
	jmp Ll554
Ll555:
Ll552:
Ll553:
Ll551:
Ll550:
	lda ,b -113
	skp da eql
	jmp i Lp626
	stz ,b -117
	saa 1
	sta ,b -120
	ldt i Lp616
	skp dt gre sa
	jmp Ll565
Ll564:
	ldx ,b -120
	lda ,x i Lp618
	sat 1
	skp da eql st
	jmp Ll567
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp623
	jpl i Lp624
	jaz Ll569
	lda ,b -117
	aaa 1
	sta ,b -117
Ll569:
Ll568:
Ll567:
Ll566:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp616
	skp dx eql st
	jmp Ll564
Ll565:
Ll562:
Ll563:
	ldx ,b -121
	lda ,x i Lp630
	aaa 4
	sta ,b -116
	lda ,b -118
	skp lst sa
	jmp Ll571
	lda ,b -116
	aaa 1
	sta ,b -116
Ll571:
Ll570:
	lda ,b -118
	add ,b -116
	ldt Lp632
	skp dt gre sa
	jmp Ll573
	lda ,b -118
	skp lst sa
	jmp Ll575
	sax 0
	ldt Lp635
	lbyt
	ldx ,b -119
	jmp Lk48
Lp613:	.word _5ENTR
Lp614:	.word _KROOMS
Lp615:	.word Lv99
Lp616:	.word Lv47
Lp617:	.word Ll547
Lp618:	.word Lv55-1
Lp619:	.word Ll549
Lp623:	.word Lr96
Lp624:	.word _5ERET
Lp626:	.word Ll561
Lp630:	.word Lv58-1
Lp632:	.word 250
Lp635:	.word Lv100
Lk48:
	ldt Lp615
	sbyt
	copy ad1 sx da
	sta ,b -119
	lda ,b -118
	aaa 1
	sta ,b -118
Ll575:
Ll574:
	saa 1
	sta ,b -120
	ldx ,b -121
	lda ,x i Lp630
	sta ,b -111
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll579
Ll578:
	lda ,b -121
	sha 4
	add ,b -120
	copy sa dx
	ldt Lp637
	lbyt
	ldx ,b -119
	ldt Lp615
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -111
	skp dx eql st
	jmp Ll578
Ll579:
Ll576:
Ll577:
	ldx ,b -121
	lda ,x i Lp630
	add ,b -118
	sta ,b -118
	sax 0
	ldt Lp638
	lbyt
	ldx ,b -119
	ldt Lp615
	sbyt
	copy ad1 sx da
	sta ,b -119
	lda ,b -118
	aaa 1
	sta ,b -118
	lda ,b -117
	.word 0154760
	sat 10
	rdiv st
	sta ,b -115
	mpy Lp639
	sta ,b -110
	lda ,b -117
	sub ,b -110
	sta ,b -114
	lda ,b -115
	skp lst sa
	jmp Ll581
	add i Lp641
	ldx ,b -119
	ldt Lp615
	sbyt
	copy ad1 sx da
	sta ,b -119
	lda ,b -118
	aaa 1
	sta ,b -118
Ll581:
Ll580:
	lda i Lp641
	add ,b -114
	ldx ,b -119
	ldt Lp615
	sbyt
	copy ad1 sx da
	sta ,b -119
	lda ,b -118
	aaa 1
	sta ,b -118
	sax 0
	ldt Lp642
	lbyt
	ldx ,b -119
	ldt Lp615
	sbyt
	copy ad1 sx da
	sta ,b -119
	lda ,b -118
	aaa 1
	sta ,b -118
Ll573:
Ll572:
Ll561:
Ll560:
Ll549:
Ll548:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp616
	skp dx eql st
	jmp i Lp643
Ll547:
Ll544:
Ll545:
	lda ,b -118
	sax 3
	ldt Lp615
	sbyt
	lda ,b -119
	jpl i Lp644
Lp637:	.word Lv57-8
Lp638:	.word Lv101
Lp639:	.word 10
Lp641:	.word Lv104
Lp642:	.word Lv102
Lp643:	.word Ll546
Lp644:	.word _5LEAV
Lr108:			# BUILDALLWHO
Ll639:
	copy ad1 sl dx
	jpl i Lp645
	.word 13
	lda i Lp646
	sax 0
	ldt Lp647
	sbyt
	sax 1
	ldt Lp647
	saa 0
	sbyt
	saa 2
	sta ,b -118
	copy sa dx
	ldt Lp647
	saa 0
	sbyt
	aax 1
	ldt Lp647
	saa 0
	sbyt
	lda ,b -118
	aaa 2
	sta ,b -117
	sta ,b -118
	stz ,b -116
	saa 1
	sta ,b -121
	ldt i Lp648
	skp dt gre sa
	jmp i Lp649
Ll585:
	ldx ,b -121
	lda ,x i Lp650
	sat 1
	skp da eql st
	jmp i Lp651
	stz ,b -114
	copy sx da
	sat 1
	skp dt lst sa
	jmp Ll590
	saa 1
	sta ,b -120
	lda ,b -121
	aaa -1
	sta ,b -113
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll594
Ll593:
	ldx ,b -120
	lda ,x i Lp650
	sat 1
	skp da eql st
	jmp Ll596
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp655
	jpl i Lp656
	jaz Ll598
	saa 1
	sta ,b -114
Ll598:
Ll597:
Ll596:
Ll595:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -113
	skp dx eql st
	jmp Ll593
Ll594:
Ll591:
Ll592:
Ll590:
Ll589:
	lda ,b -114
	skp da eql
	jmp i Lp658
	ldx ,b -121
	lda ,x i Lp659
	aaa 1
	sta ,b -115
	lda ,b -116
	skp lst sa
	jmp Ll602
	lda ,b -115
	aaa 2
	sta ,b -115
Ll602:
Ll601:
	lda ,b -116
	add ,b -115
	ldt Lp661
	skp dt gre sa
	jmp i Lp662
	lda ,b -116
	skp lst sa
	jmp Ll606
	sax 0
	ldt Lp664
	lbyt
	ldx ,b -118
	ldt Lp647
	sbyt
	copy ad1 sx da
	sta ,b -118
	sax 0
	ldt Lp664
	lbyt
	ldx ,b -118
	ldt Lp647
	sbyt
	copy ad1 sx da
	sta ,b -118
Ll606:
Ll605:
	saa 1
	sta ,b -120
	ldx ,b -121
	lda ,x i Lp659
	sta ,b -112
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll610
Ll609:
	lda ,b -121
	sha 4
	add ,b -120
	copy sa dx
	ldt Lp666
	lbyt
	ldx ,b -118
	jmp Lk50
Lp645:	.word _5ENTR
Lp646:	.word _KALLWHO
Lp647:	.word Lv99
Lp648:	.word Lv47
Lp649:	.word Ll586
Lp650:	.word Lv55-1
Lp651:	.word Ll588
Lp655:	.word Lr96
Lp656:	.word _5ERET
Lp658:	.word Ll600
Lp659:	.word Lv58-1
Lp661:	.word 250
Lp662:	.word Ll604
Lp664:	.word Lv100
Lp666:	.word Lv57-8
Lk50:
	ldt Lp647
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -112
	skp dx eql st
	jmp Ll609
Ll610:
Ll607:
Ll608:
	sax 0
	ldt Lp667
	lbyt
	ldx ,b -118
	ldt Lp647
	sbyt
	copy ad1 sx da
	sta ,b -118
	sub ,b -117
	sta ,b -116
	saa 1
	sta ,b -120
	ldt i Lp648
	skp dt gre sa
	jmp Ll614
Ll613:
	ldx ,b -120
	lda ,x i Lp650
	sat 1
	skp da eql st
	jmp Ll616
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp655
	jpl i Lp656
	jaz Ll618
	ldx ,b -120
	lda ,x i Lp673
	aaa 1
	sta ,b -115
	add ,b -116
	ldt Lp674
	skp dt gre sa
	jmp Ll620
	sax 0
	ldt Lp664
	lbyt
	ldx ,b -118
	ldt Lp647
	sbyt
	copy ad1 sx da
	sta ,b -118
	saa 1
	sta ,b -119
	ldx ,b -120
	lda ,x i Lp673
	sta ,b -111
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll624
Ll623:
	lda ,b -120
	sha 4
	add ,b -119
	copy sa dx
	ldt Lp677
	lbyt
	ldx ,b -118
	ldt Lp647
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -111
	skp dx eql st
	jmp Ll623
Ll624:
Ll621:
Ll622:
	lda ,b -118
	sub ,b -117
	sta ,b -116
Ll620:
Ll619:
Ll618:
Ll617:
Ll616:
Ll615:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp648
	skp dx eql st
	jmp Ll613
Ll614:
Ll611:
Ll612:
	saa 1
	sta ,b -120
	ldt i Lp678
	skp dt gre sa
	jmp Ll628
Ll627:
	ldx ,b -120
	lda ,x i Lp680
	jaz Ll630
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp682
	jpl i Lp656
	jaz Ll632
	ldx ,b -120
	lda ,x i Lp684
	aaa 8
	sta ,b -115
	add ,b -116
	ldt Lp685
	skp dt gre sa
	jmp Ll634
	sax 0
	ldt Lp664
	lbyt
	ldx ,b -118
	ldt Lp687
	sbyt
	copy ad1 sx da
	sta ,b -118
	saa 1
	sta ,b -119
	ldx ,b -120
	lda ,x i Lp684
	sta ,b -110
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll638
Ll637:
	lda ,b -120
	sha 4
	jmp Lk51
Lp667:	.word Lv109
Lp673:	.word Lv54-1
Lp674:	.word 250
Lp677:	.word Lv53-8
Lp678:	.word Lv155
Lp680:	.word Lv156-1
Lp682:	.word Lr104
Lp684:	.word Lv158-1
Lp685:	.word 250
Lp687:	.word Lv99
Lk51:
	add ,b -119
	copy sa dx
	ldt Lp689
	lbyt
	ldx ,b -118
	ldt Lp687
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -110
	skp dx eql st
	jmp Ll637
Ll638:
Ll635:
Ll636:
	sax 0
	ldt Lp690
	lbyt
	ldx ,b -118
	ldt Lp687
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -120
	lda ,x i Lp680
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp691
	jpl i Lp692
	sta ,b -118
	sub ,b -117
	sta ,b -116
Ll634:
Ll633:
Ll632:
Ll631:
Ll630:
Ll629:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp678
	skp dx eql st
	jmp Ll627
Ll628:
Ll625:
Ll626:
Ll604:
Ll603:
Ll600:
Ll599:
Ll588:
Ll587:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp693
	skp dx eql st
	jmp i Lp694
Ll586:
Ll583:
Ll584:
	lda ,b -118
	sub ,b -117
	sta ,b -116
	sax 3
	ldt Lp687
	sbyt
	lda ,b -118
	jpl i Lp695
Lp689:	.word Lv157-8
Lp690:	.word Lv103
Lp691:	.word Lr81
Lp692:	.word _5ERET
Lp693:	.word Lv47
Lp694:	.word Ll585
Lp695:	.word _5LEAV
	.globl _BUILDFR
_BUILDFR:
Lr109:			# BUILDFROMSLOT
Ll644:
	copy ad1 sl dx
	jpl i Lp696
	.word 8
	saa 1
	sta ,b -117
	ldx ,b -121
	lda ,x i Lp697
	sta ,b -116
	copy sa dt
	lda ,b -117
	skp dt gre sa
	jmp Ll643
Ll642:
	lda ,b -121
	sha 4
	add ,b -117
	ldx ,b -117
	aax -1
	stx ,b -115
	copy sa dx
	ldt Lp699
	lbyt
	ldx ,b -115
	ldt Lp700
	sbyt
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -116
	skp dx eql st
	jmp Ll642
Ll643:
Ll640:
Ll641:
	lda Lp701
	swap cld sa dd
	ldt Lp702
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	saa 15
	swap cld sa dd
	ldt Lp700
	stf ,x 10
	ldx ,b -121
	lda ,x i Lp697
	ldx ,b -126
	sta ,x 13
	lda Lp703
	swap cld sa dd
	ldt Lp704
	stf ,x 14
	lda ,b -120
	sta ,x 17
	lda ,b -119
	sta ,x 18
	lda Lp705
	sta ,x 19
	jpl i Lp706
	jpl i Lp707
	jpl i Lp708
Lp696:	.word _5ENTR
Lp697:	.word Lv54-1
Lp699:	.word Lv53-8
Lp700:	.word Lv98
Lp701:	.word 255
Lp702:	.word Lv99
Lp703:	.word 255
Lp704:	.word Lv97
Lp705:	.word 256
Lp706:	.word _CMENCAT
Lp707:	.word _5ERET
Lp708:	.word _5LEAV
Lr110:			# COPYNAMEIN
Ll649:
	copy ad1 sl dx
	jpl i Lp709
	.word 6
	saa 1
	sta ,b -119
	ldt ,b -120
	skp dt gre sa
	jmp Ll648
Ll647:
	lda ,b -121
	add ,b -119
	aaa -1
	sta ,b -118
	lda ,b -122
	sha 4
	add ,b -119
	sta ,b -117
	ldx ,b -118
	ldt Lp711
	lbyt
	ldx ,b -117
	ldt Lp712
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -120
	skp dx eql st
	jmp Ll647
Ll648:
Ll645:
Ll646:
	lda ,b -120
	ldx ,b -122
	sta ,x i Lp713
	jpl i Lp714
Lp709:	.word _5ENTR
Lp711:	.word Lv97
Lp712:	.word Lv53-8
Lp713:	.word Lv54-1
Lp714:	.word _5LEAV
Lr111:			# COPYROOMIN
Ll662:
	copy ad1 sl dx
	jpl i Lp715
	.word 7
	lda ,b -120
	sta ,b -118
	sat 16
	skp dt lst sa
	jmp Ll651
	saa 16
	sta ,b -118
Ll651:
Ll650:
	skp gre sa
	jmp Ll653
	saa 1
	sta ,b -119
	ldt i Lp718
	skp dt gre sa
	jmp Ll657
Ll656:
	ldx ,b -119
	aax -1
	lda ,b -122
	sha 4
	add ,b -119
	sta ,b -117
	ldt Lp720
	lbyt
	ldx ,b -117
	ldt Lp721
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp718
	skp dx eql st
	jmp Ll656
Ll657:
Ll654:
Ll655:
	lda i Lp718
	ldx ,b -122
	sta ,x i Lp722
	jpl i Lp723
Ll653:
Ll652:
	saa 1
	sta ,b -119
	ldt ,b -118
	skp dt gre sa
	jmp Ll661
Ll660:
	lda ,b -121
	add ,b -119
	aaa -1
	sta ,b -117
	lda ,b -122
	sha 4
	add ,b -119
	sta ,b -116
	ldx ,b -117
	ldt Lp725
	lbyt
	ldx ,b -116
	ldt Lp721
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll660
Ll661:
Ll658:
Ll659:
	lda ,b -118
	ldx ,b -122
	sta ,x i Lp722
	jpl i Lp723
Lp715:	.word _5ENTR
Lp718:	.word Lv60
Lp720:	.word Lv59
Lp721:	.word Lv57-8
Lp722:	.word Lv58-1
Lp723:	.word _5LEAV
Lp725:	.word Lv97
Lr112:			# COPYVERSIONIN
Ll671:
	copy ad1 sl dx
	jpl i Lp726
	.word 7
	ldx ,b -122
	stz ,x i Lp727
	lda ,b -120
	sta ,b -118
	ldt i Lp728
	skp dt lst sa
	jmp Ll664
	copy st da
	sta ,b -118
Ll664:
Ll663:
	skp gre sa
	jmp Ll666
	jpl i Lp731
Ll666:
Ll665:
	saa 1
	sta ,b -119
	ldt ,b -118
	skp dt gre sa
	jmp Ll670
Ll669:
	lda ,b -121
	add ,b -119
	aaa -1
	sta ,b -117
	lda ,b -122
	sha 3
	add ,b -119
	sta ,b -116
	ldx ,b -117
	ldt Lp733
	lbyt
	ldx ,b -116
	ldt Lp734
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll669
Ll670:
Ll667:
Ll668:
	lda ,b -118
	ldx ,b -122
	sta ,x i Lp727
	jpl i Lp731
Lp726:	.word _5ENTR
Lp727:	.word Lv63-1
Lp728:	.word Lv61
Lp731:	.word _5LEAV
Lp733:	.word Lv97
Lp734:	.word Lv62-4
Lr113:			# FINDJOINSEP
Ll680:
	copy ad1 sl dx
	jpl i Lp735
	.word 6
	lda ,b -121
	skp lst sa
	jmp Ll673
	stz ,b -119
	aaa -1
	sta ,b -118
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll677
Ll676:
	lda ,b -122
	add ,b -119
	copy sa dx
	ldt Lp738
	lbyt
	sax 0
	ldt Lp739
	sta ,b -117
	lbyt
	copy sa dt
	lda ,b -117
	skp da eql st
	jmp Ll679
	lda ,b -122
	add ,b -119
	jpl i Lp741
Ll679:
Ll678:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll676
Ll677:
Ll674:
Ll675:
Ll673:
Ll672:
	saa -1
	jpl i Lp741
Lp735:	.word _5ENTR
Lp738:	.word Lv97
Lp739:	.word Lv66
Lp741:	.word _5LEAV
Lr114:			# BUILDRENAMED
Ll689:
	copy ad1 sl dx
	jpl i Lp742
	.word 7
	lda i Lp743
	sax 0
	ldt Lp744
	sbyt
	lda ,b -120
	sax 1
	ldt Lp744
	sbyt
	saa 2
	sta ,b -117
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll684
Ll683:
	lda ,b -121
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp746
	lbyt
	ldx ,b -117
	ldt Lp744
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll683
Ll684:
Ll681:
Ll682:
	ldx ,b -117
	ldt Lp744
	saa 0
	sbyt
	aax 1
	stx ,b -116
	ldx ,b -122
	lda ,x i Lp747
	ldx ,b -116
	ldt Lp744
	sbyt
	lda ,b -117
	aaa 2
	sta ,b -117
	saa 1
	sta ,b -118
	ldx ,b -122
	lda ,x i Lp747
	sta ,b -116
	copy sa dt
	lda ,b -118
	skp dt gre sa
	jmp Ll688
Ll687:
	lda ,b -122
	sha 4
	add ,b -118
	copy sa dx
	ldt Lp749
	lbyt
	ldx ,b -117
	ldt Lp744
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -116
	skp dx eql st
	jmp Ll687
Ll688:
Ll685:
Ll686:
	lda ,b -117
	jpl i Lp750
Lp742:	.word _5ENTR
Lp743:	.word _KRENOK
Lp744:	.word Lv99
Lp746:	.word Lv97
Lp747:	.word Lv54-1
Lp749:	.word Lv53-8
Lp750:	.word _5LEAV
	.globl _SENDTO
_SENDTO:
Lr115:			# SENDTO
Ll702:
	copy ad1 sl dx
	jpl i Lp751
	.word 6
	ldx ,b -126
	stz ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp752
	jpl i Lp753
	sta ,b -117
	ldx ,b -126
	lda ,x 8
	sta ,b -119
	lda ,b -117
	sta i Lp754
	jaz Ll691
	saa 1
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp756
	stf ,x 7
	saa 17
	swap cld sa dd
	ldt Lp757
	stf ,x 10
	jpl i Lp758
	jpl i Lp753
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp759
	stf ,x 7
	lda i Lp754
	.word 0154760
	std ,x 10
	jpl i Lp760
	jpl i Lp753
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp761
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp762
	stf ,x 10
	jpl i Lp758
	jpl i Lp753
	saa 17
	swap cld sa dd
	ldt Lp763
	ldx ,b -126
	stf ,x 6
	lda i Lp754
	sta ,x 9
	jpl i Lp764
	jpl i Lp753
	jpl i Lp765
Ll691:
Ll690:
	ldx ,b -126
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp766
	radd st da
	sta ,x 8
	stz ,x 9
	lda ,b -120
	sta ,x 10
	jpl i Lp767
	jpl i Lp753
	sta ,b -117
	ldx ,b -126
	lda ,x 11
	sta i Lp768
	lda ,b -117
	sta i Lp754
	jaz Ll693
	saa 1
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp770
	stf ,x 7
	saa 17
	swap cld sa dd
	ldt Lp771
	stf ,x 10
	jpl i Lp758
	jpl i Lp753
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp772
	stf ,x 7
	lda i Lp754
	.word 0154760
	std ,x 10
	jpl i Lp760
	jpl i Lp753
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp773
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp774
	stf ,x 10
	jpl i Lp758
	jpl i Lp777
	saa 17
	swap cld sa dd
	ldt Lp775
	jmp Lk59
Lp751:	.word _5ENTR
Lp752:	.word _XMPFGET
Lp753:	.word _5ERET
Lp754:	.word Lv204
Lp756:	.word Lt29
Lp757:	.word Lt30
Lp758:	.word _5UTBY
Lp759:	.word Lt31
Lp760:	.word _5UTI4
Lp761:	.word Lt32
Lp762:	.word Lt33
Lp763:	.word Lt34
Lp764:	.word Lr74
Lp765:	.word _5LEAV
Lp766:	.word Lv99
Lp767:	.word _XMPFWRI
Lp768:	.word Lv203
Lp770:	.word Lt35
Lp771:	.word Lt36
Lp772:	.word Lt37
Lp773:	.word Lt38
Lp774:	.word Lt39
Lp775:	.word Lt40
Lk59:
	ldx ,b -126
	stf ,x 6
	lda i Lp754
	sta ,x 9
	jpl i Lp764
	jpl i Lp753
Ll693:
Ll692:
	lda i Lp754
	jaz Ll695
	ldx ,b -126
	stz ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp779
	jpl i Lp753
	sta i Lp754
	jpl i Lp765
Ll695:
Ll694:
	lda i Lp781
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	lda i Lp782
	sta ,x 8
	ldd ,b -122
	std ,x 9
	jpl i Lp783
	jpl i Lp753
	sta i Lp754
	jaz Ll697
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp785
	stf ,x 7
	saa 17
	swap cld sa dd
	ldt Lp786
	stf ,x 10
	jpl i Lp758
	jpl i Lp753
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp788
	stf ,x 7
	lda i Lp754
	.word 0154760
	std ,x 10
	jpl i Lp760
	jpl i Lp753
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp790
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp791
	stf ,x 10
	jpl i Lp758
	jpl i Lp753
	saa 17
	swap cld sa dd
	ldt Lp792
	ldx ,b -126
	stf ,x 6
	lda i Lp754
	sta ,x 9
	jpl i Lp764
	jpl i Lp753
	lda i Lp754
	ldt Lp793
	skp da ueq st
	jmp Ll703
	ldt Lp795
	skp da eql st
	jmp Ll699
Ll703:
	ldd ,b -122
	ldx ,b -126
	std ,x 6
	jpl i Lp797
	jpl i Lp753
	sta ,b -118
	jaz Ll701
	saa 1
	ldx ,b -118
	sta ,x i Lp799
	saa 1
	sta i Lp800
Ll701:
Ll700:
Ll699:
Ll698:
Ll697:
Ll696:
	jpl i Lp765
Lp777:	.word _5ERET
Lp779:	.word _XMPFREL
Lp781:	.word Lv46
Lp782:	.word Lv112
Lp783:	.word _XMPSEND
Lp785:	.word Lt41
Lp786:	.word Lt42
Lp788:	.word Lt43
Lp790:	.word Lt44
Lp791:	.word Lt45
Lp792:	.word Lt46
Lp793:	.word 16915
Lp795:	.word 16932
Lp797:	.word Lr76
Lp799:	.word Lv56-1
Lp800:	.word Lv91
Lt29:
	.word 0x414c
	.word 0x3138
Lt30:
	.word 0x5356
	.word 0x3a20
	.word 0x6765
	.word 0x7420
	.word 0x6661
	.word 0x696c
	.word 0x6564
	.word 0x2073
	.word 0x743d
Lt31:
	.word 0x4936
Lt32:
	.word 0x414c
	.word 0x3100
Lt33:
	.word 0x2400
Lt34:
	.word 0x5356
	.word 0x2067
	.word 0x6574
	.word 0x2066
	.word 0x6169
	.word 0x6c65
	.word 0x6420
	.word 0x7374
	.word 0x3d20
Lt35:
	.word 0x414c
	.word 0x3138
Lt36:
	.word 0x5356
	.word 0x3a20
	.word 0x7772
	.word 0x6920
	.word 0x6661
	.word 0x696c
	.word 0x6564
	.word 0x2073
	.word 0x743d
Lt37:
	.word 0x4936
Lt38:
	.word 0x414c
	.word 0x3100
Lt39:
	.word 0x2400
Lt40:
	.word 0x5356
	.word 0x2077
	.word 0x7269
	.word 0x2066
	.word 0x6169
	.word 0x6c65
	.word 0x6420
	.word 0x7374
	.word 0x3d20
Lt41:
	.word 0x414c
	.word 0x3138
Lt42:
	.word 0x5356
	.word 0x3a20
	.word 0x736e
	.word 0x6420
	.word 0x6661
	.word 0x696c
	.word 0x6564
	.word 0x2073
	.word 0x743d
Lt43:
	.word 0x4936
Lt44:
	.word 0x414c
	.word 0x3100
Lt45:
	.word 0x2400
Lt46:
	.word 0x5356
	.word 0x2073
	.word 0x6e64
	.word 0x2066
	.word 0x6169
	.word 0x6c65
	.word 0x6420
	.word 0x7374
	.word 0x3d20
Lr116:			# HISTREPLAY
Ll742:
	copy ad1 sl dx
	jpl i Lp801
	.word 16
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll705
	jpl i Lp803
Ll705:
Ll704:
	ldx ,b -126
	sta ,x 6
	jpl i Lp804
	jpl i Lp805
	sta ,b -119
	jaf Ll707
	jpl i Lp803
Ll707:
Ll706:
	ldx ,b -122
	lda ,x i Lp807
	sub ,x i Lp808
	sta ,b -117
	jap Ll709
	stz ,b -117
Ll709:
Ll708:
	lda ,b -117
	sta ,b -118
	lda ,x i Lp807
	aaa -1
	sta ,b -109
	copy sa dt
	lda ,b -118
	skp dt gre sa
	jmp i Lp810
Ll712:
	lda ,b -118
	.word 0154760
	ldx ,b -122
	ldt ,x i Lp808
	rdiv st
	mpy ,x i Lp808
	sta ,b -108
	lda ,b -118
	sub ,b -108
	sta ,b -116
	jmp Ll714
Ll715:
	copy sl dx
	stx ,b -108
	sta ,b -123
	saa -1
	sax 0
	sta ,x i Lp812
	jmp i ,b -108
Ll714:
	lda ,b -119
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	lda Lp813
	swap cld sa dd
	ldt Lp812
	stf ,x 8
	lda ,b -116
	sta ,x 11
	lda i Lp814
	sta ,x 12
	jpl i Lp815
	jpl Ll715
	sax 0
	lda ,x i Lp812
	ldt ,b -118
	skp da eql st
	jmp i Lp816
	sax 1
	lda ,x i Lp812
	sta ,b -113
	sax 2
	lda ,x i Lp812
	sta ,b -112
	lda i Lp817
	aaa -1
	sta ,b -110
	sax 3
	lda ,x i Lp812
	ldt i Lp818
	skp da eql st
	jmp Ll719
	lda i Lp820
	aaa -1
	sta ,b -110
Ll719:
Ll718:
	lda ,b -113
	jap Ll721
	stz ,b -113
Ll721:
Ll720:
	lda ,b -113
	sat 16
	skp dt lst sa
	jmp Ll723
	saa 16
	sta ,b -113
Ll723:
Ll722:
	lda ,b -112
	jap Ll725
	stz ,b -112
Ll725:
Ll724:
	lda ,b -112
	ldt Lp824
	skp dt lst sa
	jmp Ll727
	lda Lp826
	sta ,b -112
Ll727:
Ll726:
	lda ,b -110
	add ,b -113
	add ,b -112
	sta ,b -107
	lda i Lp814
	aaa -1
	copy sa dt
	lda ,b -107
	skp dt lst sa
	jmp Ll729
	lda i Lp814
	aaa -1
	sub ,b -110
	sub ,b -113
	sta ,b -112
	jap Ll731
	stz ,b -112
Ll731:
Ll730:
Ll729:
Ll728:
	lda i Lp829
	jmp Lk61
Lp801:	.word _5ENTR
Lp803:	.word _5LEAV
Lp804:	.word Lr102
Lp805:	.word _5ERET
Lp807:	.word Lv74-1
Lp808:	.word Lv77-1
Lp810:	.word Ll713
Lp812:	.word Lv81
Lp813:	.word 255
Lp814:	.word Lv80
Lp815:	.word _MN117
Lp816:	.word Ll717
Lp817:	.word Lv84
Lp818:	.word Lv82
Lp820:	.word Lv83
Lp824:	.word 200
Lp826:	.word 200
Lp829:	.word _KHIST
Lk61:
	sax 0
	ldt Lp830
	sbyt
	sax 1
	ldt Lp830
	saa 0
	sbyt
	sax 2
	ldt Lp830
	saa 0
	sbyt
	sax 3
	ldt Lp830
	saa 0
	sbyt
	sax 4
	ldt Lp830
	saa 0
	sbyt
	sax 5
	ldt Lp830
	saa 0
	sbyt
	sax 6
	ldt Lp830
	saa 0
	sbyt
	sax 7
	ldt Lp830
	saa 0
	sbyt
	lda i Lp820
	aaa -1
	copy sa dt
	lda ,b -110
	skp da eql st
	jmp Ll733
	sax 4
	lda ,x i Lp812
	sax 1
	ldt Lp830
	sbyt
	sax 5
	lda ,x i Lp812
	sax 2
	ldt Lp830
	sbyt
	sax 6
	lda ,x i Lp812
	sax 3
	ldt Lp830
	sbyt
	sax 7
	lda ,x i Lp812
	sax 4
	ldt Lp830
	sbyt
	sax 8
	lda ,x i Lp812
	sax 5
	ldt Lp830
	sbyt
	sax 9
	lda ,x i Lp812
	.word 0154760
	ldt Lp832
	rdiv st
	sax 6
	ldt Lp830
	sbyt
	sax 9
	lda ,x i Lp812
	.word 0154760
	ldt Lp833
	rdiv st
	copy sd da
	sax 7
	ldt Lp830
	sbyt
Ll733:
Ll732:
	lda ,b -113
	sax 8
	ldt Lp830
	sbyt
	saa 9
	sta ,b -114
	saa 1
	sta ,b -115
	ldt ,b -113
	skp dt gre sa
	jmp Ll737
Ll736:
	lda ,b -110
	add ,b -115
	copy sa dx
	lda ,x i Lp812
	ldx ,b -114
	ldt Lp830
	sbyt
	copy ad1 sx da
	sta ,b -114
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -113
	skp dx eql st
	jmp Ll736
Ll737:
Ll734:
Ll735:
	ldx ,b -114
	ldt Lp830
	saa 0
	sbyt
	aax 1
	lda ,b -112
	ldt Lp830
	sbyt
	lda ,b -114
	aaa 2
	sta ,b -114
	saa 1
	sta ,b -115
	ldt ,b -112
	skp dt gre sa
	jmp Ll741
Ll740:
	lda ,b -110
	add ,b -113
	add ,b -115
	copy sa dx
	jmp Lk62
Lp830:	.word Lv99
Lp832:	.word 256
Lp833:	.word 256
Lk62:
	lda ,x i Lp836
	ldx ,b -114
	ldt Lp830
	sbyt
	copy ad1 sx da
	sta ,b -114
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -112
	skp dx eql st
	jmp Ll740
Ll741:
Ll738:
Ll739:
	lda ,b -114
	sta ,b -111
	ldd ,b -121
	ldx ,b -126
	std ,x 6
	lda ,b -111
	sta ,x 8
	jpl i Lp837
	jpl i Lp838
Ll717:
Ll716:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -109
	skp dx eql st
	jmp i Lp839
Ll713:
Ll710:
Ll711:
	jpl i Lp840
Lp836:	.word Lv81
Lp837:	.word Lr115
Lp838:	.word Ll715
Lp839:	.word Ll712
Lp840:	.word _5LEAV
	.globl _BROADCA
_BROADCA:
Lr117:			# BROADCAST
Ll755:
	copy ad1 sl dx
	jpl i Lp841
	.word 5
	lda ,b -121
	jaf Ll744
	saa 17
	swap cld sa dd
	ldt Lp843
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	jpl i Lp844
	jpl i Lp845
	jpl i Lp846
Ll744:
Ll743:
	stz ,b -118
	saa 1
	sta ,b -119
	ldt i Lp847
	skp dt gre sa
	jmp Ll748
Ll747:
	ldx ,b -119
	lda ,x i Lp849
	jaz Ll750
	copy sx da
	ldt ,b -120
	skp da ueq st
	jmp Ll752
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp852
	jpl i Lp845
	jaz Ll754
	lda ,b -119
	sha 1
	copy sa dx
	ldd ,x i Lp854
	ldx ,b -126
	std ,x 6
	lda ,b -122
	sta ,x 8
	jpl i Lp855
	jpl i Lp845
	lda ,b -118
	aaa 1
	sta ,b -118
Ll754:
Ll753:
Ll752:
Ll751:
Ll750:
Ll749:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp847
	skp dx eql st
	jmp Ll747
Ll748:
Ll745:
Ll746:
	saa 17
	swap cld sa dd
	ldt Lp856
	ldx ,b -126
	stf ,x 6
	lda ,b -118
	sta ,x 9
	jpl i Lp844
	jpl i Lp845
	jpl i Lp846
Lp841:	.word _5ENTR
Lp843:	.word Lt47
Lp844:	.word Lr74
Lp845:	.word _5ERET
Lp846:	.word _5LEAV
Lp847:	.word Lv47
Lp849:	.word Lv55-1
Lp852:	.word Lr96
Lp854:	.word Lv49-2
Lp855:	.word Lr115
Lp856:	.word Lt48
Lt47:
	.word 0x5356
	.word 0x2062
	.word 0x6361
	.word 0x7374
	.word 0x204e
	.word 0x4f20
	.word 0x524f
	.word 0x4f4d
	.word 0x2020
Lt48:
	.word 0x5356
	.word 0x2062
	.word 0x6361
	.word 0x7374
	.word 0x2073
	.word 0x656e
	.word 0x7420
	.word 0x746f
	.word 0x2020
Lr118:			# REAPDEAD
Ll770:
	copy ad1 sl dx
	jpl i Lp857
	.word 3
	stz i Lp858
	saa 1
	sta ,b -122
	ldt i Lp859
	skp dt gre sa
	jmp i Lp860
Ll758:
	saa 1
	sta ,b -121
	ldt i Lp859
	skp dt gre sa
	jmp i Lp861
Ll762:
	ldx ,b -121
	lda ,x i Lp862
	skp da ueq
	jmp i Lp863
	stz ,x i Lp862
	lda ,x i Lp864
	skp da ueq
	jmp i Lp865
	lda i Lp866
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	stz ,x 8
	stz ,x 9
	jpl i Lp867
	jpl i Lp868
	sta ,b -120
	ldx ,b -121
	stz ,x i Lp864
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	lda ,b -121
	sta ,x 8
	jpl i Lp869
	jpl i Lp868
	ldx ,b -126
	stz ,x 6
	lda i Lp870
	sta ,x 7
	saa 1
	sta ,x 8
	stz ,x 9
	jpl i Lp871
	jpl i Lp868
	sta i Lp872
	jaz Ll769
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp874
	stf ,x 7
	saa 17
	swap cld sa dd
	ldt Lp875
	stf ,x 10
	jpl i Lp876
	jpl i Lp887
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp877
	stf ,x 7
	lda i Lp872
	.word 0154760
	std ,x 10
	jpl i Lp886
	jpl i Lp887
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp879
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp880
	stf ,x 10
	jpl i Lp890
	jpl i Lp887
	saa 17
	swap cld sa dd
	ldt Lp881
	ldx ,b -126
	stf ,x 6
	lda i Lp872
	sta ,x 9
	jpl i Lp892
	jpl i Lp887
Ll769:
Ll768:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp883
	stf ,x 7
	saa 20
	swap cld sa dd
	ldt Lp884
	stf ,x 10
	jpl i Lp890
	jpl i Lp887
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp885
	stf ,x 7
	lda ,b -121
	.word 0154760
	std ,x 10
	jmp Lk65
Lp857:	.word _5ENTR
Lp858:	.word Lv91
Lp859:	.word Lv47
Lp860:	.word Ll759
Lp861:	.word Ll763
Lp862:	.word Lv56-1
Lp863:	.word Ll765
Lp864:	.word Lv55-1
Lp865:	.word Ll767
Lp866:	.word _KLEFT
Lp867:	.word Lr109
Lp868:	.word _5ERET
Lp869:	.word Lr117
Lp870:	.word Lv112
Lp871:	.word _XMPINFC
Lp872:	.word Lv204
Lp874:	.word Lt49
Lp875:	.word Lt50
Lp876:	.word _5UTBY
Lp877:	.word Lt51
Lp878:	.word _5UTI4
Lp879:	.word Lt52
Lp880:	.word Lt53
Lp881:	.word Lt54
Lp882:	.word Lr74
Lp883:	.word Lt55
Lp884:	.word Lt56
Lp885:	.word Lt57
Lk65:
	jpl i Lp878
	jpl i Lp868
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp888
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp889
	stf ,x 10
	jpl i Lp876
	jpl i Lp868
	saa 17
	swap cld sa dd
	ldt Lp891
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	jpl i Lp882
	jpl i Lp868
Ll767:
Ll766:
Ll765:
Ll764:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp859
	skp dx eql st
	jmp i Lp893
Ll763:
Ll760:
Ll761:
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp859
	skp dx eql st
	jmp i Lp894
Ll759:
Ll756:
Ll757:
	jpl i Lp895
Lp886:	.word _5UTI4
Lp887:	.word _5ERET
Lp888:	.word Lt58
Lp889:	.word Lt59
Lp890:	.word _5UTBY
Lp891:	.word Lt60
Lp892:	.word Lr74
Lp893:	.word Ll762
Lp894:	.word Ll758
Lp895:	.word _5LEAV
Lt49:
	.word 0x414c
	.word 0x3138
Lt50:
	.word 0x5356
	.word 0x3a20
	.word 0x696e
	.word 0x6663
	.word 0x2066
	.word 0x6169
	.word 0x6c65
	.word 0x6420
	.word 0x7374
Lt51:
	.word 0x4936
Lt52:
	.word 0x414c
	.word 0x3100
Lt53:
	.word 0x2400
Lt54:
	.word 0x5356
	.word 0x2069
	.word 0x6e66
	.word 0x6320
	.word 0x6661
	.word 0x696c
	.word 0x6420
	.word 0x7374
	.word 0x3d20
Lt55:
	.word 0x414c
	.word 0x3231
Lt56:
	.word 0x5356
	.word 0x3a20
	.word 0x7265
	.word 0x6170
	.word 0x6564
	.word 0x2064
	.word 0x6561
	.word 0x6420
	.word 0x736c
	.word 0x6f74
	.word 0x2000
Lt57:
	.word 0x4936
Lt58:
	.word 0x414c
	.word 0x3100
Lt59:
	.word 0x2400
Lt60:
	.word 0x5356
	.word 0x2072
	.word 0x6561
	.word 0x7065
	.word 0x6420
	.word 0x736c
	.word 0x6f74
	.word 0x2020
	.word 0x2020
Lv223:			# REASONNEEDNICK
	.word 0x6120
	.word 0x6e69
	.word 0x636b
	.word 0x6e61
	.word 0x6d65
	.word 0x2069
	.word 0x7320
	.word 0x7265
	.word 0x7175
	.word 0x6972
	.word 0x6564
Lv224:			# LENNEEDNICK
	.word 0x0016
Lv225:			# QUOTEMARK
	.word 0x2700
Lv226:			# REASONALREADYIN
	.word 0x616c
	.word 0x7265
	.word 0x6164
	.word 0x7920
	.word 0x6a6f
	.word 0x696e
	.word 0x6564
Lv227:			# LENALREADYIN
	.word 0x000e
Lv228:			# REASONROOMFULL
	.word 0x7468
	.word 0x6520
	.word 0x726f
	.word 0x6f6d
	.word 0x2069
	.word 0x7320
	.word 0x6675
	.word 0x6c6c
Lv229:			# LENROOMFULL
	.word 0x0010
Lv230:			# REASONTOPICFULL
	.word 0x746f
	.word 0x6f20
	.word 0x6d61
	.word 0x6e79
	.word 0x2072
	.word 0x6f6f
	.word 0x6d73
	.word 0x2068
	.word 0x6176
	.word 0x6520
	.word 0x746f
	.word 0x7069
	.word 0x6373
Lv231:			# LENTOPICFULL
	.word 0x001a
Lr119:			# SENDTONAME
Ll775:
	copy ad1 sl dx
	jpl i Lp896
	.word 13
	sax 0
	ldt Lp897
	lbyt
	sax 0
	ldt Lp898
	sbyt
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	jpl i Lp899
	jpl i Lp900
	sta ,b -114
	saa 63
	swap cld sa dd
	ldt Lp901
	ldx ,b -126
	stf ,x 6
	saa 64
	sta ,x 9
	lda ,b -118
	sta ,x 10
	saa 123
	sta ,x 11
	lda ,b -114
	aaa -1
	swap cld sa dd
	ldt Lp898
	stf ,b -113
	ldf ,b -113
	stf ,x 12
	saa 9
	swap cld sa dd
	ldt Lp902
	stf ,x 15
	jpl i Lp903
	jpl i Lp900
	sta ,b -110
	ldx ,b -126
	lda ,x 10
	sta ,b -118
	lda ,b -110
	sta ,b -115
	jaz Ll772
	jpl i Lp905
Ll772:
Ll771:
	stz ,x 6
	lda Lp906
	sta ,x 7
	jpl i Lp907
	jpl i Lp900
	sta ,b -110
	ldx ,b -126
	lda ,x 8
	sta ,b -119
	lda ,b -110
	sta ,b -115
	jaz Ll774
	jpl i Lp905
Ll774:
Ll773:
	lda ,b -118
	sta ,b -117
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp901
	radd st da
	sta ,x 8
	stz ,x 9
	lda ,b -117
	sta ,x 10
	jpl i Lp909
	jpl i Lp900
	sta ,b -110
	ldx ,b -126
	lda ,x 11
	sta ,b -116
	lda ,b -110
	sta ,b -115
	stz ,x 6
	lda ,b -116
	sta ,x 7
	sat 0
	sht shr 1
	lda Lp910
	radd st da
	sta ,x 8
	stz ,x 9
	lda ,b -121
	sta ,x 10
	jpl i Lp909
	jpl i Lp900
	sta ,b -110
	ldx ,b -126
	lda ,x 11
	sta ,b -118
	lda ,b -110
	sta ,b -115
	stz ,x 6
	lda ,b -119
	sta ,x 7
	lda i Lp911
	sta ,x 8
	jpl i Lp912
	jpl i Lp900
	sta ,b -115
	jpl i Lp905
Lp896:	.word _5ENTR
Lp897:	.word Lv136
Lp898:	.word Lv135
Lp899:	.word Lr82
Lp900:	.word _5ERET
Lp901:	.word Lv132
Lp902:	.word Lv129
Lp903:	.word _XMPBLET
Lp905:	.word _5LEAV
Lp906:	.word 200
Lp907:	.word _XMPFGET
Lp909:	.word _XMPFWRI
Lp910:	.word Lv99
Lp911:	.word Lv131
Lp912:	.word _XMPROUT
Lr120:			# FINDPEER
Ll782:
	copy ad1 sl dx
	jpl i Lp913
	.word 3
	saa 1
	sta ,b -120
	ldt i Lp914
	skp dt gre sa
	jmp Ll779
Ll778:
	ldx ,b -120
	lda ,x i Lp916
	ldt ,b -122
	skp da eql st
	jmp Ll781
	copy sx da
	jpl i Lp918
Ll781:
Ll780:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp914
	skp dx eql st
	jmp Ll778
Ll779:
Ll776:
Ll777:
	saa 0
	jpl i Lp918
Lp913:	.word _5ENTR
Lp914:	.word Lv137
Lp916:	.word Lv138-1
Lp918:	.word _5LEAV
Lr121:			# SENDHELLO
Ll789:
	copy ad1 sl dx
	jpl i Lp919
	.word 6
	lda i Lp920
	sax 0
	ldt Lp921
	sbyt
	sax 1
	ldt Lp921
	saa 0
	sbyt
	saa 2
	sta ,b -119
	copy sa dx
	ldt Lp921
	saa 0
	sbyt
	saa 1
	add i Lp922
	aax 1
	ldt Lp921
	sbyt
	lda ,b -119
	aaa 2
	sta ,b -119
	lda ,b -121
	ldx ,b -119
	ldt Lp921
	sbyt
	copy ad1 sx da
	sta ,b -119
	lda i Lp922
	skp lst sa
	jmp Ll784
	saa 1
	sta ,b -117
	ldt i Lp922
	skp dt gre sa
	jmp Ll788
Ll787:
	ldx ,b -117
	aax -1
	ldt Lp925
	lbyt
	ldx ,b -119
	ldt Lp921
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt i Lp922
	skp dx eql st
	jmp Ll787
Ll788:
Ll785:
Ll786:
Ll784:
Ll783:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp926
	jpl i Lp927
	sta ,b -118
	jpl i Lp928
Lp919:	.word _5ENTR
Lp920:	.word _KTRKHEL
Lp921:	.word Lv99
Lp922:	.word Lv134
Lp925:	.word Lv133
Lp926:	.word Lr119
Lp927:	.word _5ERET
Lp928:	.word _5LEAV
Lr122:			# DELIVERREMOTESAID
Ll820:
	copy ad1 sl dx
	jpl i Lp929
	.word 17
	lda ,b -119
	sta ,b -114
	lda ,b -119
	sta ,b -110
Ll790:
	lda ,b -119
	add ,b -118
	copy sa dt
	lda ,b -110
	skp da lst st
	jmp Ll791
	copy sa dx
	ldt Lp931
	lbyt
	sax 0
	ldt Lp932
	sta ,b -107
	lbyt
	copy sa dt
	lda ,b -107
	skp da ueq st
	jmp Ll791
	lda ,b -110
	aaa 1
	sta ,b -110
	jmp Ll790
Ll791:
	lda ,b -110
	sub ,b -114
	sta ,b -113
	lda ,b -119
	add ,b -118
	copy sa dt
	lda ,b -110
	skp da gre st
	jmp Ll793
	jpl i Lp934
Ll793:
Ll792:
	aaa 1
	sta ,b -112
	lda ,b -119
	add ,b -118
	sub ,b -112
	sta ,b -111
	saa 1
	sta ,b -117
	ldt i Lp935
	skp dt gre sa
	jmp i Lp936
Ll796:
	ldx ,b -117
	lda ,x i Lp937
	sat 1
	skp da eql st
	jmp i Lp938
	saa 1
	sta ,b -108
	lda ,x i Lp939
	ldt ,b -113
	skp da ueq st
	jmp Ll801
	stz ,b -108
	jmp Ll800
Ll801:
	saa 1
	sta ,b -116
	ldt ,b -113
	skp dt gre sa
	jmp Ll805
Ll804:
	lda ,b -117
	sha 4
	add ,b -116
	sta ,b -107
	lda ,b -114
	add ,b -116
	aaa -1
	sta ,b -106
	ldx ,b -107
	ldt Lp943
	lbyt
	ldx ,b -106
	ldt Lp931
	sta ,b -107
	lbyt
	copy sa dt
	lda ,b -107
	skp da ueq st
	jmp Ll807
	stz ,b -108
Ll807:
Ll806:
	ldx ,b -116
	copy ad1 sx da
	sta ,b -116
	ldt ,b -113
	skp dx eql st
	jmp Ll804
Ll805:
Ll802:
Ll803:
Ll800:
	lda ,b -108
	jaz Ll809
	lda i Lp946
	sax 0
	ldt Lp947
	sbyt
	saa 2
	sta ,b -115
	saa 1
	sta ,b -116
	ldt ,b -120
	skp dt gre sa
	jmp Ll813
Ll812:
	lda ,b -121
	add ,b -116
	aaa -1
	copy sa dx
	ldt Lp931
	lbyt
	ldx ,b -115
	ldt Lp947
	sbyt
	copy ad1 sx da
	sta ,b -115
	ldx ,b -116
	copy ad1 sx da
	sta ,b -116
	ldt ,b -120
	skp dx eql st
	jmp Ll812
Ll813:
Ll810:
Ll811:
	sax 0
	jmp Lk70
Lp929:	.word _5ENTR
Lp931:	.word Lv97
Lp932:	.word Lv106
Lp934:	.word _5LEAV
Lp935:	.word Lv47
Lp936:	.word Ll797
Lp937:	.word Lv55-1
Lp938:	.word Ll799
Lp939:	.word Lv58-1
Lp943:	.word Lv57-8
Lp946:	.word _KSAID
Lp947:	.word Lv99
Lk70:
	ldt Lp949
	lbyt
	ldx ,b -115
	ldt Lp947
	sbyt
	copy ad1 sx da
	sta ,b -115
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -115
	sta ,x 7
	jpl i Lp950
	jpl i Lp951
	sta ,b -115
	aaa -2
	sax 1
	ldt Lp947
	sbyt
	ldx ,b -115
	ldt Lp947
	saa 0
	sbyt
	aax 1
	ldt Lp947
	saa 0
	sbyt
	lda ,b -115
	aaa 2
	sta ,b -115
	sta ,b -109
	saa 1
	sta ,b -116
	ldt ,b -111
	skp dt gre sa
	jmp Ll817
Ll816:
	lda ,b -115
	ldt Lp953
	skp da lst st
	jmp Ll819
	lda ,b -112
	add ,b -116
	aaa -1
	copy sa dx
	ldt Lp931
	lbyt
	ldx ,b -115
	ldt Lp947
	sbyt
	copy ad1 sx da
	sta ,b -115
Ll819:
Ll818:
	ldx ,b -116
	copy ad1 sx da
	sta ,b -116
	ldt ,b -111
	skp dx eql st
	jmp Ll816
Ll817:
Ll814:
Ll815:
	lda ,b -115
	sub ,b -109
	ldx ,b -109
	aax -1
	ldt Lp947
	sbyt
	lda ,b -117
	sha 1
	copy sa dx
	ldd ,x i Lp955
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp956
	jpl i Lp951
Ll809:
Ll808:
Ll799:
Ll798:
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt i Lp935
	skp dx eql st
	jmp i Lp957
Ll797:
Ll794:
Ll795:
	jpl i Lp934
Lp949:	.word Lv103
Lp950:	.word Lr81
Lp951:	.word _5ERET
Lp953:	.word 250
Lp955:	.word Lv49-2
Lp956:	.word Lr115
Lp957:	.word Ll796
Lr123:			# SNAPSHOTREM
Ll835:
	copy ad1 sl dx
	jpl i Lp959
	.word 7
	saa 1
	sta ,b -121
	ldt i Lp960
	skp dt gre sa
	jmp Ll824
Ll823:
	ldx ,b -121
	stz ,x i Lp962
	lda ,x i Lp963
	ldt ,b -122
	skp da eql st
	jmp Ll826
	saa 1
	sta ,x i Lp962
	lda ,x i Lp965
	sta ,x i Lp966
	saa 1
	sta ,b -120
	lda ,x i Lp965
	sta ,b -119
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll830
Ll829:
	lda ,b -121
	sha 4
	add ,b -120
	sta ,b -118
	lda ,b -121
	sha 4
	add ,b -120
	sta ,b -117
	ldx ,b -118
	ldt Lp968
	lbyt
	ldx ,b -117
	ldt Lp969
	sbyt
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -119
	skp dx eql st
	jmp Ll829
Ll830:
Ll827:
Ll828:
	ldx ,b -121
	lda ,x i Lp970
	sta ,x i Lp971
	saa 1
	sta ,b -120
	lda ,x i Lp970
	sta ,b -118
	copy sa dt
	lda ,b -120
	skp dt gre sa
	jmp Ll834
Ll833:
	lda ,b -121
	sha 4
	add ,b -120
	sta ,b -117
	lda ,b -121
	sha 4
	add ,b -120
	sta ,b -116
	ldx ,b -117
	ldt Lp973
	lbyt
	ldx ,b -116
	ldt Lp974
	sbyt
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -118
	skp dx eql st
	jmp Ll833
Ll834:
Ll831:
Ll832:
Ll826:
Ll825:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp960
	skp dx eql st
	jmp Ll823
Ll824:
Ll821:
Ll822:
	jpl i Lp975
Lp959:	.word _5ENTR
Lp960:	.word Lv155
Lp962:	.word Lv161-1
Lp963:	.word Lv156-1
Lp965:	.word Lv158-1
Lp966:	.word Lv163-1
Lp968:	.word Lv157-8
Lp969:	.word Lv162-8
Lp970:	.word Lv160-1
Lp971:	.word Lv165-1
Lp973:	.word Lv159-8
Lp974:	.word Lv164-8
Lp975:	.word _5LEAV
Lr124:			# ANNOUNCEGO
Ll856:
	copy ad1 sl dx
	jpl i Lp976
	.word 7
	saa 1
	sta ,b -120
	ldt i Lp977
	skp dt gre sa
	jmp i Lp978
Ll838:
	ldx ,b -120
	lda ,x i Lp979
	sat 1
	skp da eql st
	jmp Ll841
	saa 1
	sta ,b -117
	lda ,x i Lp981
	ldt i Lp982
	skp da ueq st
	jmp Ll843
	stz ,b -117
	jmp Ll842
Ll843:
	saa 1
	sta ,b -119
	ldt i Lp982
	skp dt gre sa
	jmp Ll847
Ll846:
	lda ,b -120
	sha 4
	add ,b -119
	ldx ,b -119
	aax -1
	stx ,b -116
	copy sa dx
	ldt Lp986
	lbyt
	ldx ,b -116
	ldt Lp987
	sta ,b -116
	lbyt
	copy sa dt
	lda ,b -116
	skp da ueq st
	jmp Ll849
	stz ,b -117
Ll849:
Ll848:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp982
	skp dx eql st
	jmp Ll846
Ll847:
Ll844:
Ll845:
Ll842:
	lda ,b -117
	jaz Ll851
	lda ,b -122
	sax 0
	ldt Lp990
	sbyt
	saa 2
	sta ,b -118
	saa 1
	sta ,b -119
	ldt i Lp991
	skp dt gre sa
	jmp Ll855
Ll854:
	ldx ,b -119
	aax -1
	ldt Lp993
	lbyt
	ldx ,b -118
	ldt Lp990
	sbyt
	copy ad1 sx da
	sta ,b -118
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp991
	skp dx eql st
	jmp Ll854
Ll855:
Ll852:
Ll853:
	sax 0
	ldt Lp994
	lbyt
	ldx ,b -118
	ldt Lp990
	sbyt
	copy ad1 sx da
	sta ,b -118
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	jpl i Lp995
	jpl i Lp996
	sta ,b -118
	aaa -2
	sax 1
	ldt Lp990
	sbyt
	ldx ,b -118
	ldt Lp990
	saa 0
	sbyt
	aax 1
	ldt Lp990
	saa 0
	sbyt
	lda ,b -118
	aaa 2
	sta ,b -118
	lda ,b -120
	sha 1
	copy sa dx
	ldd ,x i Lp997
	ldx ,b -126
	std ,x 6
	lda ,b -118
	sta ,x 8
	jpl i Lp998
	jpl i Lp996
Ll851:
Ll850:
Ll841:
Ll840:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp977
	jmp Lk73
Lp976:	.word _5ENTR
Lp977:	.word Lv47
Lp978:	.word Ll839
Lp979:	.word Lv55-1
Lp981:	.word Lv58-1
Lp982:	.word Lv169
Lp986:	.word Lv57-8
Lp987:	.word Lv168
Lp990:	.word Lv99
Lp991:	.word Lv167
Lp993:	.word Lv166
Lp994:	.word Lv103
Lp995:	.word Lr81
Lp996:	.word _5ERET
Lp997:	.word Lv49-2
Lp998:	.word Lr115
Lk73:
	skp dx eql st
	jmp i Lp999
Ll839:
Ll836:
Ll837:
	jpl i Lp1000
Lp999:	.word Ll838
Lp1000:	.word _5LEAV
Lr125:			# ANNOUNCEDIFF
Ll909:
	copy ad1 sl dx
	jpl i Lp1001
	.word 12
	saa 1
	sta ,b -121
	ldt i Lp1002
	skp dt gre sa
	jmp i Lp1003
Ll859:
	ldx ,b -121
	lda ,x i Lp1004
	ldt ,b -122
	skp da eql st
	jmp i Lp1005
	stz ,b -118
	saa 1
	sta ,b -120
	ldt i Lp1002
	skp dt gre sa
	jmp Ll866
Ll865:
	ldx ,b -120
	lda ,x i Lp1007
	sat 1
	skp da eql st
	jmp Ll868
	lda ,x i Lp1009
	ldx ,b -121
	ldt ,x i Lp1010
	skp da eql st
	jmp Ll870
	ldx ,b -120
	lda ,x i Lp1012
	ldx ,b -121
	ldt ,x i Lp1013
	skp da eql st
	jmp Ll870
	saa 1
	sta ,b -118
	saa 1
	sta ,b -119
	lda ,x i Lp1010
	sta ,b -117
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll874
Ll873:
	lda ,b -120
	sha 4
	add ,b -119
	sta ,b -116
	lda ,b -121
	sha 4
	add ,b -119
	sta ,b -115
	ldx ,b -116
	ldt Lp1015
	lbyt
	ldx ,b -115
	ldt Lp1016
	sta ,b -116
	lbyt
	copy sa dt
	lda ,b -116
	skp da ueq st
	jmp Ll876
	stz ,b -118
Ll876:
Ll875:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -117
	skp dx eql st
	jmp Ll873
Ll874:
Ll871:
Ll872:
	saa 1
	sta ,b -119
	ldx ,b -121
	lda ,x i Lp1013
	sta ,b -116
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll880
Ll879:
	lda ,b -120
	sha 4
	add ,b -119
	sta ,b -115
	lda ,b -121
	sha 4
	add ,b -119
	sta ,b -114
	ldx ,b -115
	ldt Lp1019
	lbyt
	ldx ,b -114
	ldt Lp1020
	sta ,b -115
	lbyt
	copy sa dt
	lda ,b -115
	skp da ueq st
	jmp Ll882
	stz ,b -118
Ll882:
Ll881:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -116
	skp dx eql st
	jmp Ll879
Ll880:
Ll877:
Ll878:
	lda ,b -118
	jaz Ll884
	saa 2
	ldx ,b -120
	sta ,x i Lp1007
Ll884:
Ll883:
Ll870:
Ll869:
Ll868:
Ll867:
	lda ,b -118
	jaf Ll863
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp1002
	skp dx eql st
	jmp Ll865
Ll866:
Ll863:
Ll864:
	lda ,b -118
	jaf Ll886
	ldx ,b -121
	jmp Lk75
Lp1001:	.word _5ENTR
Lp1002:	.word Lv155
Lp1003:	.word Ll860
Lp1004:	.word Lv156-1
Lp1005:	.word Ll862
Lp1007:	.word Lv161-1
Lp1009:	.word Lv163-1
Lp1010:	.word Lv158-1
Lp1012:	.word Lv165-1
Lp1013:	.word Lv160-1
Lp1015:	.word Lv162-8
Lp1016:	.word Lv157-8
Lp1019:	.word Lv164-8
Lp1020:	.word Lv159-8
Lk75:
	lda ,x i Lp1010
	sta i Lp1025
	saa 1
	sta ,b -119
	lda ,x i Lp1010
	sta ,b -115
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll890
Ll889:
	lda ,b -121
	sha 4
	add ,b -119
	ldx ,b -119
	aax -1
	stx ,b -114
	copy sa dx
	ldt Lp1016
	lbyt
	ldx ,b -114
	ldt Lp1027
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -115
	skp dx eql st
	jmp Ll889
Ll890:
Ll887:
Ll888:
	ldx ,b -121
	lda ,x i Lp1013
	sta i Lp1028
	saa 1
	sta ,b -119
	lda ,x i Lp1013
	sta ,b -114
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll894
Ll893:
	lda ,b -121
	sha 4
	add ,b -119
	ldx ,b -119
	aax -1
	stx ,b -113
	copy sa dx
	ldt Lp1020
	lbyt
	ldx ,b -113
	ldt Lp1030
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -114
	skp dx eql st
	jmp Ll893
Ll894:
Ll891:
Ll892:
	lda i Lp1031
	ldx ,b -126
	sta ,x 6
	lda ,b -122
	sta ,x 7
	jpl i Lp1041
	jpl i Lp1042
Ll886:
Ll885:
Ll862:
Ll861:
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp1002
	skp dx eql st
	jmp i Lp1034
Ll860:
Ll857:
Ll858:
	saa 1
	sta ,b -120
	ldt i Lp1002
	skp dt gre sa
	jmp Ll898
Ll897:
	ldx ,b -120
	lda ,x i Lp1007
	sat 1
	skp da eql st
	jmp Ll900
	lda ,x i Lp1009
	sta i Lp1025
	saa 1
	sta ,b -119
	lda ,x i Lp1009
	sta ,b -113
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll904
Ll903:
	lda ,b -120
	sha 4
	add ,b -119
	ldx ,b -119
	aax -1
	stx ,b -112
	copy sa dx
	ldt Lp1015
	lbyt
	ldx ,b -112
	ldt Lp1027
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -113
	skp dx eql st
	jmp Ll903
Ll904:
Ll901:
Ll902:
	ldx ,b -120
	lda ,x i Lp1012
	sta i Lp1028
	saa 1
	sta ,b -119
	lda ,x i Lp1012
	sta ,b -112
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll908
Ll907:
	lda ,b -120
	sha 4
	add ,b -119
	ldx ,b -119
	aax -1
	stx ,b -111
	jmp Lk76
Lp1025:	.word Lv167
Lp1027:	.word Lv166
Lp1028:	.word Lv169
Lp1030:	.word Lv168
Lp1031:	.word _KJOINED
Lp1032:	.word Lr124
Lp1033:	.word _5ERET
Lp1034:	.word Ll859
Lk76:
	copy sa dx
	ldt Lp1039
	lbyt
	ldx ,b -111
	ldt Lp1030
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -112
	skp dx eql st
	jmp Ll907
Ll908:
Ll905:
Ll906:
	lda i Lp1040
	ldx ,b -126
	sta ,x 6
	lda ,b -122
	sta ,x 7
	jpl i Lp1032
	jpl i Lp1033
Ll900:
Ll899:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp1043
	skp dx eql st
	jmp Ll897
Ll898:
Ll895:
Ll896:
	jpl i Lp1044
Lp1039:	.word Lv164-8
Lp1040:	.word _KLEFT
Lp1041:	.word Lr124
Lp1042:	.word _5ERET
Lp1043:	.word Lv155
Lp1044:	.word _5LEAV
Lr126:			# FORWARDSAID
Ll936:
	copy ad1 sl dx
	jpl i Lp1045
	.word 10
	lda i Lp1046
	aaa 1
	sta i Lp1046
	ldt Lp1047
	skp dt lst sa
	jmp Ll911
	saa 1
	sta i Lp1046
Ll911:
Ll910:
	saa 1
	sta ,b -119
	ldt i Lp1049
	skp dt gre sa
	jmp i Lp1050
Ll914:
	ldx ,b -119
	lda ,x i Lp1051
	skp da ueq
	jmp i Lp1052
	lda ,x i Lp1053
	ldt i Lp1054
	skp da eql st
	jmp i Lp1055
	lda i Lp1056
	sax 0
	ldt Lp1057
	sbyt
	lda i Lp1058
	.word 0154760
	ldt Lp1059
	rdiv st
	sax 1
	ldt Lp1057
	sbyt
	lda i Lp1058
	.word 0154760
	ldt Lp1060
	rdiv st
	copy sd da
	sax 2
	ldt Lp1057
	sbyt
	lda i Lp1061
	aaa -1
	sax 3
	ldt Lp1057
	sbyt
	lda i Lp1046
	.word 0154760
	ldt Lp1062
	rdiv st
	sax 4
	ldt Lp1057
	sbyt
	lda i Lp1046
	.word 0154760
	ldt Lp1063
	rdiv st
	copy sd da
	sax 5
	ldt Lp1057
	sbyt
	ldx ,b -122
	lda ,x i Lp1064
	sax 6
	ldt Lp1057
	sbyt
	saa 7
	sta ,b -117
	saa 1
	sta ,b -118
	ldx ,b -122
	lda ,x i Lp1064
	sta ,b -114
	copy sa dt
	lda ,b -118
	skp dt gre sa
	jmp Ll923
Ll922:
	lda ,b -122
	sha 4
	add ,b -118
	copy sa dx
	ldt Lp1066
	lbyt
	ldx ,b -117
	ldt Lp1057
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -114
	skp dx eql st
	jmp Ll922
Ll923:
Ll920:
Ll921:
	ldx ,b -117
	ldt Lp1057
	saa 0
	sbyt
	aax 1
	ldt Lp1057
	saa 0
	sbyt
	lda ,b -117
	aaa 2
	sta ,b -117
	sta ,b -115
	saa 1
	sta ,b -118
	ldx ,b -122
	lda ,x i Lp1067
	sta ,b -113
	copy sa dt
	lda ,b -118
	skp dt gre sa
	jmp Ll927
Ll926:
	lda ,b -122
	sha 4
	add ,b -118
	copy sa dx
	ldt Lp1069
	lbyt
	ldx ,b -117
	ldt Lp1057
	jmp Lk78
Lp1045:	.word _5ENTR
Lp1046:	.word Lv121
Lp1047:	.word 32000
Lp1049:	.word Lv137
Lp1050:	.word Ll915
Lp1051:	.word Lv138-1
Lp1052:	.word Ll917
Lp1053:	.word Lv141-1
Lp1054:	.word Lv148
Lp1055:	.word Ll919
Lp1056:	.word _KTRKRLI
Lp1057:	.word Lv99
Lp1058:	.word Lv178
Lp1059:	.word 256
Lp1060:	.word 256
Lp1061:	.word _MAXHOPS
Lp1062:	.word 256
Lp1063:	.word 256
Lp1064:	.word Lv54-1
Lp1066:	.word Lv53-8
Lp1067:	.word Lv58-1
Lp1069:	.word Lv57-8
Lk78:
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -113
	skp dx eql st
	jmp Ll926
Ll927:
Ll924:
Ll925:
	sax 0
	ldt Lp1070
	lbyt
	ldx ,b -117
	ldt Lp1057
	sbyt
	copy ad1 sx da
	sta ,b -117
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll931
Ll930:
	lda ,b -117
	ldt Lp1072
	skp da lst st
	jmp Ll933
	lda ,b -121
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp1074
	lbyt
	ldx ,b -117
	ldt Lp1057
	sbyt
	copy ad1 sx da
	sta ,b -117
Ll933:
Ll932:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll930
Ll931:
Ll928:
Ll929:
	lda ,b -117
	sub ,b -115
	ldx ,b -115
	aax -1
	ldt Lp1057
	sbyt
	ldx ,b -119
	lda ,x i Lp1051
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	jpl i Lp1075
	jpl i Lp1076
	sta ,b -116
	jaf Ll935
	lda i Lp1078
	aaa 1
	sta i Lp1078
	jmp Ll934
Ll935:
	lda i Lp1080
	aaa 1
	sta i Lp1080
Ll934:
Ll919:
Ll918:
Ll917:
Ll916:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp1049
	skp dx eql st
	jmp i Lp1081
Ll915:
Ll912:
Ll913:
	jpl i Lp1082
Lp1070:	.word Lv106
Lp1072:	.word 250
Lp1074:	.word Lv97
Lp1075:	.word Lr119
Lp1076:	.word _5ERET
Lp1078:	.word Lv118
Lp1080:	.word Lv119
Lp1081:	.word Ll914
Lp1082:	.word _5LEAV
Lr127:			# LINEISNEW
Ll949:
	copy ad1 sl dx
	jpl i Lp1083
	.word 4
	saa 1
	sta ,b -119
	ldt i Lp1084
	skp dt gre sa
	jmp Ll940
Ll939:
	ldx ,b -119
	lda ,x i Lp1086
	ldt ,b -122
	skp da eql st
	jmp Ll942
	lda ,x i Lp1088
	ldt ,b -121
	skp da eql st
	jmp Ll944
	saa 0
	jpl i Lp1090
Ll944:
Ll943:
Ll942:
Ll941:
	copy ad1 sx da
	sta ,b -119
	ldt i Lp1084
	skp dx eql st
	jmp Ll939
Ll940:
Ll937:
Ll938:
	lda ,b -122
	ldx i Lp1091
	sta ,x i Lp1086
	lda ,b -121
	sta ,x i Lp1088
	copy ad1 sx da
	sta i Lp1091
	ldt i Lp1092
	skp dt lst sa
	jmp Ll946
	saa 1
	sta i Lp1091
Ll946:
Ll945:
	lda i Lp1084
	ldt i Lp1092
	skp da lst st
	jmp Ll948
	aaa 1
	sta i Lp1084
Ll948:
Ll947:
	saa 1
	jpl i Lp1090
Lp1083:	.word _5ENTR
Lp1084:	.word Lv125
Lp1086:	.word Lv122-1
Lp1088:	.word Lv123-1
Lp1090:	.word _5LEAV
Lp1091:	.word Lv124
Lp1092:	.word Lv43
Lr128:			# RELAYON
Ll972:
	copy ad1 sl dx
	jpl i Lp1095
	.word 13
	lda ,b -119
	skp gre sa
	jmp Ll951
	jpl i Lp1097
Ll951:
Ll950:
	saa 1
	sta ,b -114
	ldt i Lp1098
	skp dt gre sa
	jmp i Lp1099
Ll954:
	ldx ,b -114
	lda ,x i Lp1100
	skp da ueq
	jmp i Lp1101
	lda ,x i Lp1102
	ldt i Lp1103
	skp da eql st
	jmp i Lp1104
	lda ,x i Lp1100
	ldt ,b -122
	skp da ueq st
	jmp i Lp1105
	lda i Lp1106
	sax 0
	ldt Lp1107
	sbyt
	lda ,b -121
	.word 0154760
	ldt Lp1108
	rdiv st
	sax 1
	ldt Lp1107
	sbyt
	lda ,b -121
	.word 0154760
	ldt Lp1109
	rdiv st
	copy sd da
	sax 2
	ldt Lp1107
	sbyt
	lda ,b -119
	sax 3
	ldt Lp1107
	sbyt
	lda ,b -120
	.word 0154760
	ldt Lp1110
	rdiv st
	sax 4
	ldt Lp1107
	sbyt
	lda ,b -120
	.word 0154760
	ldt Lp1111
	rdiv st
	copy sd da
	sax 5
	ldt Lp1107
	sbyt
	lda ,b -117
	sax 6
	ldt Lp1107
	sbyt
	saa 7
	sta ,b -112
	saa 1
	sta ,b -113
	ldt ,b -117
	skp dt gre sa
	jmp Ll965
Ll964:
	lda ,b -118
	add ,b -113
	aaa -1
	copy sa dx
	ldt Lp1113
	lbyt
	ldx ,b -112
	ldt Lp1107
	sbyt
	copy ad1 sx da
	sta ,b -112
	ldx ,b -113
	copy ad1 sx da
	sta ,b -113
	ldt ,b -117
	skp dx eql st
	jmp Ll964
Ll965:
Ll962:
Ll963:
	ldx ,b -112
	ldt Lp1107
	saa 0
	sbyt
	aax 1
	ldt Lp1107
	saa 0
	sbyt
	lda ,b -112
	aaa 2
	sta ,b -112
	sta ,b -110
	saa 1
	sta ,b -113
	ldt ,b -115
	skp dt gre sa
	jmp Ll969
Ll968:
	lda ,b -112
	ldt Lp1115
	skp da lst st
	jmp Ll971
	lda ,b -116
	add ,b -113
	aaa -1
	copy sa dx
	ldt Lp1113
	lbyt
	ldx ,b -112
	ldt Lp1107
	sbyt
	copy ad1 sx da
	sta ,b -112
Ll971:
Ll970:
	ldx ,b -113
	copy ad1 sx da
	sta ,b -113
	jmp Lk81
Lp1095:	.word _5ENTR
Lp1097:	.word _5LEAV
Lp1098:	.word Lv137
Lp1099:	.word Ll955
Lp1100:	.word Lv138-1
Lp1101:	.word Ll957
Lp1102:	.word Lv141-1
Lp1103:	.word Lv148
Lp1104:	.word Ll959
Lp1105:	.word Ll961
Lp1106:	.word _KTRKRLI
Lp1107:	.word Lv99
Lp1108:	.word 256
Lp1109:	.word 256
Lp1110:	.word 256
Lp1111:	.word 256
Lp1113:	.word Lv97
Lp1115:	.word 250
Lk81:
	ldt ,b -115
	skp dx eql st
	jmp Ll968
Ll969:
Ll966:
Ll967:
	lda ,b -112
	sub ,b -110
	ldx ,b -110
	aax -1
	ldt Lp1107
	sbyt
	ldx ,b -114
	lda ,x i Lp1100
	ldx ,b -126
	sta ,x 6
	lda ,b -112
	sta ,x 7
	jpl i Lp1117
	jpl i Lp1118
	sta ,b -111
	lda i Lp1119
	aaa 1
	sta i Lp1119
Ll961:
Ll960:
Ll959:
Ll958:
Ll957:
Ll956:
	ldx ,b -114
	copy ad1 sx da
	sta ,b -114
	ldt i Lp1098
	skp dx eql st
	jmp i Lp1120
Ll955:
Ll952:
Ll953:
	jpl i Lp1097
Lp1117:	.word Lr119
Lp1118:	.word _5ERET
Lp1119:	.word Lv117
Lp1120:	.word Ll954
Lr129:			# FINDSLASH
Ll981:
	copy ad1 sl dx
	jpl i Lp1122
	.word 6
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll974
	saa -1
	jpl i Lp1124
Ll974:
Ll973:
	stz ,b -119
	lda ,b -121
	aaa -1
	sta ,b -118
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll978
Ll977:
	lda ,b -122
	add ,b -119
	copy sa dx
	ldt Lp1126
	lbyt
	sax 0
	ldt Lp1127
	sta ,b -117
	lbyt
	copy sa dt
	lda ,b -117
	skp da eql st
	jmp Ll980
	lda ,b -119
	jpl i Lp1124
Ll980:
Ll979:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll977
Ll978:
Ll975:
Ll976:
	saa -1
	jpl i Lp1124
Lp1122:	.word _5ENTR
Lp1124:	.word _5LEAV
Lp1126:	.word Lv97
Lp1127:	.word Lv106
Lr130:			# FINDBANG
Ll990:
	copy ad1 sl dx
	jpl i Lp1129
	.word 6
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll983
	saa -1
	jpl i Lp1131
Ll983:
Ll982:
	stz ,b -119
	lda ,b -121
	aaa -1
	sta ,b -118
	copy sa dt
	lda ,b -119
	skp dt gre sa
	jmp Ll987
Ll986:
	lda ,b -122
	add ,b -119
	copy sa dx
	ldt Lp1133
	lbyt
	sax 0
	ldt Lp1134
	sta ,b -117
	lbyt
	copy sa dt
	lda ,b -117
	skp da eql st
	jmp Ll989
	lda ,b -119
	jpl i Lp1131
Ll989:
Ll988:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -118
	skp dx eql st
	jmp Ll986
Ll987:
Ll984:
Ll985:
	saa -1
	jpl i Lp1131
Lp1129:	.word _5ENTR
Lp1131:	.word _5LEAV
Lp1133:	.word Lv97
Lp1134:	.word Lv108
Lr131:			# MACHINENUM
Ll1003:
	copy ad1 sl dx
	jpl i Lp1136
	.word 8
	stz ,b -117
	stz ,b -116
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll992
	saa 0
	jpl i Lp1138
Ll992:
Ll991:
	saa 1
	sta ,b -119
	ldt ,b -121
	skp dt gre sa
	jmp Ll996
Ll995:
	lda ,b -122
	add ,b -119
	aaa -1
	copy sa dx
	ldt Lp1140
	lbyt
	sta ,b -118
	sat 48
	skp da gre st
	jmp Ll998
	sat 57
	skp dt gre sa
	jmp Ll1000
	lda ,b -117
	mpy Lp1143
	sta ,b -115
	lda ,b -118
	aaa -48
	add ,b -115
	sta ,b -117
	saa 1
	sta ,b -116
Ll1000:
Ll999:
Ll998:
Ll997:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt ,b -121
	skp dx eql st
	jmp Ll995
Ll996:
Ll993:
Ll994:
	lda ,b -116
	jaf Ll1002
	saa 0
	jpl i Lp1138
Ll1002:
Ll1001:
	lda ,b -117
	jpl i Lp1138
Lp1136:	.word _5ENTR
Lp1138:	.word _5LEAV
Lp1140:	.word Lv97
Lp1143:	.word 10
Lr132:			# MACHINEBYNAME
Ll1040:
	copy ad1 sl dx
	jpl i Lp1145
	.word 8
	lda ,b -121
	sat 1
	skp da lst st
	jmp Ll1005
	saa 0
	jpl i Lp1147
Ll1005:
Ll1004:
	lda i Lp1148
	ldt ,b -121
	skp da eql st
	jmp Ll1007
	saa 1
	sta ,b -115
	saa 1
	sta ,b -118
	skp dt gre sa
	jmp Ll1011
Ll1010:
	ldx ,b -118
	aax -1
	ldt Lp1151
	lbyt
	sta ,b -117
	lda ,b -122
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp1152
	lbyt
	sta ,b -116
	lda ,b -117
	sat 96
	skp dt lst sa
	jmp Ll1013
	aaa -32
	sta ,b -117
Ll1013:
Ll1012:
	lda ,b -116
	sat 96
	skp dt lst sa
	jmp Ll1015
	aaa -32
	sta ,b -116
Ll1015:
Ll1014:
	copy sa dt
	lda ,b -117
	skp da ueq st
	jmp Ll1017
	stz ,b -115
Ll1017:
Ll1016:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll1010
Ll1011:
Ll1008:
Ll1009:
	lda ,b -115
	jaz Ll1019
	lda i Lp1157
	jpl i Lp1170
Ll1019:
Ll1018:
Ll1007:
Ll1006:
	saa 1
	sta ,b -119
	ldt i Lp1158
	skp dt gre sa
	jmp Ll1023
Ll1022:
	ldx ,b -119
	lda ,x i Lp1160
	jaz Ll1025
	lda ,x i Lp1162
	ldt ,b -121
	skp da eql st
	jmp Ll1027
	saa 1
	sta ,b -115
	saa 1
	sta ,b -118
	skp dt gre sa
	jmp Ll1031
Ll1030:
	lda ,b -119
	sha 4
	add ,b -118
	copy sa dx
	ldt Lp1165
	lbyt
	sta ,b -117
	lda ,b -122
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp1152
	lbyt
	sta ,b -116
	lda ,b -117
	sat 96
	skp dt lst sa
	jmp Ll1033
	aaa -32
	sta ,b -117
Ll1033:
Ll1032:
	lda ,b -116
	sat 96
	skp dt lst sa
	jmp Ll1035
	aaa -32
	sta ,b -116
Ll1035:
Ll1034:
	copy sa dt
	lda ,b -117
	skp da ueq st
	jmp Ll1037
	stz ,b -115
Ll1037:
Ll1036:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -121
	skp dx eql st
	jmp Ll1030
Ll1031:
Ll1028:
Ll1029:
	lda ,b -115
	jaz Ll1039
	ldx ,b -119
	lda ,x i Lp1160
	jpl i Lp1170
Ll1039:
Ll1038:
Ll1027:
Ll1026:
Ll1025:
Ll1024:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp1158
	jmp Lk86
Lp1145:	.word _5ENTR
Lp1147:	.word _5LEAV
Lp1148:	.word Lv134
Lp1151:	.word Lv133
Lp1152:	.word Lv97
Lp1157:	.word Lv178
Lp1158:	.word Lv137
Lp1160:	.word Lv138-1
Lp1162:	.word Lv140-1
Lp1165:	.word Lv139-8
Lk86:
	skp dx eql st
	jmp Ll1022
Ll1023:
Ll1020:
Ll1021:
	saa 0
	jpl i Lp1147
Lp1170:	.word _5LEAV
Lr133:			# SAMERMT
Ll1053:
	copy ad1 sl dx
	jpl i Lp1171
	.word 7
	ldx ,b -122
	lda ,x i Lp1172
	ldt ,b -120
	skp da ueq st
	jmp Ll1042
	saa 0
	jpl i Lp1174
Ll1042:
Ll1041:
	saa 1
	sta ,b -118
	ldt ,b -120
	skp dt gre sa
	jmp Ll1046
Ll1045:
	lda ,b -122
	sha 4
	add ,b -118
	copy sa dx
	ldt Lp1176
	lbyt
	sta ,b -117
	lda ,b -121
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp1177
	lbyt
	sta ,b -116
	lda ,b -117
	sat 96
	skp dt lst sa
	jmp Ll1048
	aaa -32
	sta ,b -117
Ll1048:
Ll1047:
	lda ,b -116
	sat 96
	skp dt lst sa
	jmp Ll1050
	aaa -32
	sta ,b -116
Ll1050:
Ll1049:
	copy sa dt
	lda ,b -117
	skp da ueq st
	jmp Ll1052
	saa 0
	jpl i Lp1174
Ll1052:
Ll1051:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -120
	skp dx eql st
	jmp Ll1045
Ll1046:
Ll1043:
Ll1044:
	saa 1
	jpl i Lp1174
Lp1171:	.word _5ENTR
Lp1172:	.word Lv158-1
Lp1174:	.word _5LEAV
Lp1176:	.word Lv157-8
Lp1177:	.word Lv97
Lr134:			# RESOLVETO
Ll1080:
	copy ad1 sl dx
	jpl i Lp1181
	.word 4
	stz i Lp1182
	stz i Lp1183
	stz i Lp1184
	stz i Lp1185
	lda ,b -120
	jaz Ll1081
	ldt i Lp1187
	skp da eql st
	jmp Ll1055
Ll1081:
	saa 1
	sta ,b -119
	ldt i Lp1189
	skp dt gre sa
	jmp Ll1059
Ll1058:
	ldx ,b -119
	lda ,x i Lp1191
	sat 1
	skp da eql st
	jmp Ll1061
	copy sx da
	ldx ,b -126
	sta ,x 6
	lda ,b -122
	sta ,x 7
	lda ,b -121
	sta ,x 8
	jpl i Lp1193
	jpl i Lp1194
	sat 1
	skp da eql st
	jmp Ll1063
	lda i Lp1182
	aaa 1
	sta i Lp1182
	lda i Lp1183
	jaf Ll1065
	lda ,b -119
	sta i Lp1183
	lda i Lp1187
	sta i Lp1185
Ll1065:
Ll1064:
Ll1063:
Ll1062:
Ll1061:
Ll1060:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp1189
	skp dx eql st
	jmp Ll1058
Ll1059:
Ll1056:
Ll1057:
Ll1055:
Ll1054:
	saa 1
	sta ,b -119
	ldt i Lp1197
	skp dt gre sa
	jmp Ll1069
Ll1068:
	ldx ,b -119
	lda ,x i Lp1199
	jaz Ll1071
	lda ,b -120
	jaz Ll1082
	ldt ,x i Lp1199
	skp da eql st
	jmp Ll1073
Ll1082:
	copy sx da
	ldx ,b -126
	sta ,x 6
	lda ,b -122
	sta ,x 7
	lda ,b -121
	sta ,x 8
	jpl i Lp1203
	jpl i Lp1194
	sat 1
	skp da eql st
	jmp Ll1075
	lda i Lp1182
	aaa 1
	sta i Lp1182
	lda i Lp1184
	jaf Ll1077
	lda i Lp1183
	jaf Ll1079
	lda ,b -119
	sta i Lp1184
	ldx ,b -119
	lda ,x i Lp1199
	sta i Lp1185
Ll1079:
Ll1078:
Ll1077:
Ll1076:
Ll1075:
Ll1074:
Ll1073:
Ll1072:
Ll1071:
Ll1070:
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp1197
	skp dx eql st
	jmp Ll1068
Ll1069:
Ll1066:
Ll1067:
	jpl i Lp1207
Lp1181:	.word _5ENTR
Lp1182:	.word Lv181
Lp1183:	.word Lv182
Lp1184:	.word Lv183
Lp1185:	.word Lv184
Lp1187:	.word Lv178
Lp1189:	.word Lv47
Lp1191:	.word Lv55-1
Lp1193:	.word Lr75
Lp1194:	.word _5ERET
Lp1197:	.word Lv155
Lp1199:	.word Lv156-1
Lp1203:	.word Lr133
Lp1207:	.word _5LEAV
Lr135:			# PUTMACHINE
Ll1083:
	copy ad1 sl dx
	jpl i Lp1208
	.word 4
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1209
	jpl i Lp1210
	sta ,b -119
	sax 0
	ldt Lp1211
	lbyt
	ldx ,b -119
	ldt Lp1212
	sbyt
	copy ad1 sx da
	sta ,b -119
	jpl i Lp1213
Lp1208:	.word _5ENTR
Lp1209:	.word Lr81
Lp1210:	.word _5ERET
Lp1211:	.word Lv108
Lp1212:	.word Lv99
Lp1213:	.word _5LEAV
Lr136:			# PUTQUALSLOT
Ll1088:
	copy ad1 sl dx
	jpl i Lp1214
	.word 7
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp1215
	jpl i Lp1216
	sta ,b -117
	saa 1
	sta ,b -118
	ldx ,b -121
	lda ,x i Lp1217
	sta ,b -116
	copy sa dt
	lda ,b -118
	skp dt gre sa
	jmp Ll1087
Ll1086:
	lda ,b -121
	sha 4
	add ,b -118
	copy sa dx
	ldt Lp1219
	lbyt
	ldx ,b -117
	ldt Lp1220
	sbyt
	copy ad1 sx da
	sta ,b -117
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -116
	skp dx eql st
	jmp Ll1086
Ll1087:
Ll1084:
Ll1085:
	lda ,b -117
	jpl i Lp1221
Lp1214:	.word _5ENTR
Lp1215:	.word Lr135
Lp1216:	.word _5ERET
Lp1217:	.word Lv54-1
Lp1219:	.word Lv53-8
Lp1220:	.word Lv99
Lp1221:	.word _5LEAV
Lr137:			# PUTQUALIN
Ll1093:
	copy ad1 sl dx
	jpl i Lp1222
	.word 7
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp1223
	jpl i Lp1224
	sta ,b -116
	saa 1
	sta ,b -117
	ldt ,b -120
	skp dt gre sa
	jmp Ll1092
Ll1091:
	lda ,b -121
	add ,b -117
	aaa -1
	copy sa dx
	ldt Lp1226
	lbyt
	ldx ,b -116
	ldt Lp1227
	sbyt
	copy ad1 sx da
	sta ,b -116
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -120
	skp dx eql st
	jmp Ll1091
Ll1092:
Ll1089:
Ll1090:
	lda ,b -116
	jpl i Lp1228
Lp1222:	.word _5ENTR
Lp1223:	.word Lr135
Lp1224:	.word _5ERET
Lp1226:	.word Lv97
Lp1227:	.word Lv99
Lp1228:	.word _5LEAV
Lr138:			# SENDDIRBAD
Ll1104:
	copy ad1 sl dx
	jpl i Lp1229
	.word 11
	lda i Lp1230
	sax 0
	ldt Lp1231
	sbyt
	lda ,b -119
	sax 1
	ldt Lp1231
	sbyt
	saa 2
	sta ,b -114
	saa 1
	sta ,b -115
	ldt ,b -119
	skp dt gre sa
	jmp Ll1097
Ll1096:
	lda ,b -120
	add ,b -115
	aaa -1
	copy sa dx
	ldt Lp1233
	lbyt
	ldx ,b -114
	ldt Lp1231
	sbyt
	copy ad1 sx da
	sta ,b -114
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -119
	skp dx eql st
	jmp Ll1096
Ll1097:
Ll1094:
Ll1095:
	ldx ,b -114
	ldt Lp1231
	saa 0
	sbyt
	aax 1
	ldt Lp1231
	saa 0
	sbyt
	lda ,b -114
	aaa 2
	sta ,b -114
	sta ,b -113
	lda ,b -116
	aaa 1
	sta ,b -112
	saa 1
	sta ,b -115
	ldt ,b -112
	skp dt gre sa
	jmp Ll1101
Ll1100:
	lda ,b -114
	ldt Lp1235
	skp da lst st
	jmp Ll1103
	ldx ,b -115
	aax -1
	ldt ,b -118
	lbyt
	ldx ,b -114
	ldt Lp1231
	sbyt
	copy ad1 sx da
	sta ,b -114
Ll1103:
Ll1102:
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -112
	skp dx eql st
	jmp Ll1100
Ll1101:
Ll1098:
Ll1099:
	lda ,b -114
	sub ,b -113
	ldx ,b -113
	aax -1
	ldt Lp1231
	sbyt
	lda i Lp1237
	aaa 1
	sta i Lp1237
	ldd ,b -122
	ldx ,b -126
	std ,x 6
	lda ,b -114
	sta ,x 8
	jpl i Lp1238
	jpl i Lp1239
	jpl i Lp1240
Lp1229:	.word _5ENTR
Lp1230:	.word _KDIRBAD
Lp1231:	.word Lv99
Lp1233:	.word Lv97
Lp1235:	.word 250
Lp1237:	.word Lv180
Lp1238:	.word Lr115
Lp1239:	.word _5ERET
Lp1240:	.word _5LEAV
Lr139:			# SENDDIRAMBIG
Ll1137:
	copy ad1 sl dx
	jpl i Lp1241
	.word 10
	lda i Lp1242
	sax 0
	ldt Lp1243
	sbyt
	lda ,b -119
	sax 1
	ldt Lp1243
	sbyt
	saa 2
	sta ,b -116
	saa 1
	sta ,b -118
	ldt ,b -119
	skp dt gre sa
	jmp Ll1108
Ll1107:
	lda ,b -120
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp1245
	lbyt
	ldx ,b -116
	ldt Lp1243
	sbyt
	copy ad1 sx da
	sta ,b -116
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -119
	skp dx eql st
	jmp Ll1107
Ll1108:
Ll1105:
Ll1106:
	ldx ,b -116
	ldt Lp1243
	saa 0
	sbyt
	aax 1
	ldt Lp1243
	saa 0
	sbyt
	lda ,b -116
	aaa 2
	sta ,b -116
	sta ,b -115
	saa 10
	swap cld sa dd
	ldt Lp1246
	ldx ,b -126
	stf ,x 6
	lda ,b -116
	sta ,x 9
	jpl i Lp1247
	jpl i Lp1248
	sta ,b -116
	saa 1
	sta ,b -114
	saa 1
	sta ,b -118
	ldt i Lp1249
	skp dt gre sa
	jmp Ll1112
Ll1111:
	ldx ,b -118
	lda ,x i Lp1251
	sat 1
	skp da eql st
	jmp Ll1114
	copy sx da
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -119
	sta ,x 8
	jpl i Lp1253
	jpl i Lp1248
	sat 1
	skp da eql st
	jmp Ll1116
	lda ,b -114
	jaf Ll1118
	saa 1
	swap cld sa dd
	ldt Lp1256
	ldx ,b -126
	stf ,x 6
	lda ,b -116
	sta ,x 9
	jpl i Lp1247
	jpl i Lp1248
	sta ,b -116
Ll1118:
Ll1117:
	stz ,b -114
	lda ,b -116
	ldt Lp1257
	skp da lst st
	jmp Ll1120
	lda i Lp1259
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	lda ,b -116
	sta ,x 8
	jpl i Lp1260
	jpl i Lp1266
	sta ,b -116
Ll1120:
Ll1119:
Ll1116:
Ll1115:
Ll1114:
Ll1113:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt i Lp1249
	skp dx eql st
	jmp Ll1111
Ll1112:
Ll1109:
Ll1110:
	saa 1
	sta ,b -118
	ldt i Lp1261
	skp dt gre sa
	jmp Ll1124
Ll1123:
	ldx ,b -118
	lda ,x i Lp1263
	jaz Ll1126
	copy sx da
	jmp Lk94
Lp1241:	.word _5ENTR
Lp1242:	.word _KDIRBAD
Lp1243:	.word Lv99
Lp1245:	.word Lv97
Lp1246:	.word Lt61
Lp1247:	.word Lr83
Lp1248:	.word _5ERET
Lp1249:	.word Lv47
Lp1251:	.word Lv55-1
Lp1253:	.word Lr75
Lp1256:	.word Lt62
Lp1257:	.word 200
Lp1259:	.word Lv178
Lp1260:	.word Lr136
Lp1261:	.word Lv155
Lp1263:	.word Lv156-1
Lk94:
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -119
	sta ,x 8
	jpl i Lp1265
	jpl i Lp1248
	sat 1
	skp da eql st
	jmp Ll1128
	lda ,b -114
	jaf Ll1130
	saa 1
	swap cld sa dd
	ldt Lp1269
	ldx ,b -126
	stf ,x 6
	lda ,b -116
	sta ,x 9
	jpl i Lp1247
	jpl i Lp1248
	sta ,b -116
Ll1130:
Ll1129:
	stz ,b -114
	lda ,b -116
	ldt Lp1271
	skp da lst st
	jmp Ll1132
	ldx ,b -118
	lda ,x i Lp1263
	ldx ,b -126
	sta ,x 6
	lda ,b -116
	sta ,x 7
	jpl i Lp1273
	jpl i Lp1248
	sta ,b -116
	saa 1
	sta ,b -117
	ldx ,b -118
	lda ,x i Lp1274
	sta ,b -113
	copy sa dt
	lda ,b -117
	skp dt gre sa
	jmp Ll1136
Ll1135:
	lda ,b -118
	sha 4
	add ,b -117
	copy sa dx
	ldt Lp1276
	lbyt
	ldx ,b -116
	ldt Lp1243
	sbyt
	copy ad1 sx da
	sta ,b -116
	ldx ,b -117
	copy ad1 sx da
	sta ,b -117
	ldt ,b -113
	skp dx eql st
	jmp Ll1135
Ll1136:
Ll1133:
Ll1134:
Ll1132:
Ll1131:
Ll1128:
Ll1127:
Ll1126:
Ll1125:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt i Lp1261
	skp dx eql st
	jmp Ll1123
Ll1124:
Ll1121:
Ll1122:
	lda ,b -116
	sub ,b -115
	ldx ,b -115
	aax -1
	ldt Lp1243
	sbyt
	lda i Lp1277
	aaa 1
	sta i Lp1277
	ldd ,b -122
	ldx ,b -126
	std ,x 6
	lda ,b -116
	sta ,x 8
	jpl i Lp1278
	jpl i Lp1248
	jpl i Lp1279
Lp1265:	.word Lr133
Lp1266:	.word _5ERET
Lp1269:	.word Lt63
Lp1271:	.word 200
Lp1273:	.word Lr135
Lp1274:	.word Lv158-1
Lp1276:	.word Lv157-8
Lp1277:	.word Lv180
Lp1278:	.word Lr115
Lp1279:	.word _5LEAV
Lt61:
	.word 0x7768
	.word 0x6963
	.word 0x6820
	.word 0x6f6e
	.word 0x653f
	.word 0x2000
Lt62:
	.word 0x2c20
Lt63:
	.word 0x2c20
Lr140:			# SENDDIRSENT
Ll1138:
	copy ad1 sl dx
	jpl i Lp1280
	.word 6
	lda i Lp1281
	sax 0
	ldt Lp1282
	sbyt
	sax 1
	ldt Lp1282
	saa 0
	sbyt
	saa 2
	sta ,b -117
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	lda ,b -118
	sta ,x 8
	lda ,b -117
	sta ,x 9
	jpl i Lp1283
	jpl i Lp1284
	sta ,b -117
	aaa -2
	sax 1
	ldt Lp1282
	sbyt
	ldx ,b -117
	ldt Lp1282
	saa 0
	sbyt
	aax 1
	ldt Lp1282
	saa 0
	sbyt
	lda ,b -117
	aaa 2
	sta ,b -117
	lda i Lp1285
	aaa 1
	sta i Lp1285
	ldd ,b -122
	ldx ,b -126
	std ,x 6
	lda ,b -117
	sta ,x 8
	jpl i Lp1286
	jpl i Lp1284
	jpl i Lp1287
Lp1280:	.word _5ENTR
Lp1281:	.word _KDIRSEN
Lp1282:	.word Lv99
Lp1283:	.word Lr137
Lp1284:	.word _5ERET
Lp1285:	.word Lv179
Lp1286:	.word Lr115
Lp1287:	.word _5LEAV
Lr141:			# DELIVERLOCAL
Ll1145:
	copy ad1 sl dx
	jpl i Lp1288
	.word 7
	lda i Lp1289
	sax 0
	ldt Lp1290
	sbyt
	sax 1
	ldt Lp1290
	saa 0
	sbyt
	saa 2
	sta ,b -117
	lda i Lp1291
	ldx ,b -126
	sta ,x 6
	lda ,b -122
	sta ,x 7
	lda ,b -117
	sta ,x 8
	jpl i Lp1292
	jpl i Lp1293
	sta ,b -117
	aaa -2
	sax 1
	ldt Lp1290
	sbyt
	ldx ,b -117
	ldt Lp1290
	saa 0
	sbyt
	aax 1
	ldt Lp1290
	saa 0
	sbyt
	lda ,b -117
	aaa 2
	sta ,b -117
	sta ,b -116
	saa 1
	sta ,b -118
	ldt ,b -119
	skp dt gre sa
	jmp Ll1142
Ll1141:
	lda ,b -117
	ldt Lp1295
	skp da lst st
	jmp Ll1144
	lda ,b -120
	add ,b -118
	aaa -1
	copy sa dx
	ldt Lp1297
	lbyt
	ldx ,b -117
	ldt Lp1290
	sbyt
	copy ad1 sx da
	sta ,b -117
Ll1144:
Ll1143:
	ldx ,b -118
	copy ad1 sx da
	sta ,b -118
	ldt ,b -119
	skp dx eql st
	jmp Ll1141
Ll1142:
Ll1139:
Ll1140:
	lda ,b -117
	sub ,b -116
	ldx ,b -116
	aax -1
	ldt Lp1290
	sbyt
	lda ,b -121
	sha 1
	copy sa dx
	ldd ,x i Lp1298
	ldx ,b -126
	std ,x 6
	lda ,b -117
	sta ,x 8
	jpl i Lp1299
	jpl i Lp1293
	jpl i Lp1300
Lp1288:	.word _5ENTR
Lp1289:	.word _KDIRGOT
Lp1290:	.word Lv99
Lp1291:	.word Lv178
Lp1292:	.word Lr136
Lp1293:	.word _5ERET
Lp1295:	.word 250
Lp1297:	.word Lv97
Lp1298:	.word Lv49-2
Lp1299:	.word Lr115
Lp1300:	.word _5LEAV
Lr142:			# SENDDIRTRUNK
Ll1162:
	copy ad1 sl dx
	jpl i Lp1301
	.word 12
	lda i Lp1302
	aaa 1
	sta i Lp1302
	ldt Lp1303
	skp dt lst sa
	jmp Ll1147
	saa 1
	sta i Lp1302
Ll1147:
Ll1146:
	lda i Lp1305
	sax 0
	ldt Lp1306
	sbyt
	lda i Lp1307
	.word 0154760
	ldt Lp1308
	rdiv st
	sax 1
	ldt Lp1306
	sbyt
	lda i Lp1307
	.word 0154760
	ldt Lp1309
	rdiv st
	copy sd da
	sax 2
	ldt Lp1306
	sbyt
	lda i Lp1310
	aaa -1
	sax 3
	ldt Lp1306
	sbyt
	lda i Lp1302
	.word 0154760
	ldt Lp1311
	rdiv st
	sax 4
	ldt Lp1306
	sbyt
	lda i Lp1302
	.word 0154760
	ldt Lp1312
	rdiv st
	copy sd da
	sax 5
	ldt Lp1306
	sbyt
	ldx ,b -122
	lda ,x i Lp1313
	sax 6
	ldt Lp1306
	sbyt
	saa 7
	sta ,b -114
	saa 1
	sta ,b -115
	ldx ,b -122
	lda ,x i Lp1313
	sta ,b -111
	copy sa dt
	lda ,b -115
	skp dt gre sa
	jmp Ll1151
Ll1150:
	lda ,b -122
	sha 4
	add ,b -115
	copy sa dx
	ldt Lp1315
	lbyt
	ldx ,b -114
	ldt Lp1306
	sbyt
	copy ad1 sx da
	sta ,b -114
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -111
	skp dx eql st
	jmp Ll1150
Ll1151:
Ll1148:
Ll1149:
	ldx ,b -114
	ldt Lp1306
	saa 0
	sbyt
	aax 1
	ldt Lp1306
	saa 0
	sbyt
	lda ,b -114
	aaa 2
	sta ,b -114
	sta ,b -112
	saa 1
	sta ,b -115
	ldt ,b -119
	skp dt gre sa
	jmp Ll1155
Ll1154:
	lda ,b -120
	add ,b -115
	aaa -1
	copy sa dx
	ldt Lp1317
	lbyt
	ldx ,b -114
	ldt Lp1306
	sbyt
	copy ad1 sx da
	sta ,b -114
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -119
	skp dx eql st
	jmp Ll1154
Ll1155:
Ll1152:
Ll1153:
	sax 0
	ldt Lp1318
	lbyt
	ldx ,b -114
	ldt Lp1306
	sbyt
	copy ad1 sx da
	sta ,b -114
	jmp Lk98
Lp1301:	.word _5ENTR
Lp1302:	.word Lv121
Lp1303:	.word 32000
Lp1305:	.word _KTRKDIR
Lp1306:	.word Lv99
Lp1307:	.word Lv178
Lp1308:	.word 256
Lp1309:	.word 256
Lp1310:	.word _MAXHOPS
Lp1311:	.word 256
Lp1312:	.word 256
Lp1313:	.word Lv54-1
Lp1315:	.word Lv53-8
Lp1317:	.word Lv97
Lp1318:	.word Lv106
Lk98:
	saa 1
	sta ,b -115
	ldt ,b -117
	skp dt gre sa
	jmp Ll1159
Ll1158:
	lda ,b -114
	ldt Lp1320
	skp da lst st
	jmp Ll1161
	lda ,b -118
	add ,b -115
	aaa -1
	copy sa dx
	ldt Lp1317
	lbyt
	ldx ,b -114
	ldt Lp1306
	sbyt
	copy ad1 sx da
	sta ,b -114
Ll1161:
Ll1160:
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -117
	skp dx eql st
	jmp Ll1158
Ll1159:
Ll1156:
Ll1157:
	lda ,b -114
	sub ,b -112
	ldx ,b -112
	aax -1
	ldt Lp1306
	sbyt
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	lda ,b -114
	sta ,x 7
	jpl i Lp1322
	jpl i Lp1323
	sta ,b -113
	jpl i Lp1324
Lp1320:	.word 250
Lp1322:	.word Lr119
Lp1323:	.word _5ERET
Lp1324:	.word _5LEAV
Lr143:			# SENDTRKBAD
Ll1179:
	copy ad1 sl dx
	jpl i Lp1325
	.word 15
	lda i Lp1326
	sax 0
	ldt Lp1327
	sbyt
	lda i Lp1328
	.word 0154760
	ldt Lp1329
	rdiv st
	sax 1
	ldt Lp1327
	sbyt
	lda i Lp1328
	.word 0154760
	ldt Lp1330
	rdiv st
	copy sd da
	sax 2
	ldt Lp1327
	sbyt
	lda i Lp1331
	aaa -1
	sax 3
	ldt Lp1327
	sbyt
	lda ,b -121
	.word 0154760
	ldt Lp1332
	rdiv st
	sax 4
	ldt Lp1327
	sbyt
	lda ,b -121
	.word 0154760
	ldt Lp1333
	rdiv st
	copy sd da
	sax 5
	ldt Lp1327
	sbyt
	lda ,b -119
	sax 6
	ldt Lp1327
	sbyt
	saa 7
	sta ,b -111
	saa 1
	sta ,b -112
	ldt ,b -119
	skp dt gre sa
	jmp Ll1166
Ll1165:
	lda ,b -120
	add ,b -112
	aaa -1
	copy sa dx
	ldt Lp1335
	lbyt
	ldx ,b -111
	ldt Lp1327
	sbyt
	copy ad1 sx da
	sta ,b -111
	ldx ,b -112
	copy ad1 sx da
	sta ,b -112
	ldt ,b -119
	skp dx eql st
	jmp Ll1165
Ll1166:
Ll1163:
Ll1164:
	ldx ,b -111
	ldt Lp1327
	saa 0
	sbyt
	aax 1
	ldt Lp1327
	saa 0
	sbyt
	lda ,b -111
	aaa 2
	sta ,b -111
	sta ,b -109
	saa 1
	sta ,b -112
	ldt ,b -117
	skp dt gre sa
	jmp Ll1170
Ll1169:
	lda ,b -111
	ldt Lp1337
	skp da lst st
	jmp Ll1172
	lda ,b -118
	add ,b -112
	aaa -1
	copy sa dx
	ldt Lp1335
	lbyt
	ldx ,b -111
	ldt Lp1327
	sbyt
	copy ad1 sx da
	sta ,b -111
Ll1172:
Ll1171:
	ldx ,b -112
	copy ad1 sx da
	sta ,b -112
	ldt ,b -117
	skp dx eql st
	jmp Ll1169
Ll1170:
Ll1167:
Ll1168:
	sax 0
	ldt Lp1339
	lbyt
	ldx ,b -111
	ldt Lp1327
	sbyt
	copy ad1 sx da
	sta ,b -111
	lda ,b -114
	aaa 1
	sta ,b -108
	saa 1
	sta ,b -112
	ldt ,b -108
	skp dt gre sa
	jmp Ll1176
Ll1175:
	lda ,b -111
	jmp Lk100
Lp1325:	.word _5ENTR
Lp1326:	.word _KTRKDBA
Lp1327:	.word Lv99
Lp1328:	.word Lv178
Lp1329:	.word 256
Lp1330:	.word 256
Lp1331:	.word _MAXHOPS
Lp1332:	.word 256
Lp1333:	.word 256
Lp1335:	.word Lv97
Lp1337:	.word 250
Lp1339:	.word Lv106
Lk100:
	ldt Lp1341
	skp da lst st
	jmp Ll1178
	ldx ,b -112
	aax -1
	ldt ,b -116
	lbyt
	ldx ,b -111
	ldt Lp1327
	sbyt
	copy ad1 sx da
	sta ,b -111
Ll1178:
Ll1177:
	ldx ,b -112
	copy ad1 sx da
	sta ,b -112
	ldt ,b -108
	skp dx eql st
	jmp Ll1175
Ll1176:
Ll1173:
Ll1174:
	lda ,b -111
	sub ,b -109
	ldx ,b -109
	aax -1
	ldt Lp1327
	sbyt
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -111
	sta ,x 7
	jpl i Lp1343
	jpl i Lp1344
	sta ,b -110
	jpl i Lp1345
Lp1341:	.word 250
Lp1343:	.word Lr119
Lp1344:	.word _5ERET
Lp1345:	.word _5LEAV
Lr144:			# HANDLEDIRECT
Ll1202:
	copy ad1 sl dx
	jpl i Lp1346
	.word 14
	lda ,b -121
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp1347
	jpl i Lp1348
	sta ,b -119
	sat 1
	skp da lst st
	jmp Ll1181
	lda ,b -122
	sha 1
	copy sa dx
	ldd ,x i Lp1350
	ldx ,b -126
	std ,x 6
	lda ,b -121
	sta ,x 8
	stz ,x 9
	saa 64
	swap cld sa dd
	ldt Lp1351
	stf ,x 10
	jpl i Lp1352
	jpl i Lp1348
	jpl i Lp1353
Ll1181:
Ll1180:
	lda ,b -121
	sta ,b -118
	lda ,b -119
	sta ,b -117
	lda ,b -121
	add ,b -119
	aaa 1
	sta ,b -116
	lda ,b -120
	sub ,b -119
	aaa -1
	sta ,b -115
	sat 1
	skp da lst st
	jmp Ll1183
	lda ,b -122
	sha 1
	copy sa dx
	ldd ,x i Lp1350
	ldx ,b -126
	std ,x 6
	lda ,b -118
	sta ,x 8
	lda ,b -117
	sta ,x 9
	saa 40
	swap cld sa dd
	ldt Lp1355
	stf ,x 10
	jpl i Lp1352
	jpl i Lp1348
	jpl i Lp1353
Ll1183:
Ll1182:
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	jpl i Lp1356
	jpl i Lp1348
	sta ,b -114
	jap Ll1185
	lda ,b -118
	sta ,b -112
	lda ,b -117
	sta ,b -111
	stz ,b -113
	jmp Ll1184
Ll1185:
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -114
	sta ,x 7
	jpl i Lp1359
	jpl i Lp1348
	sta ,b -113
	jaf Ll1187
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -114
	sta ,x 7
	jpl i Lp1361
	jpl i Lp1348
	sta ,b -113
Ll1187:
Ll1186:
	lda ,b -118
	add ,b -114
	aaa 1
	sta ,b -112
	lda ,b -117
	sub ,b -114
	aaa -1
	sta ,b -111
	lda ,b -113
	jaf Ll1189
	lda ,b -122
	sha 1
	copy sa dx
	ldd ,x i Lp1350
	ldx ,b -126
	std ,x 6
	lda ,b -118
	sta ,x 8
	lda ,b -117
	sta ,x 9
	saa 49
	swap cld sa dd
	ldt Lp1363
	stf ,x 10
	jpl i Lp1352
	jpl i Lp1348
	jpl i Lp1353
Ll1189:
Ll1188:
	lda ,b -111
	jmp Lk102
Lp1346:	.word _5ENTR
Lp1347:	.word Lr129
Lp1348:	.word _5ERET
Lp1350:	.word Lv49-2
Lp1351:	.word Lt64
Lp1352:	.word Lr138
Lp1353:	.word _5LEAV
Lp1355:	.word Lt65
Lp1356:	.word Lr130
Lp1359:	.word Lr131
Lp1361:	.word Lr132
Lp1363:	.word Lt66
Lk102:
	sat 1
	skp da lst st
	jmp Ll1191
	lda ,b -122
	sha 1
	copy sa dx
	ldd ,x i Lp1350
	ldx ,b -126
	std ,x 6
	lda ,b -118
	sta ,x 8
	lda ,b -117
	sta ,x 9
	saa 55
	swap cld sa dd
	ldt Lp1365
	stf ,x 10
	jpl i Lp1352
	jpl i Lp1348
	jpl i Lp1353
Ll1191:
Ll1190:
Ll1184:
	lda ,b -112
	ldx ,b -126
	sta ,x 6
	lda ,b -111
	sta ,x 7
	lda ,b -113
	sta ,x 8
	jpl i Lp1369
	jpl i Lp1348
	lda i Lp1370
	jaf Ll1193
	lda ,b -122
	sha 1
	copy sa dx
	ldd ,x i Lp1350
	ldx ,b -126
	std ,x 6
	lda ,b -118
	sta ,x 8
	lda ,b -117
	sta ,x 9
	saa 61
	swap cld sa dd
	ldt Lp1372
	stf ,x 10
	jpl i Lp1352
	jpl i Lp1348
	jpl i Lp1353
Ll1193:
Ll1192:
	lda i Lp1370
	sat 1
	skp dt lst sa
	jmp Ll1195
	lda ,b -122
	sha 1
	copy sa dx
	ldd ,x i Lp1350
	ldx ,b -126
	std ,x 6
	lda ,b -112
	sta ,x 8
	lda ,b -111
	sta ,x 9
	jpl i Lp1374
	jpl i Lp1348
	jpl i Lp1353
Ll1195:
Ll1194:
	lda i Lp1375
	skp lst sa
	jmp Ll1197
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda i Lp1375
	sta ,x 7
	lda ,b -116
	sta ,x 8
	lda ,b -115
	sta ,x 9
	jpl i Lp1377
	jpl i Lp1348
	lda ,b -122
	sha 1
	copy sa dx
	ldd ,x i Lp1350
	ldx ,b -126
	std ,x 6
	lda i Lp1378
	sta ,x 8
	lda ,b -112
	sta ,x 9
	lda ,b -111
	sta ,x 10
	jpl i Lp1393
	jpl i Lp1348
	jpl i Lp1353
Ll1197:
Ll1196:
	lda i Lp1380
	ldx ,b -126
	sta ,x 6
	jpl i Lp1381
	jpl i Lp1348
	sta ,b -110
	jaf Ll1199
	lda ,b -122
	sha 1
	copy sa dx
	ldd ,x i Lp1350
	ldx ,b -126
	std ,x 6
	lda ,b -118
	sta ,x 8
	lda ,b -117
	sta ,x 9
	saa 45
	swap cld sa dd
	ldt Lp1383
	stf ,x 10
	jpl i Lp1352
	jpl i Lp1348
	jpl i Lp1353
Ll1199:
Ll1198:
	ldx ,b -110
	lda ,x i Lp1384
	ldt i Lp1385
	skp da ueq st
	jmp Ll1201
	lda ,b -122
	jmp Lk103
Lp1365:	.word Lt67
Lp1369:	.word Lr134
Lp1370:	.word Lv181
Lp1372:	.word Lt68
Lp1374:	.word Lr139
Lp1375:	.word Lv182
Lp1377:	.word Lr141
Lp1378:	.word Lv178
Lp1379:	.word Lr140
Lp1380:	.word Lv184
Lp1381:	.word Lr120
Lp1383:	.word Lt69
Lp1384:	.word Lv141-1
Lp1385:	.word Lv148
Lk103:
	sha 1
	copy sa dx
	ldd ,x i Lp1387
	ldx ,b -126
	std ,x 6
	lda ,b -118
	sta ,x 8
	lda ,b -117
	sta ,x 9
	saa 42
	swap cld sa dd
	ldt Lp1388
	stf ,x 10
	jpl i Lp1389
	jpl i Lp1390
	jpl i Lp1391
Ll1201:
Ll1200:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda i Lp1380
	sta ,x 7
	lda ,b -112
	sta ,x 8
	lda ,b -111
	sta ,x 9
	lda ,b -116
	sta ,x 10
	lda ,b -115
	sta ,x 11
	jpl i Lp1392
	jpl i Lp1390
	sta ,b -109
	lda ,b -122
	sha 1
	copy sa dx
	ldd ,x i Lp1387
	ldx ,b -126
	std ,x 6
	lda i Lp1380
	sta ,x 8
	lda ,b -112
	sta ,x 9
	lda ,b -111
	sta ,x 10
	jpl i Lp1379
	jpl i Lp1390
	jpl i Lp1391
Lp1387:	.word Lv49-2
Lp1388:	.word Lt70
Lp1389:	.word Lr138
Lp1390:	.word _5ERET
Lp1391:	.word _5LEAV
Lp1392:	.word Lr142
Lp1393:	.word Lr140
Lt64:
	.word 0x6120
	.word 0x6469
	.word 0x7265
	.word 0x6374
	.word 0x206d
	.word 0x6573
	.word 0x7361
	.word 0x6765
	.word 0x2069
	.word 0x7320
	.word 0x4e41
	.word 0x4d45
	.word 0x2f74
	.word 0x6578
	.word 0x7420
	.word 0x2d20
	.word 0x6120
	.word 0x6e61
	.word 0x6d65
	.word 0x2c20
	.word 0x6120
	.word 0x736c
	.word 0x6173
	.word 0x682c
	.word 0x2074
	.word 0x6865
	.word 0x6e20
	.word 0x7768
	.word 0x6174
	.word 0x2074
	.word 0x6f20
	.word 0x7361
	.word 0x7900
Lt65:
	.word 0x7468
	.word 0x6572
	.word 0x6520
	.word 0x7761
	.word 0x7320
	.word 0x6e6f
	.word 0x7468
	.word 0x696e
	.word 0x6720
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7468
	.word 0x6520
	.word 0x736c
	.word 0x6173
	.word 0x6820
	.word 0x746f
	.word 0x2073
	.word 0x656e
	.word 0x6400
Lt66:
	.word 0x6e6f
	.word 0x206d
	.word 0x6163
	.word 0x6869
	.word 0x6e65
	.word 0x206f
	.word 0x6620
	.word 0x7468
	.word 0x6174
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x6f72
	.word 0x206e
	.word 0x756d
	.word 0x6265
	.word 0x7220
	.word 0x2d20
	.word 0x7472
	.word 0x7920
	.word 0x4431
	.word 0x3032
	.word 0x2152
	.word 0x4f4e
	.word 0x4e59
Lt67:
	.word 0x7468
	.word 0x6572
	.word 0x6520
	.word 0x6973
	.word 0x2061
	.word 0x206d
	.word 0x6163
	.word 0x6869
	.word 0x6e65
	.word 0x2062
	.word 0x7574
	.word 0x206e
	.word 0x6f20
	.word 0x6e61
	.word 0x6d65
	.word 0x2061
	.word 0x6674
	.word 0x6572
	.word 0x2069
	.word 0x7420
	.word 0x2d20
	.word 0x7472
	.word 0x7920
	.word 0x4431
	.word 0x3032
	.word 0x2152
	.word 0x4f4e
	.word 0x4e59
Lt68:
	.word 0x6e6f
	.word 0x626f
	.word 0x6479
	.word 0x206f
	.word 0x6620
	.word 0x7468
	.word 0x6174
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x6973
	.word 0x2068
	.word 0x6572
	.word 0x6520
	.word 0x6e6f
	.word 0x772c
	.word 0x2061
	.word 0x6e64
	.word 0x206e
	.word 0x6f74
	.word 0x6869
	.word 0x6e67
	.word 0x2069
	.word 0x7320
	.word 0x6b65
	.word 0x7074
	.word 0x2066
	.word 0x6f72
	.word 0x206c
	.word 0x6174
	.word 0x6572
Lt69:
	.word 0x7468
	.word 0x6579
	.word 0x2061
	.word 0x7265
	.word 0x206f
	.word 0x6e20
	.word 0x6120
	.word 0x6d61
	.word 0x6368
	.word 0x696e
	.word 0x6520
	.word 0x7468
	.word 0x6973
	.word 0x206f
	.word 0x6e65
	.word 0x2068
	.word 0x6173
	.word 0x206e
	.word 0x6f20
	.word 0x7472
	.word 0x756e
	.word 0x6b20
	.word 0x746f
Lt70:
	.word 0x7468
	.word 0x6520
	.word 0x7472
	.word 0x756e
	.word 0x6b20
	.word 0x746f
	.word 0x2074
	.word 0x6865
	.word 0x6972
	.word 0x206d
	.word 0x6163
	.word 0x6869
	.word 0x6e65
	.word 0x2069
	.word 0x7320
	.word 0x646f
	.word 0x776e
	.word 0x206a
	.word 0x7573
	.word 0x7420
	.word 0x6e6f
	.word 0x7700
Lr145:			# TAKEREMDIRECT
Ll1215:
	copy ad1 sl dx
	jpl i Lp1394
	.word 15
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	jpl i Lp1395
	jpl i Lp1396
	sta ,b -116
	sat 1
	skp da lst st
	jmp Ll1204
	jpl i Lp1398
Ll1204:
Ll1203:
	lda ,b -118
	sta ,b -115
	lda ,b -116
	sta ,b -114
	lda ,b -118
	add ,b -116
	aaa 1
	sta ,b -113
	lda ,b -117
	sub ,b -116
	aaa -1
	sta ,b -112
	sat 1
	skp da lst st
	jmp Ll1206
	jpl i Lp1398
Ll1206:
Ll1205:
	lda ,b -115
	ldx ,b -126
	sta ,x 6
	lda ,b -114
	sta ,x 7
	lda i Lp1400
	sta ,x 8
	jpl i Lp1401
	jpl i Lp1415
	lda i Lp1402
	jaf Ll1208
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	lda ,b -120
	sta ,x 8
	lda ,b -119
	sta ,x 9
	lda ,b -115
	sta ,x 10
	lda ,b -114
	sta ,x 11
	saa 12
	swap cld sa dd
	ldt Lp1404
	stf ,x 12
	jpl i Lp1405
	jpl i Lp1415
	sta ,b -108
	jpl i Lp1416
Ll1208:
Ll1207:
	lda i Lp1406
	sax 0
	ldt Lp1407
	sbyt
	sax 1
	ldt Lp1407
	saa 0
	sbyt
	saa 2
	sta ,b -110
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -119
	sta ,x 8
	lda ,b -110
	sta ,x 9
	jpl i Lp1408
	jpl i Lp1415
	sta ,b -110
	aaa -2
	sax 1
	ldt Lp1407
	sbyt
	ldx ,b -110
	ldt Lp1407
	saa 0
	sbyt
	aax 1
	ldt Lp1407
	saa 0
	sbyt
	lda ,b -110
	aaa 2
	sta ,b -110
	sta ,b -109
	saa 1
	sta ,b -111
	ldt ,b -112
	skp dt gre sa
	jmp Ll1212
Ll1211:
	lda ,b -110
	ldt Lp1410
	skp da lst st
	jmp Ll1214
	lda ,b -113
	add ,b -111
	aaa -1
	copy sa dx
	ldt Lp1412
	lbyt
	ldx ,b -110
	ldt Lp1407
	sbyt
	copy ad1 sx da
	sta ,b -110
Ll1214:
Ll1213:
	ldx ,b -111
	copy ad1 sx da
	sta ,b -111
	jmp Lk105
Lp1394:	.word _5ENTR
Lp1395:	.word Lr129
Lp1396:	.word _5ERET
Lp1398:	.word _5LEAV
Lp1400:	.word Lv178
Lp1401:	.word Lr134
Lp1402:	.word Lv182
Lp1404:	.word Lt71
Lp1405:	.word Lr143
Lp1406:	.word _KDIRGOT
Lp1407:	.word Lv99
Lp1408:	.word Lr137
Lp1410:	.word 250
Lp1412:	.word Lv97
Lk105:
	ldt ,b -112
	skp dx eql st
	jmp Ll1211
Ll1212:
Ll1209:
Ll1210:
	lda ,b -110
	sub ,b -109
	ldx ,b -109
	aax -1
	ldt Lp1407
	sbyt
	lda i Lp1402
	sha 1
	copy sa dx
	ldd ,x i Lp1413
	ldx ,b -126
	std ,x 6
	lda ,b -110
	sta ,x 8
	jpl i Lp1414
	jpl i Lp1396
	jpl i Lp1398
Lp1413:	.word Lv49-2
Lp1414:	.word Lr115
Lp1415:	.word _5ERET
Lp1416:	.word _5LEAV
Lt71:
	.word 0x6e6f
	.word 0x7420
	.word 0x6c6f
	.word 0x6767
	.word 0x6564
	.word 0x2069
	.word 0x6e00
Lr146:			# TAKEREMBAD
Ll1232:
	copy ad1 sl dx
	jpl i Lp1417
	.word 12
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp1418
	jpl i Lp1419
	sta ,b -118
	sat 1
	skp da lst st
	jmp Ll1217
	jpl i Lp1421
Ll1217:
Ll1216:
	lda ,b -120
	sta ,b -117
	lda ,b -118
	sta ,b -116
	lda ,b -120
	add ,b -118
	aaa 1
	sta ,b -115
	lda ,b -119
	sub ,b -118
	aaa -1
	sta ,b -114
	sat 1
	skp da lst st
	jmp Ll1219
	jpl i Lp1438
Ll1219:
Ll1218:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	lda i Lp1423
	sta ,x 8
	jpl i Lp1424
	jpl i Lp1437
	lda i Lp1425
	jaf Ll1221
	jpl i Lp1438
Ll1221:
Ll1220:
	lda i Lp1427
	sax 0
	ldt Lp1428
	sbyt
	lda ,b -116
	sax 1
	ldt Lp1428
	sbyt
	saa 2
	sta ,b -112
	saa 1
	sta ,b -113
	ldt ,b -116
	skp dt gre sa
	jmp Ll1225
Ll1224:
	lda ,b -117
	add ,b -113
	aaa -1
	copy sa dx
	ldt Lp1430
	lbyt
	ldx ,b -112
	ldt Lp1428
	sbyt
	copy ad1 sx da
	sta ,b -112
	ldx ,b -113
	copy ad1 sx da
	sta ,b -113
	ldt ,b -116
	skp dx eql st
	jmp Ll1224
Ll1225:
Ll1222:
Ll1223:
	ldx ,b -112
	ldt Lp1428
	saa 0
	sbyt
	aax 1
	ldt Lp1428
	saa 0
	sbyt
	lda ,b -112
	aaa 2
	sta ,b -112
	sta ,b -111
	saa 1
	sta ,b -113
	ldt ,b -114
	skp dt gre sa
	jmp Ll1229
Ll1228:
	lda ,b -112
	ldt Lp1432
	skp da lst st
	jmp Ll1231
	lda ,b -115
	add ,b -113
	aaa -1
	copy sa dx
	ldt Lp1430
	lbyt
	ldx ,b -112
	ldt Lp1428
	sbyt
	copy ad1 sx da
	sta ,b -112
Ll1231:
Ll1230:
	ldx ,b -113
	copy ad1 sx da
	sta ,b -113
	ldt ,b -114
	skp dx eql st
	jmp Ll1228
Ll1229:
Ll1226:
Ll1227:
	lda ,b -112
	sub ,b -111
	ldx ,b -111
	aax -1
	ldt Lp1428
	sbyt
	lda i Lp1434
	aaa 1
	sta i Lp1434
	lda i Lp1425
	sha 1
	jmp Lk107
Lp1417:	.word _5ENTR
Lp1418:	.word Lr129
Lp1419:	.word _5ERET
Lp1421:	.word _5LEAV
Lp1423:	.word Lv178
Lp1424:	.word Lr134
Lp1425:	.word Lv182
Lp1427:	.word _KDIRBAD
Lp1428:	.word Lv99
Lp1430:	.word Lv97
Lp1432:	.word 250
Lp1434:	.word Lv180
Lk107:
	copy sa dx
	ldd ,x i Lp1435
	ldx ,b -126
	std ,x 6
	lda ,b -112
	sta ,x 8
	jpl i Lp1436
	jpl i Lp1419
	jpl i Lp1421
Lp1435:	.word Lv49-2
Lp1436:	.word Lr115
Lp1437:	.word _5ERET
Lp1438:	.word _5LEAV
Lr147:			# PEERTICK
Ll1251:
	copy ad1 sl dx
	jpl i Lp1439
	.word 2
	saa 1
	sta ,b -122
	ldt i Lp1440
	skp dt gre sa
	jmp Ll1236
Ll1235:
	ldx ,b -122
	lda ,x i Lp1442
	jaz Ll1238
	lda ,x i Lp1444
	aaa 1
	sta ,x i Lp1444
	lda ,x i Lp1445
	ldt i Lp1446
	skp da eql st
	jmp Ll1240
	lda ,x i Lp1444
	ldt i Lp1448
	skp dt lst sa
	jmp Ll1242
	lda i Lp1450
	sta ,x i Lp1445
	lda ,x i Lp1442
	ldx ,b -126
	sta ,x 6
	jpl i Lp1451
	jpl i Lp1452
	ldx ,b -122
	lda ,x i Lp1442
	ldx ,b -126
	sta ,x 6
	jpl i Lp1453
	jpl i Lp1452
	ldx ,b -122
	lda ,x i Lp1442
	ldx ,b -126
	sta ,x 6
	jpl i Lp1454
	jpl i Lp1452
	lda i Lp1455
	ldx ,b -122
	sta ,x i Lp1456
	sta ,x i Lp1457
	saa 17
	swap cld sa dd
	ldt Lp1458
	ldx ,b -126
	stf ,x 6
	ldx ,b -122
	lda ,x i Lp1442
	ldx ,b -126
	sta ,x 9
	jpl i Lp1459
	jpl i Lp1452
	jmp Ll1241
Ll1242:
	lda ,x i Lp1444
	ldt i Lp1461
	skp da ueq st
	jmp Ll1252
	copy st da
	radd sa da
	copy sa dt
	lda ,x i Lp1444
	skp da eql st
	jmp Ll1244
Ll1252:
	lda ,x i Lp1442
	ldx ,b -126
	sta ,x 6
	lda i Lp1464
	sta ,x 7
	jpl i Lp1465
	jpl i Lp1452
	sta ,b -121
Ll1244:
Ll1243:
Ll1241:
Ll1240:
Ll1239:
	ldx ,b -122
	lda ,x i Lp1445
	ldt i Lp1446
	skp da ueq st
	jmp Ll1246
	lda ,x i Lp1457
	aaa -1
	sta ,x i Lp1457
	lda ,x i Lp1457
	skp gre sa
	jmp Ll1248
	lda ,x i Lp1442
	ldx ,b -126
	sta ,x 6
	lda i Lp1464
	sta ,x 7
	jpl i Lp1465
	jpl i Lp1452
	sta ,b -121
	ldx ,b -122
	lda ,x i Lp1456
	sha 1
	sta ,x i Lp1456
	lda ,x i Lp1456
	ldt i Lp1468
	skp dt lst sa
	jmp Ll1250
	copy st da
	sta ,x i Lp1456
Ll1250:
Ll1249:
	lda ,x i Lp1456
	sta ,x i Lp1457
Ll1248:
Ll1247:
Ll1246:
Ll1245:
Ll1238:
Ll1237:
	copy ad1 sx da
	sta ,b -122
	ldt i Lp1440
	skp dx eql st
	jmp Ll1235
Ll1236:
Ll1233:
Ll1234:
	jpl i Lp1470
Lp1439:	.word _5ENTR
Lp1440:	.word Lv137
Lp1442:	.word Lv138-1
Lp1444:	.word Lv142-1
Lp1445:	.word Lv141-1
Lp1446:	.word Lv148
Lp1448:	.word Lv150
Lp1450:	.word Lv149
Lp1451:	.word Lr123
Lp1452:	.word _5ERET
Lp1453:	.word Lr93
Lp1454:	.word Lr125
Lp1455:	.word Lv151
Lp1456:	.word Lv153-1
Lp1457:	.word Lv154-1
Lp1458:	.word Lt72
Lp1459:	.word Lr74
Lp1461:	.word Lv170
Lp1464:	.word _TRKASK
Lp1465:	.word Lr121
Lp1468:	.word Lv152
Lp1470:	.word _5LEAV
Lt72:
	.word 0x5356
	.word 0x2074
	.word 0x7275
	.word 0x6e6b
	.word 0x2064
	.word 0x6f77
	.word 0x6e20
	.word 0x7379
	.word 0x7320
Lr148:			# ASKWHO
Ll1253:
	copy ad1 sl dx
	jpl i Lp1471
	.word 4
	lda i Lp1472
	sax 0
	ldt Lp1473
	sbyt
	sax 1
	ldt Lp1473
	saa 0
	sbyt
	saa 2
	sta ,b -120
	copy sa dx
	ldt Lp1473
	saa 0
	sbyt
	aax 1
	ldt Lp1473
	saa 0
	sbyt
	lda ,b -120
	aaa 2
	sta ,b -120
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	jpl i Lp1474
	jpl i Lp1475
	sta ,b -119
	jpl i Lp1476
Lp1471:	.word _5ENTR
Lp1472:	.word _KTRKWHO
Lp1473:	.word Lv99
Lp1474:	.word Lr119
Lp1475:	.word _5ERET
Lp1476:	.word _5LEAV
Lr149:			# TELLMBRS
Ll1262:
	copy ad1 sl dx
	jpl i Lp1477
	.word 3
	saa 1
	sta ,b -122
	ldt i Lp1478
	skp dt gre sa
	jmp Ll1257
Ll1256:
	ldx ,b -122
	lda ,x i Lp1480
	jaz Ll1259
	lda ,x i Lp1482
	ldt i Lp1483
	skp da eql st
	jmp Ll1261
	jpl i Lp1485
	jpl i Lp1486
	sta ,b -121
	ldx ,b -122
	lda ,x i Lp1480
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1487
	jpl i Lp1486
	sta ,b -120
Ll1261:
Ll1260:
Ll1259:
Ll1258:
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt i Lp1478
	skp dx eql st
	jmp Ll1256
Ll1257:
Ll1254:
Ll1255:
	jpl i Lp1488
Lp1477:	.word _5ENTR
Lp1478:	.word Lv137
Lp1480:	.word Lv138-1
Lp1482:	.word Lv141-1
Lp1483:	.word Lv148
Lp1485:	.word Lr94
Lp1486:	.word _5ERET
Lp1487:	.word Lr119
Lp1488:	.word _5LEAV
Lr150:			# MARKPEERUP
Ll1281:
	copy ad1 sl dx
	jpl i Lp1489
	.word 3
	lda ,b -122
	ldt i Lp1490
	skp da eql st
	jmp Ll1264
	jpl i Lp1492
Ll1264:
Ll1263:
	jaf Ll1266
	jpl i Lp1492
Ll1266:
Ll1265:
	ldx ,b -126
	sta ,x 6
	jpl i Lp1494
	jpl i Lp1495
	sta ,b -121
	jaf Ll1268
	lda i Lp1497
	jaf Ll1270
	jpl i Lp1492
Ll1270:
Ll1269:
	saa 1
	sta ,b -120
	ldt i Lp1499
	skp dt gre sa
	jmp Ll1274
Ll1273:
	ldx ,b -120
	lda ,x i Lp1501
	jaf Ll1276
	lda ,b -121
	jaf Ll1278
	lda ,b -122
	sta ,x i Lp1501
	lda i Lp1504
	sta ,x i Lp1505
	copy sx da
	sta ,b -121
Ll1278:
Ll1277:
Ll1276:
Ll1275:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp1499
	skp dx eql st
	jmp Ll1273
Ll1274:
Ll1271:
Ll1272:
Ll1268:
Ll1267:
	lda ,b -121
	jaz Ll1280
	lda i Lp1507
	ldx ,b -121
	sta ,x i Lp1508
	stz ,x i Lp1509
	lda i Lp1510
	sta ,x i Lp1511
	sta ,x i Lp1512
	saa 17
	swap cld sa dd
	ldt Lp1513
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	jpl i Lp1514
	jpl i Lp1495
Ll1280:
Ll1279:
	jpl i Lp1492
Lp1489:	.word _5ENTR
Lp1490:	.word Lv178
Lp1492:	.word _5LEAV
Lp1494:	.word Lr120
Lp1495:	.word _5ERET
Lp1497:	.word Lv146
Lp1499:	.word Lv137
Lp1501:	.word Lv138-1
Lp1504:	.word Lv144
Lp1505:	.word Lv143-1
Lp1507:	.word Lv148
Lp1508:	.word Lv141-1
Lp1509:	.word Lv142-1
Lp1510:	.word Lv151
Lp1511:	.word Lv153-1
Lp1512:	.word Lv154-1
Lp1513:	.word Lt73
Lp1514:	.word Lr74
Lt73:
	.word 0x5356
	.word 0x2074
	.word 0x7275
	.word 0x6e6b
	.word 0x2075
	.word 0x7020
	.word 0x7379
	.word 0x7320
	.word 0x2020
Lr151:			# ADDPEER
Ll1308:
	copy ad1 sl dx
	jpl i Lp1515
	.word 5
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp1516
	jpl i Lp1517
	sta ,b -121
	jaf Ll1283
	saa 1
	sta ,b -120
	ldt i Lp1519
	skp dt gre sa
	jmp Ll1287
Ll1286:
	ldx ,b -120
	lda ,x i Lp1521
	jaf Ll1289
	lda ,b -121
	jaf Ll1291
	copy sx da
	sta ,b -121
Ll1291:
Ll1290:
Ll1289:
Ll1288:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp1519
	skp dx eql st
	jmp Ll1286
Ll1287:
Ll1284:
Ll1285:
Ll1283:
Ll1282:
	lda ,b -121
	jaf Ll1293
	saa 1
	sta ,b -120
	ldt i Lp1519
	skp dt gre sa
	jmp Ll1297
Ll1296:
	ldx ,b -120
	lda ,x i Lp1526
	ldt i Lp1527
	skp da eql st
	jmp Ll1299
	lda ,b -121
	jaf Ll1301
	copy sx da
	sta ,b -121
Ll1301:
Ll1300:
Ll1299:
Ll1298:
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt i Lp1519
	skp dx eql st
	jmp Ll1296
Ll1297:
Ll1294:
Ll1295:
Ll1293:
Ll1292:
	lda ,b -121
	jaf Ll1303
	saa 24
	swap cld sa dd
	ldt Lp1531
	ldx ,b -126
	stf ,x 6
	jpl i Lp1532
	jpl i Lp1517
	sta ,b -119
	ldd i Lp1533
	ldx ,b -126
	std ,x 6
	lda ,b -119
	sta ,x 8
	jpl i Lp1534
	jpl i Lp1517
	jpl i Lp1535
Ll1303:
Ll1302:
	ldx ,b -121
	lda ,x i Lp1521
	ldt ,b -122
	skp da ueq st
	jmp Ll1305
	stz ,x i Lp1537
Ll1305:
Ll1304:
	lda ,b -122
	sta ,x i Lp1521
	lda i Lp1538
	sta ,x i Lp1526
	lda ,x i Lp1539
	ldt i Lp1540
	skp da ueq st
	jmp Ll1307
	lda i Lp1542
	sta ,x i Lp1539
	stz ,x i Lp1543
	lda i Lp1544
	sta ,x i Lp1545
	sta ,x i Lp1546
Ll1307:
Ll1306:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	lda i Lp1547
	sta ,x 7
	jpl i Lp1548
	jpl i Lp1517
	sta ,b -118
	saa 10
	swap cld sa dd
	ldt Lp1549
	ldx ,b -126
	stf ,x 6
	jpl i Lp1532
	jpl i Lp1517
	sta ,b -119
	ldd i Lp1533
	ldx ,b -126
	std ,x 6
	lda ,b -119
	sta ,x 8
	jpl i Lp1534
	jpl i Lp1517
	jpl i Lp1535
Lp1515:	.word _5ENTR
Lp1516:	.word Lr120
Lp1517:	.word _5ERET
Lp1519:	.word Lv137
Lp1521:	.word Lv138-1
Lp1526:	.word Lv143-1
Lp1527:	.word Lv144
Lp1531:	.word Lt74
Lp1532:	.word Lr86
Lp1533:	.word Lv205
Lp1534:	.word Lr115
Lp1535:	.word _5LEAV
Lp1537:	.word Lv140-1
Lp1538:	.word Lv145
Lp1539:	.word Lv141-1
Lp1540:	.word Lv148
Lp1542:	.word Lv147
Lp1543:	.word Lv142-1
Lp1544:	.word Lv151
Lp1545:	.word Lv153-1
Lp1546:	.word Lv154-1
Lp1547:	.word _TRKASK
Lp1548:	.word Lr121
Lp1549:	.word Lt75
Lt74:
	.word 0x6e6f
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x666f
	.word 0x7220
	.word 0x616e
	.word 0x6f74
	.word 0x6865
	.word 0x7220
	.word 0x7472
	.word 0x756e
	.word 0x6b00
Lt75:
	.word 0x7472
	.word 0x756e
	.word 0x6b20
	.word 0x6164
	.word 0x6465
	.word 0x6400
Lr152:			# DROPPEER
Ll1311:
	copy ad1 sl dx
	jpl i Lp1550
	.word 3
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp1551
	jpl i Lp1552
	sta ,b -121
	jaf Ll1310
	saa 12
	swap cld sa dd
	ldt Lp1554
	ldx ,b -126
	stf ,x 6
	jpl i Lp1555
	jpl i Lp1552
	sta ,b -120
	ldd i Lp1556
	ldx ,b -126
	std ,x 6
	lda ,b -120
	sta ,x 8
	jpl i Lp1557
	jpl i Lp1552
	jpl i Lp1558
Ll1310:
Ll1309:
	ldx ,b -121
	stz ,x i Lp1559
	lda i Lp1560
	sta ,x i Lp1561
	stz ,x i Lp1562
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp1563
	jpl i Lp1552
	saa 12
	swap cld sa dd
	ldt Lp1564
	ldx ,b -126
	stf ,x 6
	jpl i Lp1555
	jpl i Lp1552
	sta ,b -120
	ldd i Lp1556
	ldx ,b -126
	std ,x 6
	lda ,b -120
	sta ,x 8
	jpl i Lp1557
	jpl i Lp1552
	jpl i Lp1558
Lp1550:	.word _5ENTR
Lp1551:	.word Lr120
Lp1552:	.word _5ERET
Lp1554:	.word Lt76
Lp1555:	.word Lr86
Lp1556:	.word Lv205
Lp1557:	.word Lr115
Lp1558:	.word _5LEAV
Lp1559:	.word Lv138-1
Lp1560:	.word Lv147
Lp1561:	.word Lv141-1
Lp1562:	.word Lv142-1
Lp1563:	.word Lr93
Lp1564:	.word Lt77
Lt76:
	.word 0x6e6f
	.word 0x2073
	.word 0x7563
	.word 0x6820
	.word 0x7472
	.word 0x756e
	.word 0x6b00
Lt77:
	.word 0x7472
	.word 0x756e
	.word 0x6b20
	.word 0x7265
	.word 0x6d6f
	.word 0x7665
	.word 0x6400
Lr153:			# REFUSE
Ll1320:
	copy ad1 sl dx
	jpl i Lp1565
	.word 8
	lda i Lp1566
	aaa 1
	sta i Lp1566
	lda i Lp1567
	sax 0
	ldt Lp1568
	sbyt
	lda ,b -121
	sax 1
	ldt Lp1568
	sbyt
	saa 2
	sta ,b -115
	saa 1
	sta ,b -116
	ldt ,b -121
	skp dt gre sa
	jmp Ll1315
Ll1314:
	lda ,b -122
	add ,b -116
	aaa -1
	copy sa dx
	ldt Lp1570
	lbyt
	ldx ,b -115
	ldt Lp1568
	sbyt
	copy ad1 sx da
	sta ,b -115
	ldx ,b -116
	copy ad1 sx da
	sta ,b -116
	ldt ,b -121
	skp dx eql st
	jmp Ll1314
Ll1315:
Ll1312:
Ll1313:
	ldx ,b -115
	ldt Lp1568
	saa 0
	sbyt
	aax 1
	lda ,b -117
	ldt Lp1568
	sbyt
	lda ,b -115
	aaa 2
	sta ,b -115
	saa 1
	sta ,b -116
	ldt ,b -117
	skp dt gre sa
	jmp Ll1319
Ll1318:
	ldx ,b -116
	aax -1
	ldt ,b -120
	lbyt
	ldx ,b -115
	ldt Lp1568
	sbyt
	copy ad1 sx da
	sta ,b -115
	ldx ,b -116
	copy ad1 sx da
	sta ,b -116
	ldt ,b -117
	skp dx eql st
	jmp Ll1318
Ll1319:
Ll1316:
Ll1317:
	ldd i Lp1572
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1573
	jpl i Lp1574
	jpl i Lp1575
Lp1565:	.word _5ENTR
Lp1566:	.word Lv116
Lp1567:	.word _KREJECT
Lp1568:	.word Lv99
Lp1570:	.word Lv97
Lp1572:	.word Lv205
Lp1573:	.word Lr115
Lp1574:	.word _5ERET
Lp1575:	.word _5LEAV
Lr154:			# REFUSENICK
Ll1329:
	copy ad1 sl dx
	jpl i Lp1576
	.word 6
	lda i Lp1577
	aaa 1
	sta i Lp1577
	lda i Lp1578
	sax 0
	ldt Lp1579
	sbyt
	lda ,b -121
	sax 1
	ldt Lp1579
	sbyt
	saa 2
	sta ,b -119
	saa 1
	sta ,b -120
	ldt ,b -121
	skp dt gre sa
	jmp Ll1324
Ll1323:
	lda ,b -122
	add ,b -120
	aaa -1
	copy sa dx
	ldt Lp1581
	lbyt
	ldx ,b -119
	ldt Lp1579
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -121
	skp dx eql st
	jmp Ll1323
Ll1324:
Ll1321:
Ll1322:
	ldx ,b -119
	ldt Lp1579
	saa 0
	sbyt
	aax 1
	ldt Lp1579
	saa 0
	sbyt
	lda ,b -119
	aaa 2
	sta ,b -119
	saa 8
	swap cld sa dd
	ldt Lp1582
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp1583
	jpl i Lp1590
	sta ,b -119
	sax 0
	ldt Lp1585
	lbyt
	ldx ,b -119
	ldt Lp1579
	sbyt
	copy ad1 sx da
	sta ,b -119
	saa 1
	sta ,b -120
	ldt ,b -121
	skp dt gre sa
	jmp Ll1328
Ll1327:
	lda ,b -122
	add ,b -120
	aaa -1
	copy sa dx
	ldt Lp1581
	lbyt
	ldx ,b -119
	ldt Lp1579
	sbyt
	copy ad1 sx da
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -121
	skp dx eql st
	jmp Ll1327
Ll1328:
Ll1325:
Ll1326:
	sax 0
	ldt Lp1585
	lbyt
	ldx ,b -119
	ldt Lp1579
	sbyt
	copy ad1 sx da
	sta ,b -119
	saa 8
	swap cld sa dd
	ldt Lp1587
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	sta ,x 9
	jpl i Lp1583
	jpl i Lp1590
	sta ,b -119
	saa 2
	add ,b -121
	aaa 2
	sta ,b -118
	lda ,b -119
	sub ,b -118
	sta ,b -118
	saa 2
	add ,b -121
	aaa 1
	sta ,b -117
	lda ,b -118
	ldx ,b -117
	ldt Lp1579
	sbyt
	ldd i Lp1588
	ldx ,b -126
	std ,x 6
	jmp Lk116
Lp1576:	.word _5ENTR
Lp1577:	.word Lv116
Lp1578:	.word _KREJECT
Lp1579:	.word Lv99
Lp1581:	.word Lv97
Lp1582:	.word Lt78
Lp1583:	.word Lr83
Lp1584:	.word _5ERET
Lp1585:	.word Lv225
Lp1587:	.word Lt79
Lp1588:	.word Lv205
Lk116:
	lda ,b -119
	sta ,x 8
	jpl i Lp1589
	jpl i Lp1584
	jpl i Lp1591
Lp1589:	.word Lr115
Lp1590:	.word _5ERET
Lp1591:	.word _5LEAV
Lt78:
	.word 0x6e69
	.word 0x636b
	.word 0x6e61
	.word 0x6d65
	.word 0x2000
Lt79:
	.word 0x2069
	.word 0x7320
	.word 0x7461
	.word 0x6b65
	.word 0x6e00
Lr155:			# HANDLEMESSAGE
Ll1548:
	copy ad1 sl dx
	jpl i Lp1592
	.word 19
	lda Lp1593
	swap cld sa dd
	ldt Lp1594
	ldx ,b -126
	stf ,x 6
	jpl i Lp1595
	jpl i Lp1596
	sta ,b -122
	saa 17
	swap cld sa dd
	ldt Lp1597
	ldx ,b -126
	stf ,x 6
	lda ,b -122
	sta ,x 9
	jpl i Lp1598
	jpl i Lp1596
	stz ,b -111
	stz ,b -110
	stz ,b -107
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp1599
	jpl i Lp1596
	skp lst sa
	jmp Ll1331
	lda Lp1593
	swap cld sa dd
	ldt Lp1594
	ldx ,b -126
	stf ,x 6
	jpl i Lp1601
	jpl i Lp1596
	sta ,b -111
	lda Lp1593
	swap cld sa dd
	ldt Lp1594
	ldx ,b -126
	stf ,x 6
	jpl i Lp1602
	jpl i Lp1596
	sta ,b -110
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp1599
	jpl i Lp1596
	sat 6
	skp da eql st
	jmp Ll1333
	lda Lp1593
	swap cld sa dd
	ldt Lp1594
	ldx ,b -126
	stf ,x 6
	jpl i Lp1604
	jpl i Lp1596
	sta ,b -107
Ll1333:
Ll1332:
Ll1331:
Ll1330:
	lda Lp1593
	swap cld sa dd
	ldt Lp1594
	ldx ,b -126
	stf ,x 6
	lda i Lp1605
	sta ,x 9
	lda ,b -122
	sta ,x 10
	jpl i Lp1606
	jpl i Lp1596
	sta i Lp1605
	jap Ll1335
	jpl i Lp1608
Ll1335:
Ll1334:
	lda Lp1593
	swap cld sa dd
	ldt Lp1594
	ldx ,b -126
	stf ,x 6
	jpl i Lp1609
	jpl i Lp1596
	sta ,b -121
	saa 2
	sta ,b -120
	lda ,b -121
	ldt i Lp1610
	skp dt lst sa
	jmp Ll1337
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1612
	stf ,x 7
	saa 20
	swap cld sa dd
	ldt Lp1613
	stf ,x 10
	jpl i Lp1614
	jpl i Lp1596
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1615
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1616
	stf ,x 10
	jpl i Lp1614
	jpl i Lp1596
	jpl i Lp1608
Ll1337:
Ll1336:
	lda ,b -120
	add ,b -121
	aaa 1
	ldt i Lp1605
	skp dt lst sa
	jmp Ll1339
	saa 1
	jmp Lk118
Lp1592:	.word _5ENTR
Lp1593:	.word 255
Lp1594:	.word Lv97
Lp1595:	.word _CMKIND
Lp1596:	.word _5ERET
Lp1597:	.word Lt80
Lp1598:	.word Lr74
Lp1599:	.word _TRHLEN
Lp1601:	.word _TRORIG
Lp1602:	.word _TRHOPS
Lp1604:	.word _TRID
Lp1605:	.word Lv200
Lp1606:	.word _TRSTRIP
Lp1608:	.word _5LEAV
Lp1609:	.word _CMNMLEN
Lp1610:	.word Lv50
Lp1612:	.word Lt81
Lp1613:	.word Lt82
Lp1614:	.word _5UTBY
Lp1615:	.word Lt83
Lp1616:	.word Lt84
Lk118:
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1618
	stf ,x 7
	saa 21
	swap cld sa dd
	ldt Lp1619
	stf ,x 10
	jpl i Lp1614
	jpl i Lp1596
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1622
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1623
	stf ,x 10
	jpl i Lp1614
	jpl i Lp1596
	jpl i Lp1608
Ll1339:
Ll1338:
	lda Lp1593
	swap cld sa dd
	ldt Lp1594
	ldx ,b -126
	stf ,x 6
	jpl i Lp1625
	jpl i Lp1596
	sta ,b -119
	lda Lp1593
	swap cld sa dd
	ldt Lp1594
	ldx ,b -126
	stf ,x 6
	jpl i Lp1626
	jpl i Lp1596
	sta ,b -118
	add ,b -119
	ldt i Lp1605
	skp dt lst sa
	jmp Ll1341
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1628
	stf ,x 7
	saa 21
	swap cld sa dd
	ldt Lp1629
	stf ,x 10
	jpl i Lp1614
	jpl i Lp1596
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1630
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1631
	stf ,x 10
	jpl i Lp1614
	jpl i Lp1596
	jpl i Lp1608
Ll1341:
Ll1340:
	lda ,b -122
	ldt i Lp1632
	skp da gre st
	jmp Ll1343
	lda i Lp1634
	jaf Ll1345
	jpl i Lp1608
Ll1345:
Ll1344:
	jmp Ll1342
Ll1343:
	ldt i Lp1637
	skp da gre st
	jmp Ll1347
	lda i Lp1639
	jaf Ll1349
	jpl i Lp1608
Ll1349:
Ll1348:
	jmp Ll1346
Ll1347:
	lda i Lp1639
	jaz Ll1351
	jpl i Lp1608
Ll1351:
Ll1350:
	lda i Lp1634
	jaz Ll1353
	jpl i Lp1608
Ll1353:
Ll1352:
Ll1346:
Ll1342:
	lda ,b -122
	ldt i Lp1644
	skp da eql st
	jmp Ll1355
	lda i Lp1639
	jaf Ll1357
	jpl i Lp1608
Ll1357:
Ll1356:
	stz i Lp1647
	saa 46
	swap cld sa dd
	ldt Lp1648
	ldx ,b -126
	stf ,x 6
	jpl i Lp1649
	jpl i Lp1596
	sta ,b -115
	ldd i Lp1650
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1651
	jpl i Lp1621
	jpl i Lp1608
Ll1355:
Ll1354:
	lda ,b -122
	ldt i Lp1652
	skp da eql st
	jmp Ll1359
	lda i Lp1639
	jmp Lk119
Lp1618:	.word Lt85
Lp1619:	.word Lt86
Lp1621:	.word _5ERET
Lp1622:	.word Lt87
Lp1623:	.word Lt88
Lp1625:	.word _CMTXLEN
Lp1626:	.word _CMTXAT
Lp1628:	.word Lt89
Lp1629:	.word Lt90
Lp1630:	.word Lt91
Lp1631:	.word Lt92
Lp1632:	.word _KTRKHEL
Lp1634:	.word Lv173
Lp1637:	.word Lv31
Lp1639:	.word Lv172
Lp1644:	.word Lv39
Lp1647:	.word Lv146
Lp1648:	.word Lt93
Lp1649:	.word Lr86
Lp1650:	.word Lv205
Lp1651:	.word Lr115
Lp1652:	.word Lv40
Lk119:
	jaf Ll1361
	jpl i Lp1655
Ll1361:
Ll1360:
	saa 1
	sta i Lp1647
	saa 43
	swap cld sa dd
	ldt Lp1656
	ldx ,b -126
	stf ,x 6
	jpl i Lp1649
	jpl i Lp1621
	sta ,b -115
	ldd i Lp1650
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1651
	jpl i Lp1621
	jpl i Lp1655
Ll1359:
Ll1358:
	lda ,b -122
	ldt i Lp1660
	skp da eql st
	jmp Ll1363
	lda i Lp1639
	jaf Ll1365
	jpl i Lp1655
Ll1365:
Ll1364:
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp1663
	jpl i Lp1621
	sta ,b -116
	jaf Ll1367
	saa 36
	swap cld sa dd
	ldt Lp1665
	ldx ,b -126
	stf ,x 6
	jpl i Lp1649
	jpl i Lp1621
	sta ,b -115
	ldd i Lp1650
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1651
	jpl i Lp1621
	jpl i Lp1655
Ll1367:
Ll1366:
	ldx ,b -116
	stz ,x i Lp1666
	saa 35
	swap cld sa dd
	ldt Lp1667
	ldx ,b -126
	stf ,x 6
	jpl i Lp1649
	jpl i Lp1621
	sta ,b -115
	ldd i Lp1650
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1651
	jpl i Lp1621
	jpl i Lp1655
Ll1363:
Ll1362:
	lda ,b -122
	ldt i Lp1668
	skp da eql st
	jmp Ll1369
	lda i Lp1639
	jaf Ll1371
	jpl i Lp1655
Ll1371:
Ll1370:
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp1671
	jpl i Lp1621
	sta ,b -116
	jaf Ll1373
	saa 26
	swap cld sa dd
	ldt Lp1673
	ldx ,b -126
	stf ,x 6
	jpl i Lp1649
	jpl i Lp1621
	sta ,b -115
	ldd i Lp1650
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1651
	jpl i Lp1621
	jpl i Lp1655
Ll1373:
Ll1372:
	lda ,b -116
	ldx ,b -126
	sta ,x 6
	jpl i Lp1674
	jpl i Lp1621
	jpl i Lp1655
Ll1369:
Ll1368:
	lda ,b -122
	ldt i Lp1675
	skp da eql st
	jmp i Lp1676
	lda i Lp1639
	jaf Ll1377
	jpl i Lp1655
Ll1377:
Ll1376:
	stz ,b -112
	saa 1
	sta ,b -114
	ldt ,b -119
	jmp Lk120
Lp1655:	.word _5LEAV
Lp1656:	.word Lt94
Lp1660:	.word Lv41
Lp1663:	.word Lr77
Lp1665:	.word Lt95
Lp1666:	.word Lv55-1
Lp1667:	.word Lt96
Lp1668:	.word Lv34
Lp1671:	.word Lr87
Lp1673:	.word Lt97
Lp1674:	.word Lr151
Lp1675:	.word Lv36
Lp1676:	.word Ll1375
Lk120:
	skp dt gre sa
	jmp Ll1381
Ll1380:
	lda ,b -112
	jaf Ll1383
	lda ,b -118
	add ,b -114
	aaa -1
	copy sa dx
	ldt Lp1680
	lbyt
	sax 0
	ldt Lp1681
	sta ,b -105
	lbyt
	copy sa dt
	lda ,b -105
	skp da eql st
	jmp Ll1385
	lda ,b -114
	sta ,b -112
Ll1385:
Ll1384:
Ll1383:
Ll1382:
	ldx ,b -114
	copy ad1 sx da
	sta ,b -114
	ldt ,b -119
	skp dx eql st
	jmp Ll1380
Ll1381:
Ll1378:
Ll1379:
	lda ,b -112
	jaf Ll1387
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp1671
	jpl i Lp1685
	sta ,b -116
	sat 1
	skp da lst st
	jmp Ll1389
	saa 34
	swap cld sa dd
	ldt Lp1687
	ldx ,b -126
	stf ,x 6
	jpl i Lp1688
	jpl i Lp1685
	sta ,b -115
	ldd i Lp1689
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1690
	jpl i Lp1685
	jpl i Lp1655
Ll1389:
Ll1388:
	lda ,b -116
	ldt i Lp1692
	skp dt lst sa
	jmp Ll1391
	saa 32
	swap cld sa dd
	ldt Lp1694
	ldx ,b -126
	stf ,x 6
	jpl i Lp1688
	jpl i Lp1685
	sta ,b -115
	ldd i Lp1689
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1690
	jpl i Lp1685
	jpl i Lp1655
Ll1391:
Ll1390:
	lda ,b -116
	sta i Lp1695
	saa 23
	swap cld sa dd
	ldt Lp1696
	ldx ,b -126
	stf ,x 6
	jpl i Lp1688
	jpl i Lp1685
	sta ,b -115
	ldd i Lp1689
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1690
	jpl i Lp1685
	jpl i Lp1655
Ll1387:
Ll1386:
	lda ,b -118
	add ,b -112
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sub ,b -112
	sta ,x 7
	jpl i Lp1671
	jpl i Lp1685
	sta ,b -116
	sat 1
	skp da lst st
	jmp Ll1393
	saa 34
	swap cld sa dd
	ldt Lp1698
	ldx ,b -126
	stf ,x 6
	jpl i Lp1688
	jpl i Lp1685
	sta ,b -115
	ldd i Lp1689
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1690
	jpl i Lp1685
	jpl i Lp1691
Ll1393:
Ll1392:
	lda ,b -116
	jmp Lk121
Lp1680:	.word Lv97
Lp1681:	.word Lv100
Lp1685:	.word _5ERET
Lp1687:	.word Lt98
Lp1688:	.word Lr86
Lp1689:	.word Lv205
Lp1690:	.word Lr115
Lp1691:	.word _5LEAV
Lp1692:	.word Lv76
Lp1694:	.word Lt99
Lp1695:	.word Lv75
Lp1696:	.word Lt100
Lp1698:	.word Lt101
Lk121:
	ldt i Lp1692
	skp dt lst sa
	jmp Ll1395
	saa 32
	swap cld sa dd
	ldt Lp1700
	ldx ,b -126
	stf ,x 6
	jpl i Lp1688
	jpl i Lp1685
	sta ,b -115
	ldd i Lp1689
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1690
	jpl i Lp1685
	jpl i Lp1691
Ll1395:
Ll1394:
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -112
	aaa -1
	sta ,x 7
	jpl i Lp1705
	jpl i Lp1685
	sta ,b -113
	jaf Ll1397
	saa 24
	swap cld sa dd
	ldt Lp1707
	ldx ,b -126
	stf ,x 6
	jpl i Lp1688
	jpl i Lp1685
	sta ,b -115
	ldd i Lp1689
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1690
	jpl i Lp1685
	jpl i Lp1691
Ll1397:
Ll1396:
	ldx ,b -113
	lda ,x i Lp1708
	skp lst sa
	jmp Ll1399
	saa 28
	swap cld sa dd
	ldt Lp1710
	ldx ,b -126
	stf ,x 6
	jpl i Lp1688
	jpl i Lp1685
	sta ,b -115
	ldd i Lp1689
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1690
	jpl i Lp1685
	jpl i Lp1691
Ll1399:
Ll1398:
	lda ,b -116
	ldx ,b -113
	sta ,x i Lp1711
	saa 20
	swap cld sa dd
	ldt Lp1712
	ldx ,b -126
	stf ,x 6
	jpl i Lp1688
	jpl i Lp1685
	sta ,b -115
	ldd i Lp1689
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1690
	jpl i Lp1685
	jpl i Lp1691
Ll1375:
Ll1374:
	lda ,b -122
	ldt i Lp1713
	skp da eql st
	jmp Ll1401
	lda i Lp1715
	jaf Ll1403
	jpl i Lp1691
Ll1403:
Ll1402:
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp1717
	jpl i Lp1685
	sta ,b -116
	jaf Ll1405
	saa 28
	swap cld sa dd
	ldt Lp1719
	ldx ,b -126
	stf ,x 6
	jpl i Lp1688
	jpl i Lp1685
	sta ,b -115
	ldd i Lp1689
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1690
	jpl i Lp1685
	jpl i Lp1691
Ll1405:
Ll1404:
	lda ,b -116
	ldx ,b -126
	sta ,x 6
	jpl i Lp1720
	jpl i Lp1702
	jpl i Lp1691
Ll1401:
Ll1400:
	lda ,b -122
	jmp Lk122
Lp1700:	.word Lt102
Lp1702:	.word _5ERET
Lp1705:	.word Lr100
Lp1707:	.word Lt103
Lp1708:	.word Lv74-1
Lp1710:	.word Lt104
Lp1711:	.word Lv77-1
Lp1712:	.word Lt105
Lp1713:	.word Lv35
Lp1715:	.word Lv172
Lp1717:	.word Lr87
Lp1719:	.word Lt106
Lp1720:	.word Lr152
Lk122:
	ldt i Lp1721
	skp da eql st
	jmp Ll1407
	lda i Lp1715
	jaf Ll1409
	jpl i Lp1724
Ll1409:
Ll1408:
	jpl i Lp1725
	jpl i Lp1702
	sta ,b -115
	ldd i Lp1727
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1728
	jpl i Lp1702
	jpl i Lp1724
Ll1407:
Ll1406:
	lda ,b -122
	ldt i Lp1729
	skp da eql st
	jmp Ll1411
	lda i Lp1715
	jaf Ll1413
	jpl i Lp1724
Ll1413:
Ll1412:
	jpl i Lp1732
	jpl i Lp1702
	sta ,b -115
	ldd i Lp1727
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1728
	jpl i Lp1702
	jpl i Lp1724
Ll1411:
Ll1410:
	lda ,b -122
	ldt i Lp1733
	skp da eql st
	jmp Ll1415
	lda i Lp1715
	jaf Ll1417
	jpl i Lp1724
Ll1417:
Ll1416:
	lda ,b -119
	sta ,b -108
	ldt i Lp1736
	skp dt lst sa
	jmp Ll1419
	copy st da
	sta ,b -108
Ll1419:
Ll1418:
	skp lst sa
	jmp Ll1421
	saa 1
	sta ,b -114
	ldt ,b -108
	skp dt gre sa
	jmp Ll1425
Ll1424:
	lda ,b -118
	add ,b -114
	aaa -1
	ldx ,b -114
	aax -1
	stx ,b -105
	copy sa dx
	ldt Lp1740
	lbyt
	ldx ,b -105
	ldt Lp1741
	sbyt
	ldx ,b -114
	copy ad1 sx da
	sta ,b -114
	ldt ,b -108
	skp dx eql st
	jmp Ll1424
Ll1425:
Ll1422:
Ll1423:
Ll1421:
Ll1420:
	lda ,b -108
	sta i Lp1742
	jpl i Lp1743
	jpl i Lp1702
	sta ,b -115
	ldd i Lp1727
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1728
	jpl i Lp1702
	jpl i Lp1724
Ll1415:
Ll1414:
	lda ,b -122
	ldt i Lp1744
	skp da eql st
	jmp Ll1427
	lda i Lp1746
	jaf Ll1429
	jpl i Lp1724
Ll1429:
Ll1428:
	lda i Lp1748
	sat 4
	skp da eql st
	jmp Ll1431
	saa 17
	swap cld sa dd
	ldt Lp1750
	ldx ,b -126
	stf ,x 6
	lda i Lp1751
	sta ,x 9
	jpl i Lp1752
	jpl i Lp1702
	jpl i Lp1724
Ll1431:
Ll1430:
	lda i Lp1753
	ldx ,b -126
	sta ,x 6
	jpl i Lp1754
	jpl i Lp1702
	lda ,b -119
	sat 1
	skp dt lst sa
	jmp Ll1433
	lda i Lp1753
	ldx ,b -126
	sta ,x 6
	jmp Lk123
Lp1721:	.word Lv38
Lp1724:	.word _5LEAV
Lp1725:	.word Lr90
Lp1727:	.word Lv205
Lp1728:	.word Lr115
Lp1729:	.word Lv42
Lp1732:	.word Lr91
Lp1733:	.word Lv37
Lp1736:	.word Lv50
Lp1740:	.word Lv97
Lp1741:	.word Lv133
Lp1742:	.word Lv134
Lp1743:	.word Lr89
Lp1744:	.word _KTRKHEL
Lp1746:	.word Lv173
Lp1748:	.word Lv113
Lp1750:	.word Lt107
Lp1751:	.word Lv199
Lp1752:	.word Lr74
Lp1753:	.word Lv174
Lp1754:	.word Lr150
Lk123:
	jpl i Lp1756
	jpl i Lp1757
	sta ,b -109
	skp lst sa
	jmp Ll1435
	lda ,b -119
	aaa -1
	sta ,b -108
	ldt i Lp1736
	skp dt lst sa
	jmp Ll1437
	copy st da
	sta ,b -108
Ll1437:
Ll1436:
	saa 1
	sta ,b -114
	ldt ,b -108
	skp dt gre sa
	jmp Ll1441
Ll1440:
	lda ,b -118
	add ,b -114
	sta ,b -105
	lda ,b -109
	sha 4
	add ,b -114
	sta ,b -104
	ldx ,b -105
	ldt Lp1740
	lbyt
	ldx ,b -104
	ldt Lp1761
	sbyt
	ldx ,b -114
	copy ad1 sx da
	sta ,b -114
	ldt ,b -108
	skp dx eql st
	jmp Ll1440
Ll1441:
Ll1438:
Ll1439:
	lda ,b -108
	ldx ,b -109
	sta ,x i Lp1762
Ll1435:
Ll1434:
Ll1433:
Ll1432:
	lda ,b -119
	skp lst sa
	jmp Ll1443
	ldx ,b -118
	ldt Lp1740
	lbyt
	ldt i Lp1764
	skp da eql st
	jmp Ll1445
	lda i Lp1753
	ldx ,b -126
	sta ,x 6
	lda i Lp1766
	sta ,x 7
	jpl i Lp1767
	jpl i Lp1757
	sta ,b -116
Ll1445:
Ll1444:
Ll1443:
Ll1442:
	lda i Lp1753
	ldx ,b -126
	sta ,x 6
	jpl i Lp1768
	jpl i Lp1757
	sta ,b -116
	jpl i Lp1724
Ll1427:
Ll1426:
	lda ,b -122
	ldt i Lp1770
	skp da eql st
	jmp Ll1447
	lda i Lp1746
	jaf Ll1449
	jpl i Lp1724
Ll1449:
Ll1448:
	lda i Lp1748
	sat 4
	skp da eql st
	jmp Ll1451
	jpl i Lp1724
Ll1451:
Ll1450:
	jpl i Lp1774
	jpl i Lp1757
	sta ,b -115
	lda i Lp1753
	ldx ,b -126
	sta ,x 6
	lda ,b -115
	sta ,x 7
	jpl i Lp1775
	jpl i Lp1757
	sta ,b -116
	jpl i Lp1724
Ll1447:
Ll1446:
	lda ,b -122
	ldt i Lp1776
	skp da eql st
	jmp Ll1453
	lda i Lp1746
	jaf Ll1455
	jpl i Lp1724
Ll1455:
Ll1454:
	lda i Lp1748
	sat 4
	skp da eql st
	jmp Ll1457
	jpl i Lp1724
Ll1457:
Ll1456:
	lda i Lp1753
	ldx ,b -126
	sta ,x 6
	jpl i Lp1754
	jpl i Lp1757
	lda i Lp1753
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -121
	sta ,x 8
	lda ,b -118
	sta ,x 9
	lda ,b -119
	sta ,x 10
	jpl i Lp1781
	jpl i Lp1757
	lda i Lp1753
	ldx ,b -126
	sta ,x 6
	lda i Lp1753
	jmp Lk124
Lp1756:	.word Lr120
Lp1757:	.word _5ERET
Lp1761:	.word Lv139-8
Lp1762:	.word Lv140-1
Lp1764:	.word _TRKASK
Lp1766:	.word _TRKANSW
Lp1767:	.word Lr121
Lp1768:	.word Lr148
Lp1770:	.word _KTRKWHO
Lp1774:	.word Lr94
Lp1775:	.word Lr119
Lp1776:	.word _KTRKSAI
Lp1781:	.word Lr122
Lk124:
	sta ,x 7
	stz ,x 8
	lda i Lp1782
	aaa -1
	sta ,x 9
	lda ,b -120
	sta ,x 10
	lda ,b -121
	sta ,x 11
	lda ,b -118
	sta ,x 12
	lda ,b -119
	sta ,x 13
	jpl i Lp1783
	jpl i Lp1757
	jpl i Lp1785
Ll1453:
Ll1452:
	lda ,b -122
	ldt i Lp1786
	skp da eql st
	jmp Ll1459
	lda i Lp1788
	jaf Ll1461
	jpl i Lp1785
Ll1461:
Ll1460:
	lda i Lp1790
	sat 4
	skp da eql st
	jmp Ll1463
	jpl i Lp1785
Ll1463:
Ll1462:
	lda i Lp1792
	ldx ,b -126
	sta ,x 6
	jpl i Lp1793
	jpl i Lp1757
	lda ,b -111
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -121
	sta ,x 8
	lda ,b -118
	sta ,x 9
	lda ,b -119
	sta ,x 10
	jpl i Lp1781
	jpl i Lp1757
	lda i Lp1792
	ldx ,b -126
	sta ,x 6
	lda ,b -111
	sta ,x 7
	stz ,x 8
	lda ,b -110
	aaa -1
	sta ,x 9
	lda ,b -120
	sta ,x 10
	lda ,b -121
	sta ,x 11
	lda ,b -118
	sta ,x 12
	lda ,b -119
	sta ,x 13
	jpl i Lp1783
	jpl i Lp1757
	jpl i Lp1785
Ll1459:
Ll1458:
	lda ,b -122
	ldt i Lp1795
	skp da eql st
	jmp Ll1465
	lda i Lp1788
	jaf Ll1467
	jpl i Lp1785
Ll1467:
Ll1466:
	lda i Lp1790
	sat 4
	skp da eql st
	jmp Ll1469
	jpl i Lp1785
Ll1469:
Ll1468:
	lda i Lp1792
	ldx ,b -126
	sta ,x 6
	jpl i Lp1793
	jpl i Lp1757
	lda ,b -111
	ldx ,b -126
	sta ,x 6
	lda ,b -107
	sta ,x 7
	jpl i Lp1799
	jpl i Lp1757
	jaf Ll1471
	lda i Lp1801
	aaa 1
	sta i Lp1801
	jpl i Lp1785
Ll1471:
Ll1470:
	lda ,b -111
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -121
	sta ,x 8
	lda ,b -118
	sta ,x 9
	lda ,b -119
	sta ,x 10
	jpl i Lp1781
	jpl i Lp1757
	lda i Lp1792
	ldx ,b -126
	sta ,x 6
	lda ,b -111
	sta ,x 7
	lda ,b -107
	sta ,x 8
	lda ,b -110
	aaa -1
	sta ,x 9
	lda ,b -120
	sta ,x 10
	lda ,b -121
	sta ,x 11
	lda ,b -118
	jmp Lk125
Lp1782:	.word _MAXHOPS
Lp1783:	.word Lr128
Lp1785:	.word _5LEAV
Lp1786:	.word _KTRKRLY
Lp1788:	.word Lv173
Lp1790:	.word Lv113
Lp1792:	.word Lv174
Lp1793:	.word Lr150
Lp1795:	.word _KTRKRLI
Lp1799:	.word Lr127
Lp1801:	.word Lv120
Lk125:
	sta ,x 12
	lda ,b -119
	sta ,x 13
	jpl i Lp1783
	jpl i Lp1803
	jpl i Lp1785
Ll1465:
Ll1464:
	lda ,b -122
	ldt i Lp1805
	skp da eql st
	jmp Ll1473
	lda i Lp1788
	jaf Ll1475
	jpl i Lp1785
Ll1475:
Ll1474:
	lda i Lp1790
	sat 4
	skp da eql st
	jmp Ll1477
	jpl i Lp1785
Ll1477:
Ll1476:
	lda i Lp1792
	ldx ,b -126
	sta ,x 6
	jpl i Lp1793
	jpl i Lp1803
	lda ,b -111
	ldx ,b -126
	sta ,x 6
	lda ,b -107
	sta ,x 7
	jpl i Lp1799
	jpl i Lp1803
	jaf Ll1479
	lda i Lp1801
	aaa 1
	sta i Lp1801
	jpl i Lp1785
Ll1479:
Ll1478:
	lda ,b -111
	ldx ,b -126
	sta ,x 6
	lda ,b -107
	sta ,x 7
	lda ,b -120
	sta ,x 8
	lda ,b -121
	sta ,x 9
	lda ,b -118
	sta ,x 10
	lda ,b -119
	sta ,x 11
	jpl i Lp1812
	jpl i Lp1803
	jpl i Lp1785
Ll1473:
Ll1472:
	lda ,b -122
	ldt i Lp1813
	skp da eql st
	jmp Ll1481
	lda i Lp1788
	jaf Ll1483
	jpl i Lp1785
Ll1483:
Ll1482:
	lda i Lp1790
	sat 4
	skp da eql st
	jmp Ll1485
	jpl i Lp1785
Ll1485:
Ll1484:
	lda i Lp1792
	ldx ,b -126
	sta ,x 6
	jpl i Lp1793
	jpl i Lp1803
	lda ,b -111
	ldx ,b -126
	sta ,x 6
	lda ,b -107
	sta ,x 7
	jpl i Lp1799
	jpl i Lp1803
	jaf Ll1487
	lda i Lp1801
	aaa 1
	sta i Lp1801
	jpl i Lp1785
Ll1487:
Ll1486:
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	lda ,b -118
	sta ,x 8
	lda ,b -119
	sta ,x 9
	jpl i Lp1818
	jpl i Lp1803
	jpl i Lp1785
Ll1481:
Ll1480:
	lda ,b -122
	ldt i Lp1819
	skp da eql st
	jmp Ll1489
	lda i Lp1788
	jaf Ll1491
	jpl i Lp1785
Ll1491:
Ll1490:
	lda i Lp1790
	sat 4
	skp da eql st
	jmp Ll1493
	jpl i Lp1785
Ll1493:
Ll1492:
	lda i Lp1792
	ldx ,b -126
	sta ,x 6
	jpl i Lp1793
	jpl i Lp1803
	lda i Lp1792
	ldx ,b -126
	sta ,x 6
	jpl i Lp1823
	jpl i Lp1803
	lda i Lp1792
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	lda ,b -119
	sta ,x 8
	jmp Lk126
Lp1803:	.word _5ERET
Lp1805:	.word _KTRKDIR
Lp1812:	.word Lr145
Lp1813:	.word _KTRKDBA
Lp1818:	.word Lr146
Lp1819:	.word _KTRKMBR
Lp1823:	.word Lr123
Lk126:
	jpl i Lp1824
	jpl i Lp1803
	lda i Lp1826
	ldx ,b -126
	sta ,x 6
	jpl i Lp1827
	jpl i Lp1803
	jpl i Lp1828
Ll1489:
Ll1488:
	lda ,b -122
	ldt i Lp1829
	skp da eql st
	jmp Ll1495
	jpl i Lp1831
	jpl i Lp1803
	sta ,b -115
	ldd i Lp1832
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1833
	jpl i Lp1803
	jpl i Lp1828
Ll1495:
Ll1494:
	lda ,b -122
	ldt i Lp1834
	skp da eql st
	jmp Ll1497
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1836
	stf ,x 7
	saa 18
	swap cld sa dd
	ldt Lp1837
	stf ,x 10
	jpl i Lp1838
	jpl i Lp1803
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1839
	jpl i Lp1803
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1840
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp1841
	stf ,x 10
	jpl i Lp1838
	jpl i Lp1803
	saa 1
	sta i Lp1842
	jpl i Lp1828
Ll1497:
Ll1496:
	ldd i Lp1832
	ldx ,b -126
	std ,x 6
	jpl i Lp1843
	jpl i Lp1803
	sta ,b -117
	lda ,b -122
	ldt i Lp1844
	skp da eql st
	jmp i Lp1845
	lda ,b -121
	jaf Ll1501
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	saa 21
	swap cld sa dd
	ldt Lp1847
	stf ,x 8
	lda i Lp1848
	sta ,x 11
	jpl i Lp1849
	jpl i Lp1803
	jpl i Lp1828
Ll1501:
Ll1500:
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1850
	jpl i Lp1803
	sta ,b -116
	jaz Ll1503
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1852
	jpl i Lp1803
	jpl i Lp1828
Ll1503:
Ll1502:
	lda ,b -117
	jaz Ll1505
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	saa 13
	swap cld sa dd
	ldt Lp1854
	stf ,x 8
	lda i Lp1855
	sta ,x 11
	jmp Lk127
Lp1824:	.word Lr95
Lp1826:	.word Lv174
Lp1827:	.word Lr125
Lp1828:	.word _5LEAV
Lp1829:	.word Lv31
Lp1831:	.word Lr85
Lp1832:	.word Lv205
Lp1833:	.word Lr115
Lp1834:	.word Lv33
Lp1836:	.word Lt108
Lp1837:	.word Lt109
Lp1838:	.word _5UTBY
Lp1839:	.word Lr84
Lp1840:	.word Lt110
Lp1841:	.word Lt111
Lp1842:	.word Lv44
Lp1843:	.word Lr76
Lp1844:	.word _KJOIN
Lp1845:	.word Ll1499
Lp1847:	.word Lv223
Lp1848:	.word Lv224
Lp1849:	.word Lr153
Lp1850:	.word Lr77
Lp1852:	.word Lr154
Lp1854:	.word Lv226
Lp1855:	.word Lv227
Lk127:
	jpl i Lp1849
	jpl i Lp1857
	jpl i Lp1828
Ll1505:
Ll1504:
	jpl i Lp1859
	jpl i Lp1857
	sta ,b -117
	jaf Ll1507
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	saa 15
	swap cld sa dd
	ldt Lp1861
	stf ,x 8
	lda i Lp1862
	sta ,x 11
	jpl i Lp1849
	jpl i Lp1857
	jpl i Lp1828
Ll1507:
Ll1506:
	saa 1
	ldx ,b -117
	sta ,x i Lp1863
	copy sx da
	sha 1
	sta ,b -105
	ldd i Lp1832
	ldx ,b -105
	std ,x i Lp1864
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -121
	sta ,x 8
	jpl i Lp1865
	jpl i Lp1857
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	lda ,b -119
	sta ,x 7
	jpl i Lp1866
	jpl i Lp1857
	sta ,b -106
	jan Ll1509
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	lda ,b -106
	sub ,b -118
	sta ,x 8
	jpl i Lp1868
	jpl i Lp1857
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -106
	aaa 1
	sta ,x 7
	lda ,b -118
	add ,b -119
	sub ,b -106
	aaa -1
	sta ,x 8
	jpl i Lp1869
	jpl i Lp1857
	jmp Ll1508
Ll1509:
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	lda ,b -119
	sta ,x 8
	jpl i Lp1868
	jpl i Lp1857
	ldx ,b -117
	stz ,x i Lp1871
Ll1508:
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1872
	jpl i Lp1857
	sta ,b -115
	ldd i Lp1832
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1833
	jpl i Lp1857
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	jpl i Lp1874
	jpl i Lp1857
	sta ,b -113
	ldx ,b -126
	sta ,x 6
	ldd i Lp1832
	std ,x 7
	jpl i Lp1876
	jpl i Lp1857
	lda i Lp1877
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -121
	sta ,x 8
	stz ,x 9
	stz ,x 10
	jpl i Lp1878
	jpl i Lp1857
	sta ,b -115
	jmp Lk128
Lp1857:	.word _5ERET
Lp1859:	.word Lr78
Lp1861:	.word Lv228
Lp1862:	.word Lv229
Lp1863:	.word Lv55-1
Lp1864:	.word Lv49-2
Lp1865:	.word Lr110
Lp1866:	.word Lr113
Lp1868:	.word Lr111
Lp1869:	.word Lr112
Lp1871:	.word Lv63-1
Lp1872:	.word Lr88
Lp1874:	.word Lr97
Lp1875:	.word Lv205
Lp1876:	.word Lr116
Lp1877:	.word _KJOINED
Lp1878:	.word Lr79
Lk128:
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	lda ,b -117
	sta ,x 8
	jpl i Lp1879
	jpl i Lp1857
	jpl i Lp1881
	jpl i Lp1857
	jpl i Lp1882
Ll1499:
Ll1498:
	lda ,b -122
	ldt i Lp1883
	skp da eql st
	jmp Ll1511
	jpl i Lp1885
	jpl i Lp1857
	sta ,b -115
	ldd i Lp1875
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1886
	jpl i Lp1857
	jpl i Lp1882
Ll1511:
Ll1510:
	lda ,b -122
	ldt i Lp1887
	skp da eql st
	jmp Ll1513
	jpl i Lp1889
	jpl i Lp1857
	sta ,b -115
	ldd i Lp1875
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1886
	jpl i Lp1857
	jpl i Lp1882
Ll1513:
Ll1512:
	lda ,b -122
	ldt i Lp1890
	skp da eql st
	jmp Ll1515
	lda ,b -117
	jaf Ll1517
	jpl i Lp1893
	jpl i Lp1857
	sta ,b -115
	ldd i Lp1875
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1886
	jpl i Lp1857
	jpl i Lp1882
Ll1517:
Ll1516:
Ll1515:
Ll1514:
	lda ,b -117
	jaf Ll1519
	jpl i Lp1882
Ll1519:
Ll1518:
	lda ,b -122
	ldt i Lp1895
	skp da eql st
	jmp Ll1521
	lda i Lp1897
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	lda ,b -118
	sta ,x 8
	lda ,b -119
	sta ,x 9
	jpl i Lp1898
	jpl i Lp1857
	sta ,b -115
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	stz ,x 8
	jpl i Lp1879
	jpl i Lp1857
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	lda ,b -119
	sta ,x 8
	jpl i Lp1899
	jpl i Lp1857
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	jpl i Lp1900
	jpl i Lp1857
	sta ,b -113
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	lda ,b -118
	sta ,x 8
	lda ,b -119
	sta ,x 9
	jpl i Lp1901
	jpl i Lp1857
	jpl i Lp1882
Ll1521:
Ll1520:
	lda ,b -122
	ldt i Lp1902
	skp da eql st
	jmp Ll1523
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	lda ,b -119
	sta ,x 8
	jpl i Lp1904
	jpl i Lp1880
	jpl i Lp1882
Ll1523:
Ll1522:
	lda ,b -122
	ldt i Lp1905
	jmp Lk129
Lp1879:	.word Lr117
Lp1880:	.word _5ERET
Lp1881:	.word Lr149
Lp1882:	.word _5LEAV
Lp1883:	.word _KROOMS
Lp1885:	.word Lr107
Lp1886:	.word Lr115
Lp1887:	.word _KMAP
Lp1889:	.word Lr92
Lp1890:	.word _KWHO
Lp1893:	.word Lr108
Lp1895:	.word _KSAY
Lp1897:	.word _KSAID
Lp1898:	.word Lr109
Lp1899:	.word Lr126
Lp1900:	.word Lr98
Lp1901:	.word Lr103
Lp1902:	.word _KDIRECT
Lp1904:	.word Lr144
Lp1905:	.word _KRENAME
Lk129:
	skp da eql st
	jmp Ll1525
	lda ,b -121
	jaf Ll1527
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	saa 21
	swap cld sa dd
	ldt Lp1908
	stf ,x 8
	lda i Lp1909
	sta ,x 11
	jpl i Lp1910
	jpl i Lp1880
	jpl i Lp1882
Ll1527:
Ll1526:
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -121
	sta ,x 8
	jpl i Lp1913
	jpl i Lp1880
	sat 1
	skp da eql st
	jmp Ll1529
	jpl i Lp1882
Ll1529:
Ll1528:
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1915
	jpl i Lp1880
	sta ,b -116
	jaz Ll1531
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	jpl i Lp1917
	jpl i Lp1880
	jpl i Lp1882
Ll1531:
Ll1530:
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -121
	sta ,x 8
	jpl i Lp1918
	jpl i Lp1880
	sta ,b -115
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	lda ,b -120
	sta ,x 7
	lda ,b -121
	sta ,x 8
	jpl i Lp1919
	jpl i Lp1880
	lda ,b -115
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	stz ,x 8
	jpl i Lp1879
	jpl i Lp1880
	jpl i Lp1881
	jpl i Lp1880
	jpl i Lp1882
Ll1525:
Ll1524:
	lda ,b -122
	ldt i Lp1890
	skp da eql st
	jmp Ll1533
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	jpl i Lp1923
	jpl i Lp1880
	sta ,b -115
	ldd i Lp1924
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1886
	jpl i Lp1880
	jpl i Lp1882
Ll1533:
Ll1532:
	lda ,b -122
	ldt i Lp1926
	skp da eql st
	jmp Ll1535
	lda ,b -119
	jaf Ll1537
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	jpl i Lp1929
	jpl i Lp1880
	sta ,b -115
	ldd i Lp1924
	ldx ,b -126
	std ,x 6
	lda ,b -115
	sta ,x 8
	jpl i Lp1886
	jpl i Lp1933
	jpl i Lp1912
Ll1537:
Ll1536:
	lda ,b -119
	ldt i Lp1930
	skp dt lst sa
	jmp Ll1539
	copy st da
	sta ,b -119
	jmp Lk130
Lp1908:	.word Lv223
Lp1909:	.word Lv224
Lp1910:	.word Lr153
Lp1911:	.word _5ERET
Lp1912:	.word _5LEAV
Lp1913:	.word Lr75
Lp1915:	.word Lr77
Lp1917:	.word Lr154
Lp1918:	.word Lr114
Lp1919:	.word Lr110
Lp1923:	.word Lr105
Lp1924:	.word Lv205
Lp1926:	.word _KTOPIC
Lp1929:	.word Lr106
Lp1930:	.word Lv70
Lk130:
Ll1539:
Ll1538:
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	jpl i Lp1932
	jpl i Lp1911
	sta ,b -116
	jaf Ll1541
	lda ,b -120
	ldx ,b -126
	sta ,x 6
	lda ,b -121
	sta ,x 7
	saa 25
	swap cld sa dd
	ldt Lp1935
	stf ,x 8
	lda i Lp1936
	sta ,x 11
	jpl i Lp1910
	jpl i Lp1911
	jpl i Lp1912
Ll1541:
Ll1540:
	saa 1
	sta ,b -114
	ldt ,b -119
	skp dt gre sa
	jmp Ll1545
Ll1544:
	lda ,b -118
	add ,b -114
	aaa -1
	sta ,b -105
	lda ,b -116
	sha 6
	add ,b -114
	sta ,b -104
	ldx ,b -105
	ldt Lp1940
	lbyt
	ldx ,b -104
	ldt Lp1941
	sbyt
	ldx ,b -114
	copy ad1 sx da
	sta ,b -114
	ldt ,b -119
	skp dx eql st
	jmp Ll1544
Ll1545:
Ll1542:
Ll1543:
	lda ,b -119
	ldx ,b -116
	sta ,x i Lp1942
	lda ,b -117
	ldx ,b -126
	sta ,x 6
	jpl i Lp1929
	jpl i Lp1911
	sta ,b -115
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	stz ,x 8
	jpl i Lp1944
	jpl i Lp1911
	jpl i Lp1912
Ll1535:
Ll1534:
	lda ,b -122
	ldt i Lp1945
	skp da eql st
	jmp Ll1547
	lda i Lp1947
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	stz ,x 8
	stz ,x 9
	jpl i Lp1948
	jpl i Lp1911
	sta ,b -115
	ldx ,b -117
	stz ,x i Lp1949
	ldx ,b -126
	sta ,x 6
	lda ,b -117
	sta ,x 7
	lda ,b -117
	sta ,x 8
	jpl i Lp1944
	jpl i Lp1911
	jpl i Lp1950
	jpl i Lp1911
	ldx ,b -126
	stz ,x 6
	lda i Lp1951
	sta ,x 7
	saa 1
	sta ,x 8
	stz ,x 9
	jpl i Lp1952
	jpl i Lp1911
	sta i Lp1953
	jpl i Lp1912
Ll1547:
Ll1546:
	jpl i Lp1912
Lp1932:	.word Lr98
Lp1933:	.word _5ERET
Lp1935:	.word Lv230
Lp1936:	.word Lv231
Lp1940:	.word Lv97
Lp1941:	.word Lv71-32
Lp1942:	.word Lv72-1
Lp1944:	.word Lr117
Lp1945:	.word _KLEAVE
Lp1947:	.word _KLEFT
Lp1948:	.word Lr109
Lp1949:	.word Lv55-1
Lp1950:	.word Lr149
Lp1951:	.word Lv112
Lp1952:	.word _XMPINFC
Lp1953:	.word Lv204
Lt80:
	.word 0x5356
	.word 0x2072
	.word 0x6177
	.word 0x206b
	.word 0x696e
	.word 0x6420
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt81:
	.word 0x414c
	.word 0x3231
Lt82:
	.word 0x5356
	.word 0x3a20
	.word 0x4452
	.word 0x4f50
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x746f
	.word 0x6f20
	.word 0x6269
	.word 0x6700
Lt83:
	.word 0x414c
	.word 0x3100
Lt84:
	.word 0x2400
Lt85:
	.word 0x414c
	.word 0x3232
Lt86:
	.word 0x5356
	.word 0x3a20
	.word 0x4452
	.word 0x4f50
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x7061
	.word 0x7374
	.word 0x2065
	.word 0x6e64
Lt87:
	.word 0x414c
	.word 0x3100
Lt88:
	.word 0x2400
Lt89:
	.word 0x414c
	.word 0x3232
Lt90:
	.word 0x5356
	.word 0x3a20
	.word 0x4452
	.word 0x4f50
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x7061
	.word 0x7374
	.word 0x2065
	.word 0x6e64
Lt91:
	.word 0x414c
	.word 0x3100
Lt92:
	.word 0x2400
Lt93:
	.word 0x7472
	.word 0x756e
	.word 0x6b73
	.word 0x206c
	.word 0x6f63
	.word 0x6b65
	.word 0x6420
	.word 0x2d20
	.word 0x6e6f
	.word 0x206e
	.word 0x6577
	.word 0x206d
	.word 0x6163
	.word 0x6869
	.word 0x6e65
	.word 0x7320
	.word 0x7769
	.word 0x6c6c
	.word 0x2062
	.word 0x6520
	.word 0x6c65
	.word 0x6172
	.word 0x6e65
	.word 0x6400
Lt94:
	.word 0x7472
	.word 0x756e
	.word 0x6b73
	.word 0x2075
	.word 0x6e6c
	.word 0x6f63
	.word 0x6b65
	.word 0x6420
	.word 0x2d20
	.word 0x616e
	.word 0x7920
	.word 0x6d61
	.word 0x6368
	.word 0x696e
	.word 0x6520
	.word 0x6d61
	.word 0x7920
	.word 0x6265
	.word 0x206c
	.word 0x6561
	.word 0x726e
	.word 0x6564
Lt95:
	.word 0x6e6f
	.word 0x206d
	.word 0x656d
	.word 0x6265
	.word 0x7220
	.word 0x6f66
	.word 0x2074
	.word 0x6861
	.word 0x7420
	.word 0x6e61
	.word 0x6d65
	.word 0x2069
	.word 0x7320
	.word 0x7365
	.word 0x6174
	.word 0x6564
	.word 0x2068
	.word 0x6572
	.word 0x6500
Lt96:
	.word 0x7365
	.word 0x6174
	.word 0x2066
	.word 0x7265
	.word 0x6564
	.word 0x202d
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x616e
	.word 0x6420
	.word 0x7065
	.word 0x6572
	.word 0x7320
	.word 0x4e4f
	.word 0x5420
	.word 0x746f
	.word 0x6c64
Lt97:
	.word 0x5452
	.word 0x554e
	.word 0x4b20
	.word 0x6e65
	.word 0x6564
	.word 0x7320
	.word 0x6120
	.word 0x7379
	.word 0x7374
	.word 0x656d
	.word 0x206e
	.word 0x756d
	.word 0x6265
	.word 0x7200
Lt98:
	.word 0x494e
	.word 0x4954
	.word 0x4941
	.word 0x4c49
	.word 0x5a45
	.word 0x206e
	.word 0x6565
	.word 0x6473
	.word 0x2061
	.word 0x2063
	.word 0x6f75
	.word 0x6e74
	.word 0x2061
	.word 0x626f
	.word 0x7665
	.word 0x207a
	.word 0x6572
	.word 0x6f00
Lt99:
	.word 0x7468
	.word 0x6174
	.word 0x2069
	.word 0x7320
	.word 0x6d6f
	.word 0x7265
	.word 0x2074
	.word 0x6861
	.word 0x6e20
	.word 0x6120
	.word 0x726f
	.word 0x6f6d
	.word 0x2063
	.word 0x616e
	.word 0x206b
	.word 0x6565
	.word 0x7000
Lt100:
	.word 0x6465
	.word 0x6661
	.word 0x756c
	.word 0x7420
	.word 0x6869
	.word 0x7374
	.word 0x6f72
	.word 0x7920
	.word 0x7369
	.word 0x7a65
	.word 0x2073
	.word 0x6574
Lt101:
	.word 0x494e
	.word 0x4954
	.word 0x4941
	.word 0x4c49
	.word 0x5a45
	.word 0x206e
	.word 0x6565
	.word 0x6473
	.word 0x2061
	.word 0x2063
	.word 0x6f75
	.word 0x6e74
	.word 0x2061
	.word 0x626f
	.word 0x7665
	.word 0x207a
	.word 0x6572
	.word 0x6f00
Lt102:
	.word 0x7468
	.word 0x6174
	.word 0x2069
	.word 0x7320
	.word 0x6d6f
	.word 0x7265
	.word 0x2074
	.word 0x6861
	.word 0x6e20
	.word 0x6120
	.word 0x726f
	.word 0x6f6d
	.word 0x2063
	.word 0x616e
	.word 0x206b
	.word 0x6565
	.word 0x7000
Lt103:
	.word 0x6e6f
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x6c65
	.word 0x6674
	.word 0x2069
	.word 0x6e20
	.word 0x7468
	.word 0x6520
	.word 0x7461
	.word 0x626c
	.word 0x6500
Lt104:
	.word 0x7468
	.word 0x6174
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x616c
	.word 0x7265
	.word 0x6164
	.word 0x7920
	.word 0x6861
	.word 0x7320
	.word 0x6869
	.word 0x7374
	.word 0x6f72
	.word 0x7900
Lt105:
	.word 0x726f
	.word 0x6f6d
	.word 0x2068
	.word 0x6973
	.word 0x746f
	.word 0x7279
	.word 0x2073
	.word 0x697a
	.word 0x6520
	.word 0x7365
	.word 0x7400
Lt106:
	.word 0x554e
	.word 0x5452
	.word 0x554e
	.word 0x4b20
	.word 0x6e65
	.word 0x6564
	.word 0x7320
	.word 0x6120
	.word 0x7379
	.word 0x7374
	.word 0x656d
	.word 0x206e
	.word 0x756d
	.word 0x6265
	.word 0x7200
Lt107:
	.word 0x5356
	.word 0x2074
	.word 0x7275
	.word 0x6e6b
	.word 0x2062
	.word 0x6f75
	.word 0x6e63
	.word 0x6520
	.word 0x2020
Lt108:
	.word 0x414c
	.word 0x3139
Lt109:
	.word 0x4348
	.word 0x4154
	.word 0x5356
	.word 0x3a20
	.word 0x7374
	.word 0x6f70
	.word 0x7065
	.word 0x6420
	.word 0x6279
	.word 0x2000
Lt110:
	.word 0x414c
	.word 0x3100
Lt111:
	.word 0x2400
	.space 8
	.globl _CHATSER
	.stabs "_CHATSER",0x2a,0,0,0
_CHATSER:
	sax 0
	jpl i Lp1954
	.word 9
	.word Lv95
	.word 1001
	.word 0
	.word 0
	saa 1
	sta ,b -121
	ldt i Lp1955
	skp dt gre sa
	jmp Ll1552
Ll1551:
	ldx ,b -121
	stz ,x i Lp1957
	stz ,x i Lp1958
	lda i Lp1959
	sta ,x i Lp1960
	copy ad1 sx da
	sta ,b -121
	ldt i Lp1955
	skp dx eql st
	jmp Ll1551
Ll1552:
Ll1549:
Ll1550:
	saa 1
	sta ,b -121
	ldt i Lp1961
	skp dt gre sa
	jmp Ll1556
Ll1555:
	ldx ,b -121
	stz ,x i Lp1963
	stz ,x i Lp1964
	copy ad1 sx da
	sta ,b -121
	ldt i Lp1961
	skp dx eql st
	jmp Ll1555
Ll1556:
Ll1553:
Ll1554:
	lda i Lp1965
	jaz Ll1558
	lda Lp1967
	sta i Lp1968
	jmp Ll1557
Ll1558:
	stz i Lp1968
Ll1557:
	lda Lp1970
	sta i Lp1971
	lda i Lp1972
	skp da eql
	jmp i Lp1973
	saa 1
	sta ,b -121
	ldt i Lp1974
	skp dt gre sa
	jmp Ll1564
Ll1563:
	ldx ,b -121
	stz ,x i Lp1976
	stz ,x i Lp1977
	copy ad1 sx da
	sta ,b -121
	ldt i Lp1974
	skp dx eql st
	jmp Ll1563
Ll1564:
Ll1561:
Ll1562:
	ldx ,b -126
	stz ,x 6
	saa 4
	swap cld sa dd
	ldt Lp1978
	stf ,x 7
	lda i Lp1979
	sta ,x 10
	lda i Lp1974
	sta ,x 11
	jpl i Lp1980
	jpl i Lp1981
	sta ,b -119
	ldx ,b -126
	lda ,x 12
	sta i Lp1982
	lda ,b -119
	sta i Lp1983
	jaz Ll1566
	saa 1
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1985
	stf ,x 7
	saa 28
	swap cld sa dd
	ldt Lp1986
	stf ,x 10
	jpl i Lp1987
	jpl i Lp1981
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp1988
	stf ,x 7
	saa 10
	swap cld sa dd
	ldt Lp1989
	stf ,x 10
	jpl i Lp1987
	jpl i Lp1981
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp1990
	stf ,x 7
	lda i Lp1983
	.word 0154760
	std ,x 10
	jpl i Lp1991
	jpl i Lp1981
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp1992
	stf ,x 7
	saa 0
	jmp Lk132
Lp1954:	.word _5INIT
Lp1955:	.word Lv73
Lp1957:	.word Lv79-1
Lp1958:	.word Lv74-1
Lp1959:	.word Lv75
Lp1960:	.word Lv77-1
Lp1961:	.word Lv67
Lp1963:	.word Lv69-1
Lp1964:	.word Lv72-1
Lp1965:	.word Lv193
Lp1967:	.word 16384
Lp1968:	.word Lv45
Lp1970:	.word 512
Lp1971:	.word Lv46
Lp1972:	.word Lv171
Lp1973:	.word Ll1560
Lp1974:	.word Lv47
Lp1976:	.word Lv55-1
Lp1977:	.word Lv56-1
Lp1978:	.word Lt112
Lp1979:	.word Lv207
Lp1980:	.word _XMPOPCN
Lp1981:	.word _5ERET
Lp1982:	.word Lv112
Lp1983:	.word Lv204
Lp1985:	.word Lt113
Lp1986:	.word Lt114
Lp1987:	.word _5UTBY
Lp1988:	.word Lt115
Lp1989:	.word Lt116
Lp1990:	.word Lt117
Lp1991:	.word _5UTI4
Lp1992:	.word Lt118
Lk132:
	swap cld sa dd
	ldt Lp1993
	stf ,x 10
	jpl i Lp1987
	jpl i Lp1981
	jpl i Lp1996
Ll1566:
Ll1565:
	ldx ,b -126
	stz ,x 6
	lda i Lp1997
	aaa -1
	swap cld sa dd
	ldt Lp1998
	stf ,b -118
	ldf ,b -118
	stf ,x 7
	jpl i Lp1999
	jpl i Lp1981
	sta ,b -119
	ldx ,b -126
	lda ,x 10
	sta i Lp2000
	lda ,b -119
	sta i Lp1983
	jaz Ll1568
	saa 1
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2002
	stf ,x 7
	saa 27
	swap cld sa dd
	ldt Lp2003
	stf ,x 10
	jpl i Lp1987
	jpl i Lp1981
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2004
	stf ,x 7
	lda i Lp1983
	.word 0154760
	std ,x 10
	jpl i Lp1991
	jpl i Lp1981
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp2006
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp2007
	stf ,x 10
	jpl i Lp1987
	jpl i Lp1981
Ll1568:
Ll1567:
	ldx ,b -126
	stz ,x 6
	lda i Lp2008
	aaa -1
	swap cld sa dd
	ldt Lp2009
	stf ,b -118
	ldf ,b -118
	stf ,x 7
	jpl i Lp1999
	jpl i Lp1981
	sta ,b -119
	ldx ,b -126
	lda ,x 10
	sta i Lp2010
	lda ,b -119
	sta i Lp1983
	jaz Ll1570
	saa 1
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2012
	stf ,x 7
	saa 25
	swap cld sa dd
	ldt Lp2013
	stf ,x 10
	jpl i Lp1987
	jpl i Lp1981
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2014
	stf ,x 7
	lda i Lp1983
	.word 0154760
	std ,x 10
	jpl i Lp1991
	jpl i Lp1981
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp2015
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp2016
	stf ,x 10
	jpl i Lp1987
	jpl i Lp1981
Ll1570:
Ll1569:
	ldx ,b -126
	stz ,x 6
	lda i Lp2017
	sta ,x 7
	jpl i Lp2018
	jpl i Lp1995
	sta ,b -119
	jmp Lk133
Lp1993:	.word Lt119
Lp1995:	.word _5ERET
Lp1996:	.word _5QUIT
Lp1997:	.word Lv128
Lp1998:	.word Lv127
Lp1999:	.word _XMPOPNM
Lp2000:	.word Lv126
Lp2002:	.word Lt120
Lp2003:	.word Lt121
Lp2004:	.word Lt122
Lp2006:	.word Lt123
Lp2007:	.word Lt124
Lp2008:	.word Lv130
Lp2009:	.word Lv129
Lp2010:	.word Lv131
Lp2012:	.word Lt125
Lp2013:	.word Lt126
Lp2014:	.word Lt127
Lp2015:	.word Lt128
Lp2016:	.word Lt129
Lp2017:	.word Lv112
Lp2018:	.word _XMPFP2M
Lk133:
	ldx ,b -126
	ldd ,x 8
	std i Lp2019
	lda ,b -119
	sta i Lp2020
	jaz Ll1572
	saa 1
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2022
	stf ,x 7
	saa 17
	swap cld sa dd
	ldt Lp2023
	stf ,x 10
	jpl i Lp2024
	jpl i Lp1995
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2026
	stf ,x 7
	lda i Lp2020
	.word 0154760
	std ,x 10
	jpl i Lp2027
	jpl i Lp1995
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp2028
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp2029
	stf ,x 10
	jpl i Lp2024
	jpl i Lp1995
Ll1572:
Ll1571:
	ldx ,b -126
	stz ,x 6
	ldd i Lp2019
	std ,x 7
	jpl i Lp2030
	jpl i Lp1995
	sta ,b -119
	ldx ,b -126
	lda ,x 9
	sta i Lp2031
	lda ,x 10
	sta i Lp2032
	lda ,x 11
	sta i Lp2033
	lda ,x 12
	sta i Lp2034
	lda ,b -119
	sta i Lp2020
	stz i Lp2035
	stz i Lp2036
	stz i Lp2037
	stz i Lp2038
	stz i Lp2039
	stz i Lp2040
	saa 1
	sta i Lp2041
	stz i Lp2042
	stz i Lp2043
	stz i Lp2044
	saa 1
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2045
	stf ,x 7
	saa 23
	swap cld sa dd
	ldt Lp2046
	stf ,x 10
	jpl i Lp2024
	jpl i Lp1995
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2047
	stf ,x 7
	lda i Lp2017
	.word 0154760
	std ,x 10
	jpl i Lp2027
	jpl i Lp1995
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp2048
	stf ,x 7
	saa 8
	swap cld sa dd
	ldt Lp2049
	stf ,x 10
	jpl i Lp2024
	jpl i Lp2025
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2050
	stf ,x 7
	lda i Lp2051
	.word 0154760
	std ,x 10
	jpl i Lp2027
	jpl i Lp2025
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	jmp Lk134
Lp2019:	.word Lv206
Lp2020:	.word Lv204
Lp2022:	.word Lt130
Lp2023:	.word Lt131
Lp2024:	.word _5UTBY
Lp2025:	.word _5ERET
Lp2026:	.word Lt132
Lp2027:	.word _5UTI4
Lp2028:	.word Lt133
Lp2029:	.word Lt134
Lp2030:	.word _XMPFM2P
Lp2031:	.word Lv175
Lp2032:	.word Lv178
Lp2033:	.word Lv176
Lp2034:	.word Lv177
Lp2035:	.word Lv114
Lp2036:	.word Lv117
Lp2037:	.word Lv118
Lp2038:	.word Lv119
Lp2039:	.word Lv120
Lp2040:	.word Lv121
Lp2041:	.word Lv124
Lp2042:	.word Lv125
Lp2043:	.word Lv115
Lp2044:	.word Lv116
Lp2045:	.word Lt135
Lp2046:	.word Lt136
Lp2047:	.word Lt137
Lp2048:	.word Lt138
Lp2049:	.word Lt139
Lp2050:	.word Lt140
Lp2051:	.word Lv126
Lk134:
	swap cld sa dd
	ldt Lp2052
	stf ,x 7
	saa 6
	swap cld sa dd
	ldt Lp2053
	stf ,x 10
	jpl i Lp2024
	jpl i Lp2025
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2056
	stf ,x 7
	lda i Lp2057
	.word 0154760
	std ,x 10
	jpl i Lp2027
	jpl i Lp2025
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp2059
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp2060
	stf ,x 10
	jpl i Lp2024
	jpl i Lp2025
	saa 17
	swap cld sa dd
	ldt Lp2061
	ldx ,b -126
	stf ,x 6
	lda i Lp2062
	sta ,x 9
	jpl i Lp2063
	jpl i Lp2025
	saa 17
	swap cld sa dd
	ldt Lp2064
	ldx ,b -126
	stf ,x 6
	lda i Lp2051
	sta ,x 9
	jpl i Lp2063
	jpl i Lp2025
	saa 17
	swap cld sa dd
	ldt Lp2065
	ldx ,b -126
	stf ,x 6
	lda i Lp2057
	sta ,x 9
	jpl i Lp2063
	jpl i Lp2025
	saa 1
	sta i Lp2066
Ll1560:
Ll1559:
Ll1573:
	stz i Lp2067
	stz i Lp2068
	lda i Lp2069
	ldx ,b -126
	sta ,x 6
	lda i Lp2062
	sta ,x 7
	jpl i Lp2070
	jpl i Lp2025
	sta ,b -119
	ldx ,b -126
	lda ,x 8
	sta i Lp2071
	lda ,x 9
	sta i Lp2072
	lda ,x 10
	sta ,b -122
	lda ,x 11
	sta i Lp2073
	lda ,b -119
	sta i Lp2020
	ldt Lp2074
	skp da eql st
	jmp i Lp2075
	saa 1
	sta i Lp2067
	lda i Lp2069
	sta ,x 6
	lda i Lp2051
	sta ,x 7
	jpl i Lp2070
	jpl i Lp2025
	sta ,b -119
	ldx ,b -126
	lda ,x 8
	sta i Lp2071
	lda ,x 9
	sta i Lp2072
	lda ,x 10
	sta ,b -122
	lda ,x 11
	sta i Lp2073
	lda ,b -119
	sta i Lp2076
	ldt Lp2074
	skp da eql st
	jmp Ll1578
	stz i Lp2067
	saa 1
	sta i Lp2068
	lda i Lp2069
	sta ,x 6
	lda i Lp2057
	sta ,x 7
	jpl i Lp2070
	jpl i Lp2055
	sta ,b -119
	ldx ,b -126
	lda ,x 8
	sta i Lp2071
	lda ,x 9
	sta i Lp2072
	jmp Lk135
Lp2052:	.word Lt141
Lp2053:	.word Lt142
Lp2055:	.word _5ERET
Lp2056:	.word Lt143
Lp2057:	.word Lv131
Lp2059:	.word Lt144
Lp2060:	.word Lt145
Lp2061:	.word Lt146
Lp2062:	.word Lv112
Lp2063:	.word Lr74
Lp2064:	.word Lt147
Lp2065:	.word Lt148
Lp2066:	.word Lv171
Lp2067:	.word Lv172
Lp2068:	.word Lv173
Lp2069:	.word Lv45
Lp2070:	.word _XMPFRCV
Lp2071:	.word Lv113
Lp2072:	.word Lv197
Lp2073:	.word Lv198
Lp2074:	.word 16896
Lp2075:	.word Ll1576
Lp2076:	.word Lv204
Lk135:
	lda ,x 10
	sta ,b -122
	lda ,x 11
	sta i Lp2073
	lda ,b -119
	sta i Lp2076
Ll1578:
Ll1577:
	ldt Lp2074
	skp da eql st
	jmp Ll1580
	lda i Lp2079
	jaz Ll1582
	saa 50
	sta i Lp2081
	jmp Ll1581
Ll1582:
	saa 5
	sta i Lp2081
Ll1581:
	saa 1
	sta i Lp2083
	lda Lp2084
	sta ,b -119
	copy sb da
	aaa -119
	sta ,x 6
	lda Lp2081
	sta ,x 7
	lda Lp2083
	sta ,x 8
	lda Lp2085
	sta ,x 9
	jpl i Lp2086
	jpl i Lp2055
	lda i Lp2079
	jaz Ll1584
	lda i Lp2085
	jap Ll1584
	lda i Lp2089
	aaa 1
	sta i Lp2089
	ldt i Lp2090
	skp da gre st
	jmp Ll1586
	stz i Lp2079
	stz i Lp2069
	saa 17
	swap cld sa dd
	ldt Lp2092
	ldx ,b -126
	stf ,x 6
	lda i Lp2089
	sta ,x 9
	jpl i Lp2063
	jpl i Lp2055
Ll1586:
Ll1585:
Ll1584:
Ll1583:
	jpl i Lp2094
	jpl i Lp2055
	std i Lp2095
	ldd i Lp2096
	copy cm1 ad1 sd dt
	copy adc cm1 sa dl
	ldd i Lp2095
	radd st dd
	radd adc sl da
	std ,b -115
	ldd i Lp2097
	copy sd dt
	copy sa dl
	ldd ,b -115
	skp dl gre sa
	jmp Ll1633
	skp da ueq sl
	skp dd mgre st
	jmp Ll1588
Ll1633:
	ldd i Lp2095
	std i Lp2096
	jpl i Lp2099
	jpl i Lp2055
Ll1588:
Ll1587:
Ll1580:
Ll1579:
Ll1576:
Ll1575:
	lda i Lp2076
	ldt Lp2074
	skp da ueq st
	jmp Ll1590
	stz i Lp2089
Ll1590:
Ll1589:
	jaz Ll1634
	sat 1
	skp da gre st
	jmp Ll1592
	sat 6
	skp dt gre sa
	jmp Ll1592
Ll1634:
	stz i Lp2103
	jmp i Lp2104
Ll1592:
	ldt Lp2074
	skp da ueq st
	jmp i Lp2105
	lda i Lp2103
	aaa 1
	sta i Lp2103
	ldt i Lp2106
	skp dt gre sa
	jmp Ll1596
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2108
	stf ,x 7
	saa 22
	swap cld sa dd
	ldt Lp2109
	stf ,x 10
	jpl i Lp2110
	jpl i Lp2087
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2111
	stf ,x 7
	lda i Lp2076
	.word 0154760
	std ,x 10
	jpl i Lp2112
	jpl i Lp2087
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	jmp Lk136
Lp2079:	.word Lv193
Lp2081:	.word Lv185
Lp2083:	.word Lv186
Lp2084:	.word 183
Lp2085:	.word Lv187
Lp2086:	.word _5MON_P
Lp2087:	.word _5ERET
Lp2089:	.word Lv191
Lp2090:	.word Lv192
Lp2092:	.word Lt149
Lp2094:	.word _MON11
Lp2095:	.word Lv189
Lp2096:	.word Lv188
Lp2097:	.word Lv190
Lp2099:	.word Lr147
Lp2103:	.word Lv92
Lp2104:	.word Ll1591
Lp2105:	.word Ll1594
Lp2106:	.word Lv94
Lp2108:	.word Lt150
Lp2109:	.word Lt151
Lp2110:	.word _5UTBY
Lp2111:	.word Lt152
Lp2112:	.word _5UTI4
Lk136:
	ldt Lp2113
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp2114
	stf ,x 10
	jpl i Lp2110
	jpl i Lp2087
	saa 17
	swap cld sa dd
	ldt Lp2117
	ldx ,b -126
	stf ,x 6
	lda i Lp2118
	sta ,x 9
	jpl i Lp2119
	jpl i Lp2087
Ll1596:
Ll1595:
	lda i Lp2118
	ldt Lp2120
	skp da eql st
	jmp Ll1598
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2122
	stf ,x 7
	saa 30
	swap cld sa dd
	ldt Lp2123
	stf ,x 10
	jpl i Lp2110
	jpl i Lp2087
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2124
	stf ,x 7
	saa 30
	swap cld sa dd
	ldt Lp2125
	stf ,x 10
	jpl i Lp2110
	jpl i Lp2087
	jpl i Lp2126
Ll1598:
Ll1597:
	lda i Lp2103
	ldt i Lp2127
	skp dt lst sa
	jmp Ll1600
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2129
	stf ,x 7
	saa 29
	swap cld sa dd
	ldt Lp2130
	stf ,x 10
	jpl i Lp2110
	jpl i Lp2087
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2131
	stf ,x 7
	lda i Lp2118
	.word 0154760
	std ,x 10
	jpl i Lp2112
	jpl i Lp2087
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp2133
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp2134
	stf ,x 10
	jpl i Lp2110
	jpl i Lp2087
	jpl i Lp2126
Ll1600:
Ll1599:
Ll1594:
Ll1593:
Ll1591:
	lda i Lp2118
	jaz Ll1635
	sat 1
	skp da gre st
	jmp i Lp2136
	sat 6
	skp dt gre sa
	jmp i Lp2136
Ll1635:
	lda i Lp2137
	sta i Lp2138
	ldx ,b -126
	stz ,x 6
	lda ,b -122
	sta ,x 7
	jpl i Lp2139
	jpl i Lp2087
	sta ,b -119
	ldx ,b -126
	lda ,x 8
	sta i Lp2140
	ldd ,x 9
	std i Lp2141
	lda ,x 11
	sta i Lp2137
	lda ,b -119
	sta i Lp2118
	stz i Lp2142
	stz ,x 6
	ldd i Lp2141
	std ,x 7
	jmp Lk137
Lp2113:	.word Lt153
Lp2114:	.word Lt154
Lp2117:	.word Lt155
Lp2118:	.word Lv204
Lp2119:	.word Lr74
Lp2120:	.word 16933
Lp2122:	.word Lt156
Lp2123:	.word Lt157
Lp2124:	.word Lt158
Lp2125:	.word Lt159
Lp2126:	.word _5QUIT
Lp2127:	.word Lv93
Lp2129:	.word Lt160
Lp2130:	.word Lt161
Lp2131:	.word Lt162
Lp2133:	.word Lt163
Lp2134:	.word Lt164
Lp2136:	.word Ll1602
Lp2137:	.word Lv198
Lp2138:	.word Lv199
Lp2139:	.word _XMPFMST
Lp2140:	.word Lv113
Lp2141:	.word Lv205
Lp2142:	.word Lv174
Lk137:
	jpl i Lp2143
	jpl i Lp2144
	sta ,b -119
	ldx ,b -126
	lda ,x 9
	sta i Lp2145
	lda ,x 10
	sta i Lp2142
	lda ,x 11
	sta i Lp2146
	lda ,x 12
	sta i Lp2147
	lda ,b -119
	sta i Lp2118
	lda i Lp2137
	sta i Lp2148
	ldt i Lp2149
	skp dt lst sa
	jmp Ll1604
	copy st da
	sta i Lp2148
Ll1604:
Ll1603:
	stz ,x 6
	stz ,x 7
	sat 0
	sht shr 1
	lda Lp2151
	radd st da
	sta ,x 8
	stz ,x 9
	lda i Lp2148
	sta ,x 10
	jpl i Lp2152
	jpl i Lp2144
	sta ,b -119
	ldx ,b -126
	lda ,x 11
	sta i Lp2153
	lda ,b -119
	sta i Lp2118
	sta ,b -120
	stz ,x 6
	lda ,b -122
	sta ,x 7
	jpl i Lp2154
	jpl i Lp2144
	sta i Lp2118
	lda i Lp2140
	sat 4
	skp da eql st
	jmp i Lp2155
	lda i Lp2156
	aaa 1
	sta i Lp2156
	saa 17
	swap cld sa dd
	ldt Lp2157
	ldx ,b -126
	stf ,x 6
	lda i Lp2138
	sta ,x 9
	jpl i Lp2119
	jpl i Lp2144
	ldd i Lp2141
	ldx ,b -126
	std ,x 6
	jpl i Lp2159
	jpl i Lp2144
	sta i Lp2160
	jaz Ll1608
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2162
	stf ,x 7
	saa 21
	swap cld sa dd
	ldt Lp2163
	stf ,x 10
	jpl i Lp2164
	jpl i Lp2144
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2165
	stf ,x 7
	lda i Lp2138
	.word 0154760
	std ,x 10
	jpl i Lp2166
	jpl i Lp2144
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp2167
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp2168
	stf ,x 10
	jpl i Lp2164
	jpl i Lp2144
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2169
	stf ,x 7
	saa 21
	swap cld sa dd
	ldt Lp2170
	stf ,x 10
	jpl i Lp2164
	jpl i Lp2144
	saa 1
	ldx ,b -126
	sta ,x 6
	jmp Lk138
Lp2143:	.word _XMPFM2P
Lp2144:	.word _5ERET
Lp2145:	.word Lv175
Lp2146:	.word Lv176
Lp2147:	.word Lv177
Lp2148:	.word Lv201
Lp2149:	.word Lv96
Lp2151:	.word Lv97
Lp2152:	.word _XMPFREA
Lp2153:	.word Lv200
Lp2154:	.word _XMPFREL
Lp2155:	.word Ll1606
Lp2156:	.word Lv115
Lp2157:	.word Lt165
Lp2159:	.word Lr76
Lp2160:	.word Lv194
Lp2162:	.word Lt166
Lp2163:	.word Lt167
Lp2164:	.word _5UTBY
Lp2165:	.word Lt168
Lp2166:	.word _5UTI4
Lp2167:	.word Lt169
Lp2168:	.word Lt170
Lp2169:	.word Lt171
Lp2170:	.word Lt172
Lk138:
	saa 1
	swap cld sa dd
	ldt Lp2171
	stf ,x 7
	lda i Lp2160
	.word 0154760
	std ,x 10
	jpl i Lp2166
	jpl i Lp2144
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp2174
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp2175
	stf ,x 10
	jpl i Lp2164
	jpl i Lp2144
Ll1608:
Ll1607:
	lda i Lp2160
	jaz Ll1610
	saa 1
	ldx i Lp2160
	sta ,x i Lp2178
	saa 1
	sta i Lp2179
Ll1610:
Ll1609:
	jmp i Lp2180
Ll1606:
	sat 2
	skp da eql st
	jmp i Lp2181
	sax 1
	ldt Lp2151
	lbyt
	sta i Lp2182
	sax 2
	ldt Lp2151
	lbyt
	sha 8
	aaa 4
	sax 3
	ldt Lp2151
	sta ,b -119
	lbyt
	add ,b -119
	sta i Lp2183
	ldt i Lp2153
	skp da gre st
	jmp Ll1614
	lda i Lp2185
	aaa 1
	sta i Lp2185
	jmp Ll1613
Ll1614:
	lda i Lp2153
	sub i Lp2183
	sta i Lp2153
	saa 1
	sta ,b -121
	ldt i Lp2153
	skp dt gre sa
	jmp Ll1618
Ll1617:
	lda i Lp2183
	add ,b -121
	aaa -1
	ldx ,b -121
	aax -1
	stx ,b -119
	copy sa dx
	ldt Lp2151
	lbyt
	ldx ,b -119
	ldt Lp2151
	sbyt
	ldx ,b -121
	copy ad1 sx da
	sta ,b -121
	ldt i Lp2153
	skp dx eql st
	jmp Ll1617
Ll1618:
Ll1615:
Ll1616:
	ldd i Lp2188
	ldx ,b -126
	std ,x 6
	jpl i Lp2159
	jpl i Lp2144
	sta i Lp2160
	lda ,b -120
	jaf Ll1620
	jpl i Lp2211
	jpl i Lp2144
Ll1620:
Ll1619:
Ll1613:
	lda i Lp2182
	sat 65
	skp da eql st
	jmp Ll1622
	ldd i Lp2188
	ldx ,b -126
	std ,x 6
	jpl i Lp2159
	jpl i Lp2144
	sta i Lp2193
	jaf Ll1624
	ldx ,b -126
	stz ,x 6
	lda i Lp2195
	sta ,x 7
	saa 1
	sta ,x 8
	stz ,x 9
	jpl i Lp2196
	jpl i Lp2202
	sta i Lp2197
	jaz Ll1626
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2199
	stf ,x 7
	saa 21
	swap cld sa dd
	jmp Lk139
Lp2171:	.word Lt173
Lp2173:	.word _5ERET
Lp2174:	.word Lt174
Lp2175:	.word Lt175
Lp2178:	.word Lv56-1
Lp2179:	.word Lv91
Lp2180:	.word Ll1605
Lp2181:	.word Ll1612
Lp2182:	.word Lv196
Lp2183:	.word Lv202
Lp2185:	.word Lv114
Lp2188:	.word Lv205
Lp2191:	.word Lr155
Lp2193:	.word Lv195
Lp2195:	.word Lv112
Lp2196:	.word _XMPINFC
Lp2197:	.word Lv204
Lp2199:	.word Lt176
Lk139:
	ldt Lp2200
	stf ,x 10
	jpl i Lp2201
	jpl i Lp2173
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp2203
	stf ,x 7
	lda i Lp2197
	.word 0154760
	std ,x 10
	jpl i Lp2204
	jpl i Lp2173
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 2
	swap cld sa dd
	ldt Lp2205
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp2206
	stf ,x 10
	jpl i Lp2201
	jpl i Lp2173
	saa 17
	swap cld sa dd
	ldt Lp2207
	ldx ,b -126
	stf ,x 6
	lda i Lp2197
	sta ,x 9
	jpl i Lp2208
	jpl i Lp2173
Ll1626:
Ll1625:
Ll1624:
Ll1623:
Ll1622:
Ll1621:
	jmp Ll1611
Ll1612:
	lda ,b -120
	jaf Ll1628
	jpl i Lp2191
	jpl i Lp2173
Ll1628:
Ll1627:
Ll1611:
Ll1605:
	lda i Lp2179
	jaz Ll1630
	jpl i Lp2213
	jpl i Lp2173
Ll1630:
Ll1629:
	lda i Lp2214
	jaz Ll1632
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 3
	swap cld sa dd
	ldt Lp2216
	stf ,x 7
	saa 16
	swap cld sa dd
	ldt Lp2217
	stf ,x 10
	jpl i Lp2201
	jpl i Lp2173
	jpl i Lp2218
Ll1632:
Ll1631:
Ll1602:
Ll1601:
	jmp i Lp2219
Ll1574:
	jpl i Lp2218
Lp2200:	.word Lt177
Lp2201:	.word _5UTBY
Lp2202:	.word _5ERET
Lp2203:	.word Lt178
Lp2204:	.word _5UTI4
Lp2205:	.word Lt179
Lp2206:	.word Lt180
Lp2207:	.word Lt181
Lp2208:	.word Lr74
Lp2211:	.word Lr155
Lp2213:	.word Lr118
Lp2214:	.word Lv44
Lp2216:	.word Lt182
Lp2217:	.word Lt183
Lp2218:	.word _5QUIT
Lp2219:	.word Ll1573
Lt112:
	.word 0x2a43
	.word 0x4841
	.word 0x5400
Lt113:
	.word 0x414c
	.word 0x3239
Lt114:
	.word 0x4348
	.word 0x4154
	.word 0x5356
	.word 0x3a20
	.word 0x6361
	.word 0x6e6e
	.word 0x6f74
	.word 0x206f
	.word 0x7065
	.word 0x6e20
	.word 0x7468
	.word 0x6520
	.word 0x726f
	.word 0x6f6d
	.word 0x2400
Lt115:
	.word 0x414c
	.word 0x3131
Lt116:
	.word 0x5356
	.word 0x3a20
	.word 0x6f70
	.word 0x6e20
	.word 0x7374
	.word 0x3d00
Lt117:
	.word 0x4936
Lt118:
	.word 0x414c
	.word 0x3100
Lt119:
	.word 0x2400
Lt120:
	.word 0x414c
	.word 0x3238
Lt121:
	.word 0x4348
	.word 0x4154
	.word 0x5356
	.word 0x3a20
	.word 0x6e6f
	.word 0x2063
	.word 0x6f6d
	.word 0x6d61
	.word 0x6e64
	.word 0x2070
	.word 0x6f72
	.word 0x742c
	.word 0x2073
	.word 0x743d
Lt122:
	.word 0x4936
Lt123:
	.word 0x414c
	.word 0x3100
Lt124:
	.word 0x2400
Lt125:
	.word 0x414c
	.word 0x3236
Lt126:
	.word 0x4348
	.word 0x4154
	.word 0x5356
	.word 0x3a20
	.word 0x6e6f
	.word 0x2074
	.word 0x7275
	.word 0x6e6b
	.word 0x2070
	.word 0x6f72
	.word 0x742c
	.word 0x2073
	.word 0x743d
Lt127:
	.word 0x4936
Lt128:
	.word 0x414c
	.word 0x3100
Lt129:
	.word 0x2400
Lt130:
	.word 0x414c
	.word 0x3138
Lt131:
	.word 0x5356
	.word 0x3a20
	.word 0x7032
	.word 0x6d20
	.word 0x6661
	.word 0x696c
	.word 0x6564
	.word 0x2073
	.word 0x743d
Lt132:
	.word 0x4936
Lt133:
	.word 0x414c
	.word 0x3100
Lt134:
	.word 0x2400
Lt135:
	.word 0x414c
	.word 0x3234
Lt136:
	.word 0x4348
	.word 0x4154
	.word 0x5356
	.word 0x3a20
	.word 0x726f
	.word 0x6f6d
	.word 0x206f
	.word 0x7065
	.word 0x6e2c
	.word 0x2070
	.word 0x6f72
	.word 0x7420
Lt137:
	.word 0x4936
Lt138:
	.word 0x414c
	.word 0x3900
Lt139:
	.word 0x2063
	.word 0x6f6d
	.word 0x6d61
	.word 0x6e64
	.word 0x2000
Lt140:
	.word 0x4936
Lt141:
	.word 0x414c
	.word 0x3700
Lt142:
	.word 0x2074
	.word 0x7275
	.word 0x6e6b
	.word 0x2000
Lt143:
	.word 0x4936
Lt144:
	.word 0x414c
	.word 0x3100
Lt145:
	.word 0x2400
Lt146:
	.word 0x5356
	.word 0x2053
	.word 0x5441
	.word 0x5254
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x7072
	.word 0x743d
Lt147:
	.word 0x5356
	.word 0x2053
	.word 0x5441
	.word 0x5254
	.word 0x2061
	.word 0x646d
	.word 0x696e
	.word 0x2070
	.word 0x7274
Lt148:
	.word 0x5356
	.word 0x2053
	.word 0x5441
	.word 0x5254
	.word 0x2074
	.word 0x7275
	.word 0x6e6b
	.word 0x2070
	.word 0x7274
Lt149:
	.word 0x5356
	.word 0x2064
	.word 0x6f6f
	.word 0x7262
	.word 0x656c
	.word 0x6c20
	.word 0x6f66
	.word 0x6620
	.word 0x2020
Lt150:
	.word 0x414c
	.word 0x3233
Lt151:
	.word 0x5356
	.word 0x3a20
	.word 0x7265
	.word 0x6365
	.word 0x6976
	.word 0x6520
	.word 0x7265
	.word 0x6675
	.word 0x7365
	.word 0x6420
	.word 0x7374
	.word 0x3d00
Lt152:
	.word 0x4936
Lt153:
	.word 0x414c
	.word 0x3100
Lt154:
	.word 0x2400
Lt155:
	.word 0x5356
	.word 0x2072
	.word 0x6376
	.word 0x2072
	.word 0x6566
	.word 0x7573
	.word 0x6564
	.word 0x2073
	.word 0x743d
Lt156:
	.word 0x414c
	.word 0x3331
Lt157:
	.word 0x4348
	.word 0x4154
	.word 0x5356
	.word 0x3a20
	.word 0x584d
	.word 0x5347
	.word 0x2069
	.word 0x7320
	.word 0x6e6f
	.word 0x7420
	.word 0x7275
	.word 0x6e6e
	.word 0x696e
	.word 0x6720
	.word 0x2d20
	.word 0x2400
Lt158:
	.word 0x414c
	.word 0x3331
Lt159:
	.word 0x4348
	.word 0x4154
	.word 0x5356
	.word 0x3a20
	.word 0x7374
	.word 0x6f70
	.word 0x7069
	.word 0x6e67
	.word 0x2c20
	.word 0x7265
	.word 0x7374
	.word 0x6172
	.word 0x7420
	.word 0x584d
	.word 0x5347
	.word 0x2400
Lt160:
	.word 0x414c
	.word 0x3330
Lt161:
	.word 0x4348
	.word 0x4154
	.word 0x5356
	.word 0x3a20
	.word 0x746f
	.word 0x6f20
	.word 0x6d61
	.word 0x6e79
	.word 0x2062
	.word 0x6164
	.word 0x2072
	.word 0x6563
	.word 0x6569
	.word 0x7665
	.word 0x7324
Lt162:
	.word 0x4936
Lt163:
	.word 0x414c
	.word 0x3100
Lt164:
	.word 0x2400
Lt165:
	.word 0x5356
	.word 0x2062
	.word 0x6f75
	.word 0x6e63
	.word 0x6564
	.word 0x206d
	.word 0x7367
	.word 0x2073
	.word 0x743d
Lt166:
	.word 0x414c
	.word 0x3232
Lt167:
	.word 0x5356
	.word 0x3a20
	.word 0x7265
	.word 0x7475
	.word 0x726e
	.word 0x6564
	.word 0x206d
	.word 0x7367
	.word 0x2c20
	.word 0x7374
	.word 0x3d20
Lt168:
	.word 0x4936
Lt169:
	.word 0x414c
	.word 0x3100
Lt170:
	.word 0x2400
Lt171:
	.word 0x414c
	.word 0x3232
Lt172:
	.word 0x5356
	.word 0x3a20
	.word 0x6974
	.word 0x206e
	.word 0x616d
	.word 0x6573
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x2020
	.word 0x2020
Lt173:
	.word 0x4936
Lt174:
	.word 0x414c
	.word 0x3100
Lt175:
	.word 0x2400
Lt176:
	.word 0x414c
	.word 0x3232
Lt177:
	.word 0x5356
	.word 0x3a20
	.word 0x7365
	.word 0x6174
	.word 0x2072
	.word 0x6574
	.word 0x7572
	.word 0x6e20
	.word 0x6661
	.word 0x696c
	.word 0x6564
Lt178:
	.word 0x4936
Lt179:
	.word 0x414c
	.word 0x3100
Lt180:
	.word 0x2400
Lt181:
	.word 0x5356
	.word 0x2073
	.word 0x6561
	.word 0x7420
	.word 0x6261
	.word 0x636b
	.word 0x2073
	.word 0x743d
	.word 0x2020
Lt182:
	.word 0x414c
	.word 0x3137
Lt183:
	.word 0x4348
	.word 0x4154
	.word 0x5356
	.word 0x3a20
	.word 0x7374
	.word 0x6f70
	.word 0x7069
	.word 0x6e67
	.word 0x2400
