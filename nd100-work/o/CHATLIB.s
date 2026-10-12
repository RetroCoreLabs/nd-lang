# module CHATLIB: ND-100 code for nd100-as, written by plancc
	.text
	.globl _KJOIN
_KJOIN:
Lv0:			# KJOIN
	.word 0x0001
	.globl _KWELCOM
_KWELCOM:
Lv1:			# KWELCOME
	.word 0x0002
	.globl _KREJECT
_KREJECT:
Lv2:			# KREJECT
	.word 0x0003
	.globl _KSAY
_KSAY:
Lv3:			# KSAY
	.word 0x0004
	.globl _KSAID
_KSAID:
Lv4:			# KSAID
	.word 0x0005
	.globl _KLEAVE
_KLEAVE:
Lv5:			# KLEAVE
	.word 0x0006
	.globl _KJOINED
_KJOINED:
Lv6:			# KJOINED
	.word 0x0007
	.globl _KLEFT
_KLEFT:
Lv7:			# KLEFT
	.word 0x0008
	.globl _KRENAME
_KRENAME:
Lv8:			# KRENAME
	.word 0x0009
	.globl _KRENOK
_KRENOK:
Lv9:			# KRENOK
	.word 0x000a
	.globl _KWHO
_KWHO:
Lv10:			# KWHO
	.word 0x000b
	.globl _KMAP
_KMAP:
Lv11:			# KMAP
	.word 0x000c
	.globl _KROOMS
_KROOMS:
Lv12:			# KROOMS
	.word 0x000d
	.globl _KTOPIC
_KTOPIC:
Lv13:			# KTOPIC
	.word 0x000e
	.globl _KALLWHO
_KALLWHO:
Lv14:			# KALLWHO
	.word 0x000f
	.globl _KHIST
_KHIST:
Lv15:			# KHIST
	.word 0x0010
	.globl _KDIRECT
_KDIRECT:
Lv16:			# KDIRECT
	.word 0x0011
	.globl _KDIRGOT
_KDIRGOT:
Lv17:			# KDIRGOT
	.word 0x0012
	.globl _KDIRSEN
_KDIRSEN:
Lv18:			# KDIRSENT
	.word 0x0013
	.globl _KDIRBAD
_KDIRBAD:
Lv19:			# KDIRBAD
	.word 0x0014
	.globl _KTRKHEL
_KTRKHEL:
Lv20:			# KTRKHELLO
	.word 0x0030
	.globl _TRKASK
_TRKASK:
Lv21:			# TRKASK
	.word 0x0000
	.globl _TRKANSW
_TRKANSW:
Lv22:			# TRKANSWER
	.word 0x0001
	.globl _KTRKWHO
_KTRKWHO:
Lv23:			# KTRKWHO
	.word 0x0031
	.globl _KTRKMBR
_KTRKMBR:
Lv24:			# KTRKMBRS
	.word 0x0032
	.globl _KTRKSAI
_KTRKSAI:
Lv25:			# KTRKSAID
	.word 0x0033
	.globl _KTRKRLY
_KTRKRLY:
Lv26:			# KTRKRLY
	.word 0x0034
	.globl _KTRKRLI
_KTRKRLI:
Lv27:			# KTRKRLID
	.word 0x0035
	.globl _KTRKDIR
_KTRKDIR:
Lv28:			# KTRKDIR
	.word 0x0036
	.globl _KTRKDBA
_KTRKDBA:
Lv29:			# KTRKDBAD
	.word 0x0037
	.globl _MAXHOPS
_MAXHOPS:
Lv30:			# MAXHOPS
	.word 0x0003
Lr0:			# CMBODY
Ll26:
	copy ad1 sl dx
	jpl i Lp0
	.word 20
	lda ,b -109
	sub ,b -119
	sta ,b -103
	sat 3
	skp da lst st
	jmp Ll1
	lda ,b -119
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -115
	sta ,b -105
	jap Ll3
	stz ,b -105
Ll3:
Ll2:
	lda ,b -105
	ldt Lp4
	skp dt lst sa
	jmp Ll5
	lda Lp6
	sta ,b -105
Ll5:
Ll4:
	lda ,b -103
	aaa -3
	copy sa dt
	lda ,b -105
	skp dt lst sa
	jmp Ll7
	lda ,b -103
	aaa -3
	sta ,b -105
Ll7:
Ll6:
	lda ,b -110
	sta ,b -104
	jap Ll9
	stz ,b -104
Ll9:
Ll8:
	saa 3
	add ,b -105
	add ,b -104
	ldt ,b -103
	skp dt lst sa
	jmp Ll11
	copy st da
	aaa -3
	sub ,b -105
	sta ,b -104
	jap Ll13
	stz ,b -104
Ll13:
Ll12:
Ll11:
Ll10:
	lda ,b -105
	ldx ,b -119
	ldt ,b -122
	sbyt
	copy ad1 sx da
	sta ,b -106
	lda ,b -105
	skp lst sa
	jmp Ll15
	saa 1
	sta ,b -107
	ldt ,b -105
	skp dt gre sa
	jmp Ll19
Ll18:
	ldx ,b -107
	aax -1
	ldt ,b -118
	lbyt
	ldx ,b -106
	ldt ,b -122
	sbyt
	copy ad1 sx da
	sta ,b -106
	ldx ,b -107
	copy ad1 sx da
	sta ,b -107
	ldt ,b -105
	skp dx eql st
	jmp Ll18
Ll19:
Ll16:
Ll17:
Ll15:
Ll14:
	lda ,b -104
	.word 0154760
	ldt Lp13
	rdiv st
	ldx ,b -106
	ldt ,b -122
	sbyt
	lda ,b -104
	.word 0154760
	ldt Lp14
	rdiv st
	copy sd da
	aax 1
	ldt ,b -122
	sbyt
	lda ,b -106
	aaa 2
	sta ,b -106
	lda ,b -104
	skp lst sa
	jmp Ll21
	saa 1
	sta ,b -107
	ldt ,b -104
	skp dt gre sa
	jmp Ll25
Ll24:
	lda ,b -111
	add ,b -107
	aaa -1
	copy sa dx
	ldt ,b -114
	lbyt
	ldx ,b -106
	ldt ,b -122
	sbyt
	copy ad1 sx da
	sta ,b -106
	ldx ,b -107
	copy ad1 sx da
	sta ,b -107
	ldt ,b -104
	skp dx eql st
	jmp Ll24
Ll25:
Ll22:
Ll23:
Ll21:
Ll20:
	lda ,b -106
	jpl i Lp2
Lp0:	.word _5ENTR
Lp2:	.word _5LEAV
Lp4:	.word 255
Lp6:	.word 255
Lp13:	.word 256
Lp14:	.word 256
	.globl _CMENCTO
_CMENCTO:
Lr1:			# CMENCTO
Ll29:
	copy ad1 sl dx
	jpl i Lp17
	.word 16
	lda ,b -108
	sub ,b -119
	sat 4
	skp da lst st
	jmp Ll28
	lda ,b -119
	jpl i Lp19
Ll28:
Ll27:
	lda ,b -118
	ldx ,b -119
	ldt ,b -122
	sbyt
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	lda ,b -119
	aaa 1
	sta ,x 9
	ldf ,b -117
	stf ,x 10
	lda ,b -114
	sta ,x 13
	ldf ,b -113
	stf ,x 14
	lda ,b -110
	sta ,x 17
	lda ,b -109
	sta ,x 18
	lda ,b -108
	sta ,x 19
	jpl i Lp20
	jpl i Lp21
	jpl i Lp19
Lp17:	.word _5ENTR
Lp19:	.word _5LEAV
Lp20:	.word Lr0
Lp21:	.word _5ERET
	.globl _TRHLEN
_TRHLEN:
Lr2:			# TRHLEN
Ll40:
	copy ad1 sl dx
	jpl i Lp22
	.word 2
	lda ,b -122
	ldt i Lp23
	skp da eql st
	jmp Ll31
	saa 8
	jpl i Lp25
Ll31:
Ll30:
	lda ,b -122
	ldt i Lp26
	skp da eql st
	jmp Ll33
	saa 4
	jpl i Lp25
Ll33:
Ll32:
	lda ,b -122
	ldt i Lp28
	skp da eql st
	jmp Ll35
	saa 6
	jpl i Lp25
Ll35:
Ll34:
	lda ,b -122
	ldt i Lp30
	skp da eql st
	jmp Ll37
	saa 6
	jpl i Lp25
Ll37:
Ll36:
	lda ,b -122
	ldt i Lp32
	skp da eql st
	jmp Ll39
	saa 6
	jpl i Lp25
Ll39:
Ll38:
	saa 0
	jpl i Lp25
Lp22:	.word _5ENTR
Lp23:	.word Lv15
Lp25:	.word _5LEAV
Lp26:	.word Lv26
Lp28:	.word Lv27
Lp30:	.word Lv28
Lp32:	.word Lv29
	.globl _TRORIG
_TRORIG:
Lr3:			# TRORIG
Ll41:
	copy ad1 sl dx
	jpl i Lp34
	.word 5
	sax 1
	ldt ,b -122
	lbyt
	sha 8
	sax 2
	ldt ,b -122
	sta ,b -118
	lbyt
	add ,b -118
	jpl i Lp35
Lp34:	.word _5ENTR
Lp35:	.word _5LEAV
	.globl _TRHOPS
_TRHOPS:
Lr4:			# TRHOPS
Ll42:
	copy ad1 sl dx
	jpl i Lp36
	.word 4
	sax 3
	ldt ,b -122
	lbyt
	jpl i Lp37
Lp36:	.word _5ENTR
Lp37:	.word _5LEAV
	.globl _TRID
_TRID:
Lr5:			# TRID
Ll43:
	copy ad1 sl dx
	jpl i Lp38
	.word 5
	sax 4
	ldt ,b -122
	lbyt
	sha 8
	sax 5
	ldt ,b -122
	sta ,b -118
	lbyt
	add ,b -118
	jpl i Lp39
Lp38:	.word _5ENTR
Lp39:	.word _5LEAV
	.globl _HSSEC
_HSSEC:
Lr6:			# HSSEC
Ll44:
	copy ad1 sl dx
	jpl i Lp40
	.word 4
	sax 1
	ldt ,b -122
	lbyt
	jpl i Lp41
Lp40:	.word _5ENTR
Lp41:	.word _5LEAV
	.globl _HSMIN
_HSMIN:
Lr7:			# HSMIN
Ll45:
	copy ad1 sl dx
	jpl i Lp42
	.word 4
	sax 2
	ldt ,b -122
	lbyt
	jpl i Lp43
Lp42:	.word _5ENTR
Lp43:	.word _5LEAV
	.globl _HSHOUR
_HSHOUR:
Lr8:			# HSHOUR
Ll46:
	copy ad1 sl dx
	jpl i Lp44
	.word 4
	sax 3
	ldt ,b -122
	lbyt
	jpl i Lp45
Lp44:	.word _5ENTR
Lp45:	.word _5LEAV
	.globl _HSDAY
_HSDAY:
Lr9:			# HSDAY
Ll47:
	copy ad1 sl dx
	jpl i Lp46
	.word 4
	sax 4
	ldt ,b -122
	lbyt
	jpl i Lp47
Lp46:	.word _5ENTR
Lp47:	.word _5LEAV
	.globl _HSMON
_HSMON:
Lr10:			# HSMON
Ll48:
	copy ad1 sl dx
	jpl i Lp48
	.word 4
	sax 5
	ldt ,b -122
	lbyt
	jpl i Lp49
Lp48:	.word _5ENTR
Lp49:	.word _5LEAV
	.globl _HSYEAR
_HSYEAR:
Lr11:			# HSYEAR
Ll49:
	copy ad1 sl dx
	jpl i Lp50
	.word 5
	sax 6
	ldt ,b -122
	lbyt
	sha 8
	sax 7
	ldt ,b -122
	sta ,b -118
	lbyt
	add ,b -118
	jpl i Lp51
Lp50:	.word _5ENTR
Lp51:	.word _5LEAV
	.globl _TRSTRIP
_TRSTRIP:
Lr12:			# TRSTRIP
Ll58:
	copy ad1 sl dx
	jpl i Lp52
	.word 10
	lda ,b -118
	ldx ,b -126
	sta ,x 6
	jpl i Lp53
	jpl i Lp54
	sta ,b -115
	jaf Ll51
	lda ,b -119
	jpl i Lp56
Ll51:
Ll50:
	lda ,b -119
	ldt ,b -115
	skp dt gre sa
	jmp Ll53
	saa -1
	jpl i Lp56
Ll53:
Ll52:
	lda ,b -115
	aaa -1
	sta ,b -114
	saa 1
	sta ,b -116
	lda ,b -119
	sub ,b -115
	sta ,b -113
	copy sa dt
	lda ,b -116
	skp dt gre sa
	jmp Ll57
Ll56:
	lda ,b -116
	add ,b -114
	copy sa dx
	ldt ,b -122
	lbyt
	ldx ,b -116
	ldt ,b -122
	sbyt
	copy ad1 sx da
	sta ,b -116
	ldt ,b -113
	skp dx eql st
	jmp Ll56
Ll57:
Ll54:
Ll55:
	lda ,b -119
	sub ,b -114
	jpl i Lp56
Lp52:	.word _5ENTR
Lp53:	.word Lr2
Lp54:	.word _5ERET
Lp56:	.word _5LEAV
	.globl _TRENC
_TRENC:
Lr13:			# TRENC
Ll65:
	copy ad1 sl dx
	jpl i Lp59
	.word 20
	lda ,b -119
	ldx ,b -126
	sta ,x 6
	jpl i Lp60
	jpl i Lp61
	sta ,b -104
	jaf Ll60
	saa -1
	jpl i Lp63
Ll60:
Ll59:
	lda ,b -104
	aaa 4
	copy sa dt
	lda ,b -106
	skp da lst st
	jmp Ll62
	saa -1
	jpl i Lp63
Ll62:
Ll61:
	lda ,b -119
	sax 0
	ldt ,b -122
	sbyt
	lda ,b -118
	.word 0154760
	ldt Lp65
	rdiv st
	sax 1
	ldt ,b -122
	sbyt
	lda ,b -118
	.word 0154760
	ldt Lp66
	rdiv st
	copy sd da
	sax 2
	ldt ,b -122
	sbyt
	lda ,b -117
	sax 3
	ldt ,b -122
	sbyt
	lda ,b -104
	sat 6
	skp da eql st
	jmp Ll64
	lda ,b -116
	.word 0154760
	ldt Lp68
	rdiv st
	sax 4
	ldt ,b -122
	sbyt
	lda ,b -116
	.word 0154760
	ldt Lp69
	rdiv st
	copy sd da
	sax 5
	ldt ,b -122
	sbyt
Ll64:
Ll63:
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	lda ,b -104
	sta ,x 9
	ldf ,b -115
	stf ,x 10
	lda ,b -112
	sta ,x 13
	ldf ,b -111
	stf ,x 14
	lda ,b -108
	sta ,x 17
	lda ,b -107
	sta ,x 18
	lda ,b -106
	sta ,x 19
	jpl i Lp70
	jpl i Lp61
	sta ,b -103
	jpl i Lp63
Lp59:	.word _5ENTR
Lp60:	.word Lr2
Lp61:	.word _5ERET
Lp63:	.word _5LEAV
Lp65:	.word 256
Lp66:	.word 256
Lp68:	.word 256
Lp69:	.word 256
Lp70:	.word Lr0
	.globl _CMENC
_CMENC:
Lr14:			# CMENC
Ll66:
	copy ad1 sl dx
	jpl i Lp71
	.word 14
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	stz ,x 9
	lda ,b -119
	sta ,x 10
	ldf ,b -118
	stf ,x 11
	lda ,b -115
	sta ,x 14
	ldf ,b -114
	stf ,x 15
	stz ,x 18
	lda ,b -111
	sta ,x 19
	lda ,b -110
	sta ,x 20
	jpl i Lp72
	jpl i Lp73
	jpl i Lp74
Lp71:	.word _5ENTR
Lp72:	.word Lr1
Lp73:	.word _5ERET
Lp74:	.word _5LEAV
	.globl _CMENCAT
_CMENCAT:
Lr15:			# CMENCAT
Ll67:
	copy ad1 sl dx
	jpl i Lp75
	.word 15
	ldf ,b -122
	ldx ,b -126
	stf ,x 6
	stz ,x 9
	lda ,b -119
	sta ,x 10
	ldf ,b -118
	stf ,x 11
	lda ,b -115
	sta ,x 14
	ldf ,b -114
	stf ,x 15
	lda ,b -111
	sta ,x 18
	lda ,b -110
	sta ,x 19
	lda ,b -109
	sta ,x 20
	jpl i Lp76
	jpl i Lp77
	jpl i Lp78
Lp75:	.word _5ENTR
Lp76:	.word Lr1
Lp77:	.word _5ERET
Lp78:	.word _5LEAV
	.globl _CMKIND
_CMKIND:
Lr16:			# CMKIND
Ll68:
	copy ad1 sl dx
	jpl i Lp79
	.word 4
	sax 0
	ldt ,b -122
	lbyt
	jpl i Lp80
Lp79:	.word _5ENTR
Lp80:	.word _5LEAV
	.globl _CMNMLEN
_CMNMLEN:
Lr17:			# CMNMLEN
Ll69:
	copy ad1 sl dx
	jpl i Lp81
	.word 4
	sax 1
	ldt ,b -122
	lbyt
	jpl i Lp82
Lp81:	.word _5ENTR
Lp82:	.word _5LEAV
	.globl _CMTXAT
_CMTXAT:
Lr18:			# CMTXAT
Ll70:
	copy ad1 sl dx
	jpl i Lp83
	.word 4
	sax 1
	ldt ,b -122
	lbyt
	aaa 4
	jpl i Lp84
Lp83:	.word _5ENTR
Lp84:	.word _5LEAV
	.globl _CMTXLEN
_CMTXLEN:
Lr19:			# CMTXLEN
Ll71:
	copy ad1 sl dx
	jpl i Lp85
	.word 6
	sax 1
	ldt ,b -122
	lbyt
	aaa 2
	sta ,b -118
	copy sa dx
	ldt ,b -122
	lbyt
	sha 8
	aax 1
	ldt ,b -122
	sta ,b -117
	lbyt
	add ,b -117
	jpl i Lp86
Lp85:	.word _5ENTR
Lp86:	.word _5LEAV
	.globl _CMLENN
_CMLENN:
Lr20:			# CMLENN
Ll76:
	copy ad1 sl dx
	jpl i Lp87
	.word 7
	lda ,b -119
	sat 2
	skp da lst st
	jmp Ll73
	saa -1
	jpl i Lp89
Ll73:
Ll72:
	sax 1
	ldt ,b -122
	lbyt
	aaa 2
	sta ,b -117
	aaa 2
	ldt ,b -119
	skp dt lst sa
	jmp Ll75
	saa -1
	jpl i Lp89
Ll75:
Ll74:
	ldx ,b -117
	ldt ,b -122
	lbyt
	sha 8
	aax 1
	ldt ,b -122
	sta ,b -116
	lbyt
	add ,b -116
	jpl i Lp89
Lp87:	.word _5ENTR
Lp89:	.word _5LEAV
	.globl _CMSANE
_CMSANE:
Lr21:			# CMSANE
Ll81:
	copy ad1 sl dx
	jpl i Lp91
	.word 5
	lda ,b -119
	sat 4
	skp da lst st
	jmp Ll78
	saa 0
	jpl i Lp93
Ll78:
Ll77:
	sax 1
	ldt ,b -122
	lbyt
	aaa 4
	ldt ,b -119
	skp dt mlst sa
	jmp Ll80
	saa 0
	jpl i Lp93
Ll80:
Ll79:
	saa 1
	jpl i Lp93
Lp91:	.word _5ENTR
Lp93:	.word _5LEAV
	.globl _XRCLAMP
_XRCLAMP:
Lr22:			# XRCLAMP
Ll86:
	copy ad1 sl dx
	jpl i Lp95
	.word 6
	lda ,b -119
	aaa 1
	sta ,b -117
	lda ,b -122
	jap Ll83
	saa 0
	jpl i Lp97
Ll83:
Ll82:
	lda ,b -122
	ldt ,b -117
	skp dt lst sa
	jmp Ll85
	copy st da
	jpl i Lp97
Ll85:
Ll84:
	lda ,b -122
	jpl i Lp97
Lp95:	.word _5ENTR
Lp97:	.word _5LEAV
	.globl _XRADDRO
_XRADDRO:
Lr23:			# XRADDROF
Ll87:
	copy ad1 sl dx
	jpl i Lp99
	.word 4
	sat 0
	sht shr 1
	lda ,b -122
	radd st da
	jpl i Lp100
Lp99:	.word _5ENTR
Lp100:	.word _5LEAV
