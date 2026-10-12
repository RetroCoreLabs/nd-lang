# module CHATTEST: ND-100 code for nd100-as, written by plancc
	.text
Lv26:			# STACK
	.space 1001
Lv27:			# BUF
	.space 128
Lv28:			# NM
	.space 8
Lv29:			# TX
	.space 32
Lv30:			# BIGBUF
	.space 256
Lv31:			# BIGTX
	.space 160
Lv32:			# HUGENM
	.space 128
Lv33:			# ADDRA
	.space 1
Lv34:			# ADDRB
	.space 1
Lv35:			# PASSED
	.space 1
Lv36:			# FAILED
	.space 1
Lr22:			# CHECK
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
Lp2:	.word Lv35
Lp3:	.word Lt0
Lp4:	.word Lt1
Lp5:	.word _5UTBY
Lp6:	.word _5ERET
Lp7:	.word Lt2
Lp8:	.word Lt3
Lp9:	.word Lt4
Lp10:	.word _5LEAV
Lp11:	.word Lv36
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
Lr23:			# CHECKB
Ll7:
	copy ad1 sl dx
	jpl i Lp28
	.word 5
	lda ,b -119
	ldt ,b -118
	skp da eql st
	jmp Ll4
	lda i Lp30
	aaa 1
	sta i Lp30
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp31
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp32
	stf ,x 10
	jpl i Lp33
	jpl i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	ldf ,b -122
	stf ,x 10
	jpl i Lp33
	jpl i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp37
	stf ,x 10
	jpl i Lp33
	jpl i Lp34
	jpl i Lp38
Ll4:
Ll3:
	lda i Lp39
	aaa 1
	sta i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp40
	stf ,x 7
	saa 4
	swap cld sa dd
	ldt Lp41
	stf ,x 10
	jpl i Lp33
	jpl i Lp34
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp42
	stf ,x 7
	ldf ,b -122
	stf ,x 10
	jpl i Lp33
	jpl i Lp34
	lda ,b -119
	jaz Ll6
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp44
	stf ,x 7
	saa 20
	swap cld sa dd
	ldt Lp45
	stf ,x 10
	jpl i Lp33
	jpl i Lp34
	jmp Ll5
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp47
	stf ,x 7
	saa 20
	swap cld sa dd
	ldt Lp48
	stf ,x 10
	jpl i Lp33
	jpl i Lp34
Ll5:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp49
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp50
	stf ,x 10
	jpl i Lp33
	jpl i Lp34
	jpl i Lp38
Lp28:	.word _5ENTR
Lp30:	.word Lv35
Lp31:	.word Lt16
Lp32:	.word Lt17
Lp33:	.word _5UTBY
Lp34:	.word _5ERET
Lp35:	.word Lt18
Lp36:	.word Lt19
Lp37:	.word Lt20
Lp38:	.word _5LEAV
Lp39:	.word Lv36
Lp40:	.word Lt21
Lp41:	.word Lt22
Lp42:	.word Lt23
Lp44:	.word Lt24
Lp45:	.word Lt25
Lp47:	.word Lt26
Lp48:	.word Lt27
Lp49:	.word Lt28
Lp50:	.word Lt29
Lt16:
	.word 0x414c
Lt17:
	.word 0x5041
	.word 0x5353
	.word 0x2000
Lt18:
	.word 0x414c
Lt19:
	.word 0x414c
Lt20:
	.word 0x2400
Lt21:
	.word 0x414c
Lt22:
	.word 0x4641
	.word 0x494c
	.word 0x2000
Lt23:
	.word 0x414c
Lt24:
	.word 0x414c
Lt25:
	.word 0x2020
	.word 0x676f
	.word 0x7420
	.word 0x5452
	.word 0x5545
	.word 0x2077
	.word 0x616e
	.word 0x7420
	.word 0x4641
	.word 0x4c53
	.word 0x4500
Lt26:
	.word 0x414c
Lt27:
	.word 0x2020
	.word 0x676f
	.word 0x7420
	.word 0x4641
	.word 0x4c53
	.word 0x4520
	.word 0x7761
	.word 0x6e74
	.word 0x2054
	.word 0x5255
	.word 0x4500
Lt28:
	.word 0x414c
Lt29:
	.word 0x2400
Lv37:			# LITSHORT
	.word 0x4845
	.word 0x4c50
Lv38:			# LITVERB
	.word 0x4452
	.word 0x4f50
	.word 0x2d4d
	.word 0x454d
	.word 0x4245
	.word 0x5200
Lv39:			# LITLONG
	.word 0x5245
	.word 0x5354
	.word 0x4152
	.word 0x542d
	.word 0x5452
	.word 0x554e
	.word 0x4b00
Lr24:			# ASKSIZE
Ll8:
	copy ad1 sl dx
	jpl i Lp51
	.word 4
	lda ,b -120
	jpl i Lp52
Lp51:	.word _5ENTR
Lp52:	.word _5LEAV
	.space 8
	.globl _CTMAIN
	.stabs "_CTMAIN",0x2a,0,0,0
_CTMAIN:
	sax 0
	jpl i Lp53
	.word 8
	.word Lv26
	.word 1001
	.word 0
	.word 0
	stz i Lp54
	stz i Lp55
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp56
	stf ,x 7
	saa 20
	swap cld sa dd
	ldt Lp57
	stf ,x 10
	jpl i Lp58
	jpl i Lp59
	saa 4
	swap cld sa dd
	ldt Lp60
	ldx ,b -126
	stf ,x 6
	saa 15
	swap cld sa dd
	ldt Lp61
	stf ,x 9
	ldd Lp62
	jpl i Lp63
	jpl i Lp59
	saa 4
	swap cld sa dd
	ldt Lp64
	ldx ,b -126
	stf ,x 6
	saa 63
	swap cld sa dd
	ldt Lp65
	stf ,x 9
	ldd Lp66
	jpl i Lp63
	jpl i Lp59
	lda Lp67
	swap cld sa dd
	ldt Lp68
	ldx ,b -126
	stf ,x 6
	lda i Lp69
	sta ,x 9
	saa 15
	swap cld sa dd
	ldt Lp61
	stf ,x 10
	saa 5
	sta ,x 13
	saa 63
	swap cld sa dd
	ldt Lp65
	stf ,x 14
	saa 5
	sta ,x 17
	lda Lp70
	sta ,x 18
	jpl i Lp71
	jpl i Lp59
	sta ,b -121
	saa 22
	swap cld sa dd
	ldt Lp72
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	saa 14
	sta ,x 10
	jpl i Lp73
	jpl i Lp59
	saa 23
	swap cld sa dd
	ldt Lp74
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp67
	swap cld sa dd
	ldt Lp68
	ldx ,b -126
	stf ,x 6
	jpl i Lp75
	jpl i Lp59
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda i Lp69
	sta ,x 10
	jpl i Lp73
	jpl i Lp59
	saa 23
	swap cld sa dd
	ldt Lp76
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp67
	swap cld sa dd
	ldt Lp68
	ldx ,b -126
	stf ,x 6
	jpl i Lp77
	jpl i Lp59
	sta ,b -119
	lda ,b -126
	aaa -9
	jmp Lk4
Lp53:	.word _5INIT
Lp54:	.word Lv35
Lp55:	.word Lv36
Lp56:	.word Lt30
Lp57:	.word Lt31
Lp58:	.word _5UTBY
Lp59:	.word _5ERET
Lp60:	.word Lt32
Lp61:	.word Lv28
Lp62:	.word 1
	.word 1
Lp63:	.word _5MOVE
Lp64:	.word Lt33
Lp65:	.word Lv29
Lp66:	.word 1
	.word 1
Lp67:	.word 255
Lp68:	.word Lv27
Lp69:	.word _KSAY
Lp70:	.word 256
Lp71:	.word _CMENC
Lp72:	.word Lt34
Lp73:	.word Lr22
Lp74:	.word Lt35
Lp75:	.word _CMKIND
Lp76:	.word Lt36
Lp77:	.word _CMNMLEN
Lk4:
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp73
	jpl i Lp59
	saa 23
	swap cld sa dd
	ldt Lp80
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp67
	swap cld sa dd
	ldt Lp68
	ldx ,b -126
	stf ,x 6
	jpl i Lp81
	jpl i Lp59
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp73
	jpl i Lp59
	saa 23
	swap cld sa dd
	ldt Lp82
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp67
	swap cld sa dd
	ldt Lp68
	ldx ,b -126
	stf ,x 6
	jpl i Lp83
	jpl i Lp59
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 9
	sta ,x 10
	jpl i Lp73
	jpl i Lp59
	saa 23
	swap cld sa dd
	ldt Lp84
	ldx ,b -126
	stf ,x 6
	sax 0
	ldt Lp68
	lbyt
	ldx ,b -126
	sta ,x 9
	lda i Lp69
	sta ,x 10
	jpl i Lp73
	jpl i Lp59
	saa 23
	swap cld sa dd
	ldt Lp85
	ldx ,b -126
	stf ,x 6
	sax 1
	ldt Lp68
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp73
	jpl i Lp59
	saa 23
	swap cld sa dd
	ldt Lp86
	ldx ,b -126
	stf ,x 6
	sax 2
	ldt Lp68
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 82
	sta ,x 10
	jpl i Lp73
	jpl i Lp59
	saa 23
	swap cld sa dd
	ldt Lp87
	ldx ,b -126
	stf ,x 6
	sax 6
	ldt Lp68
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 89
	sta ,x 10
	jpl i Lp73
	jpl i Lp79
	saa 23
	swap cld sa dd
	ldt Lp88
	ldx ,b -126
	stf ,x 6
	sax 7
	ldt Lp89
	lbyt
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp78
	jpl i Lp79
	saa 23
	jmp Lk5
Lp78:	.word Lr22
Lp79:	.word _5ERET
Lp80:	.word Lt37
Lp81:	.word _CMTXLEN
Lp82:	.word Lt38
Lp83:	.word _CMTXAT
Lp84:	.word Lt39
Lp85:	.word Lt40
Lp86:	.word Lt41
Lp87:	.word Lt42
Lp88:	.word Lt43
Lp89:	.word Lv27
Lk5:
	swap cld sa dd
	ldt Lp90
	ldx ,b -126
	stf ,x 6
	sax 8
	ldt Lp89
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp78
	jpl i Lp79
	saa 23
	swap cld sa dd
	ldt Lp93
	ldx ,b -126
	stf ,x 6
	sax 9
	ldt Lp89
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 104
	sta ,x 10
	jpl i Lp78
	jpl i Lp79
	saa 2
	swap cld sa dd
	ldt Lp94
	ldx ,b -126
	stf ,x 6
	saa 15
	swap cld sa dd
	ldt Lp95
	stf ,x 9
	ldd Lp96
	jpl i Lp97
	jpl i Lp79
	lda Lp98
	swap cld sa dd
	ldt Lp89
	ldx ,b -126
	stf ,x 6
	lda i Lp99
	sta ,x 9
	saa 15
	swap cld sa dd
	ldt Lp95
	stf ,x 10
	saa 3
	sta ,x 13
	saa 63
	swap cld sa dd
	ldt Lp100
	stf ,x 14
	stz ,x 17
	lda Lp101
	sta ,x 18
	jpl i Lp102
	jpl i Lp79
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp103
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	saa 7
	sta ,x 10
	jpl i Lp78
	jpl i Lp79
	saa 23
	swap cld sa dd
	ldt Lp104
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp98
	swap cld sa dd
	ldt Lp89
	ldx ,b -126
	stf ,x 6
	jpl i Lp81
	jpl i Lp79
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp78
	jpl i Lp79
	saa 23
	swap cld sa dd
	ldt Lp106
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp98
	swap cld sa dd
	ldt Lp89
	ldx ,b -126
	stf ,x 6
	jpl i Lp107
	jpl i Lp79
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 3
	sta ,x 10
	jpl i Lp91
	jpl i Lp92
	saa 1
	jmp Lk6
Lp90:	.word Lt44
Lp91:	.word Lr22
Lp92:	.word _5ERET
Lp93:	.word Lt45
Lp94:	.word Lt46
Lp95:	.word Lv28
Lp96:	.word 1
	.word 1
Lp97:	.word _5MOVE
Lp98:	.word 255
Lp99:	.word _KSAY
Lp100:	.word Lv29
Lp101:	.word 256
Lp102:	.word _CMENC
Lp103:	.word Lt47
Lp104:	.word Lt48
Lp106:	.word Lt49
Lp107:	.word _CMNMLEN
Lk6:
	swap cld sa dd
	ldt Lp108
	ldx ,b -126
	stf ,x 6
	saa 63
	swap cld sa dd
	ldt Lp100
	stf ,x 9
	ldd Lp109
	jpl i Lp97
	jpl i Lp92
	lda Lp98
	swap cld sa dd
	ldt Lp112
	ldx ,b -126
	stf ,x 6
	lda i Lp113
	sta ,x 9
	saa 15
	swap cld sa dd
	ldt Lp95
	stf ,x 10
	stz ,x 13
	saa 63
	swap cld sa dd
	ldt Lp100
	stf ,x 14
	saa 2
	sta ,x 17
	lda Lp114
	sta ,x 18
	jpl i Lp102
	jpl i Lp92
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp116
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	saa 6
	sta ,x 10
	jpl i Lp91
	jpl i Lp92
	saa 23
	swap cld sa dd
	ldt Lp118
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp98
	swap cld sa dd
	ldt Lp112
	ldx ,b -126
	stf ,x 6
	jpl i Lp119
	jpl i Lp92
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda i Lp113
	sta ,x 10
	jpl i Lp91
	jpl i Lp92
	saa 23
	swap cld sa dd
	ldt Lp120
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp98
	swap cld sa dd
	ldt Lp112
	ldx ,b -126
	stf ,x 6
	jpl i Lp121
	jpl i Lp92
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 2
	sta ,x 10
	jpl i Lp91
	jpl i Lp92
	saa 23
	swap cld sa dd
	ldt Lp122
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp98
	swap cld sa dd
	ldt Lp112
	ldx ,b -126
	stf ,x 6
	jpl i Lp123
	jpl i Lp92
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 4
	sta ,x 10
	jpl i Lp117
	jpl i Lp111
	saa 4
	swap cld sa dd
	jmp Lk7
Lp108:	.word Lt50
Lp109:	.word 1
	.word 1
Lp111:	.word _5ERET
Lp112:	.word Lv27
Lp113:	.word _KDIRECT
Lp114:	.word 256
Lp116:	.word Lt51
Lp117:	.word Lr22
Lp118:	.word Lt52
Lp119:	.word _CMKIND
Lp120:	.word Lt53
Lp121:	.word _CMTXLEN
Lp122:	.word Lt54
Lp123:	.word _CMTXAT
Lk7:
	ldt Lp124
	ldx ,b -126
	stf ,x 6
	saa 15
	swap cld sa dd
	ldt Lp125
	stf ,x 9
	ldd Lp126
	jpl i Lp127
	jpl i Lp111
	lda Lp129
	swap cld sa dd
	ldt Lp112
	ldx ,b -126
	stf ,x 6
	lda i Lp130
	sta ,x 9
	saa 15
	swap cld sa dd
	ldt Lp125
	stf ,x 10
	saa 5
	sta ,x 13
	saa 63
	swap cld sa dd
	ldt Lp131
	stf ,x 14
	lda Lp132
	sta ,x 17
	saa 20
	sta ,x 18
	jpl i Lp133
	jpl i Lp111
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp134
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	saa 20
	sta ,x 10
	jpl i Lp117
	jpl i Lp111
	saa 23
	swap cld sa dd
	ldt Lp136
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp129
	swap cld sa dd
	ldt Lp112
	ldx ,b -126
	stf ,x 6
	jpl i Lp121
	jpl i Lp111
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 11
	sta ,x 10
	jpl i Lp117
	jpl i Lp111
	stz ,b -122
Ll11:
	lda ,b -122
	.word 0154760
	sat 26
	rdiv st
	copy sd da
	aaa 65
	ldx ,b -122
	ldt Lp138
	sbyt
	copy ad1 sx da
	sta ,b -122
	ldt Lp139
	skp dx eql st
	jmp Ll11
Ll12:
Ll9:
Ll10:
	lda Lp140
	swap cld sa dd
	ldt Lp141
	ldx ,b -126
	stf ,x 6
	lda i Lp130
	sta ,x 9
	saa 15
	swap cld sa dd
	ldt Lp125
	stf ,x 10
	saa 5
	sta ,x 13
	lda Lp142
	swap cld sa dd
	ldt Lp138
	stf ,x 14
	lda Lp143
	sta ,x 17
	lda Lp144
	sta ,x 18
	jpl i Lp133
	jpl i Lp111
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp145
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	lda Lp146
	sta ,x 10
	jpl i Lp117
	jpl i Lp128
	saa 23
	swap cld sa dd
	ldt Lp147
	jmp Lk8
Lp124:	.word Lt55
Lp125:	.word Lv28
Lp126:	.word 1
	.word 1
Lp127:	.word _5MOVE
Lp128:	.word _5ERET
Lp129:	.word 255
Lp130:	.word _KSAY
Lp131:	.word Lv29
Lp132:	.word 300
Lp133:	.word _CMENC
Lp134:	.word Lt56
Lp136:	.word Lt57
Lp138:	.word Lv31
Lp139:	.word 299
Lp140:	.word 511
Lp141:	.word Lv30
Lp142:	.word 319
Lp143:	.word 300
Lp144:	.word 512
Lp145:	.word Lt58
Lp146:	.word 309
Lp147:	.word Lt59
Lk8:
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp140
	swap cld sa dd
	ldt Lp141
	ldx ,b -126
	stf ,x 6
	jpl i Lp148
	jpl i Lp128
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp150
	sta ,x 10
	jpl i Lp151
	jpl i Lp128
	saa 23
	swap cld sa dd
	ldt Lp152
	ldx ,b -126
	stf ,x 6
	sax 7
	ldt Lp141
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp151
	jpl i Lp128
	saa 23
	swap cld sa dd
	ldt Lp153
	ldx ,b -126
	stf ,x 6
	sax 8
	ldt Lp141
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 44
	sta ,x 10
	jpl i Lp151
	jpl i Lp128
	saa 23
	swap cld sa dd
	ldt Lp154
	ldx ,b -126
	stf ,x 6
	ldx Lp155
	ldt Lp141
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 78
	sta ,x 10
	jpl i Lp151
	jpl i Lp128
	saa 15
	swap cld sa dd
	ldt Lp156
	ldx ,b -126
	stf ,x 6
	saa 63
	swap cld sa dd
	ldt Lp131
	stf ,x 9
	ldd Lp157
	jpl i Lp127
	jpl i Lp128
	lda Lp129
	swap cld sa dd
	ldt Lp159
	ldx ,b -126
	stf ,x 6
	lda i Lp130
	sta ,x 9
	saa 15
	swap cld sa dd
	ldt Lp125
	stf ,x 10
	saa 5
	sta ,x 13
	saa 63
	swap cld sa dd
	ldt Lp131
	stf ,x 14
	saa 5
	sta ,x 17
	lda Lp160
	sta ,x 18
	jpl i Lp133
	jpl i Lp128
	sta ,b -121
	lda Lp129
	swap cld sa dd
	ldt Lp159
	ldx ,b -126
	stf ,x 6
	lda i Lp130
	sta ,x 9
	saa 15
	swap cld sa dd
	ldt Lp162
	stf ,x 10
	saa 5
	sta ,x 13
	saa 63
	swap cld sa dd
	ldt Lp163
	stf ,x 14
	saa 5
	sta ,x 17
	saa 11
	sta ,x 18
	lda Lp164
	sta ,x 19
	jpl i Lp165
	jpl i Lp149
	sta ,b -120
	saa 23
	swap cld sa dd
	ldt Lp166
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	sta ,x 9
	jmp Lk9
Lp148:	.word _CMTXLEN
Lp149:	.word _5ERET
Lp150:	.word 300
Lp151:	.word Lr22
Lp152:	.word Lt60
Lp153:	.word Lt61
Lp154:	.word Lt62
Lp155:	.word 308
Lp156:	.word Lt63
Lp157:	.word 1
	.word 1
Lp159:	.word Lv27
Lp160:	.word 256
Lp162:	.word Lv28
Lp163:	.word Lv29
Lp164:	.word 256
Lp165:	.word _CMENCAT
Lp166:	.word Lt64
Lk9:
	saa 20
	sta ,x 10
	jpl i Lp151
	jpl i Lp149
	saa 23
	swap cld sa dd
	ldt Lp169
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp170
	swap cld sa dd
	ldt Lp159
	ldx ,b -126
	stf ,x 6
	jpl i Lp171
	jpl i Lp149
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda i Lp172
	sta ,x 10
	jpl i Lp151
	jpl i Lp149
	saa 23
	swap cld sa dd
	ldt Lp173
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp170
	swap cld sa dd
	ldt Lp159
	ldx ,b -126
	stf ,x 6
	jpl i Lp174
	jpl i Lp149
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp151
	jpl i Lp149
	saa 23
	swap cld sa dd
	ldt Lp175
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp170
	swap cld sa dd
	ldt Lp159
	ldx ,b -126
	stf ,x 6
	jpl i Lp148
	jpl i Lp149
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 11
	sta ,x 10
	jpl i Lp151
	jpl i Lp149
	lda Lp170
	swap cld sa dd
	ldt Lp159
	ldx ,b -126
	stf ,x 6
	jpl i Lp177
	jpl i Lp149
	sta ,b -120
	saa 23
	swap cld sa dd
	ldt Lp178
	ldx ,b -126
	stf ,x 6
	ldx ,b -120
	ldt Lp159
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 104
	sta ,x 10
	jpl i Lp151
	jpl i Lp149
	saa 23
	swap cld sa dd
	ldt Lp179
	ldx ,b -126
	stf ,x 6
	ldx ,b -120
	aax 10
	ldt Lp159
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 101
	sta ,x 10
	jpl i Lp167
	jpl i Lp168
	saa 5
	sax 0
	ldt Lp180
	sbyt
	saa 3
	sax 1
	ldt Lp180
	jmp Lk10
Lp167:	.word Lr22
Lp168:	.word _5ERET
Lp169:	.word Lt65
Lp170:	.word 255
Lp171:	.word _CMKIND
Lp172:	.word _KSAY
Lp173:	.word Lt66
Lp174:	.word _CMNMLEN
Lp175:	.word Lt67
Lp177:	.word _CMTXAT
Lp178:	.word Lt68
Lp179:	.word Lt69
Lp180:	.word Lv27
Lk10:
	sbyt
	saa 66
	sax 2
	ldt Lp180
	sbyt
	saa 79
	sax 3
	ldt Lp180
	sbyt
	saa 66
	sax 4
	ldt Lp180
	sbyt
	sax 5
	ldt Lp180
	saa 0
	sbyt
	saa 7
	sax 6
	ldt Lp180
	sbyt
	saa 104
	sax 7
	ldt Lp180
	sbyt
	saa 101
	sax 8
	ldt Lp180
	sbyt
	saa 121
	sax 9
	ldt Lp180
	sbyt
	saa 32
	sax 10
	ldt Lp180
	sbyt
	saa 121
	sax 11
	ldt Lp180
	sbyt
	saa 111
	sax 12
	ldt Lp180
	sbyt
	saa 117
	sax 13
	ldt Lp180
	sbyt
	saa 23
	swap cld sa dd
	ldt Lp181
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp170
	swap cld sa dd
	ldt Lp180
	ldx ,b -126
	stf ,x 6
	jpl i Lp171
	jpl i Lp168
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp167
	jpl i Lp168
	saa 23
	swap cld sa dd
	ldt Lp185
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp170
	swap cld sa dd
	ldt Lp180
	ldx ,b -126
	stf ,x 6
	jpl i Lp174
	jpl i Lp168
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 3
	sta ,x 10
	jpl i Lp167
	jpl i Lp168
	saa 23
	swap cld sa dd
	ldt Lp187
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp170
	swap cld sa dd
	ldt Lp180
	ldx ,b -126
	stf ,x 6
	jpl i Lp188
	jpl i Lp168
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 7
	sta ,x 10
	jpl i Lp184
	jpl i Lp183
	saa 23
	swap cld sa dd
	ldt Lp189
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp190
	swap cld sa dd
	ldt Lp191
	ldx ,b -126
	stf ,x 6
	jpl i Lp192
	jpl i Lp183
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 7
	sta ,x 10
	jpl i Lp184
	jpl i Lp183
	lda Lp190
	swap cld sa dd
	ldt Lp191
	ldx ,b -126
	stf ,x 6
	jpl i Lp192
	jpl i Lp183
	sta ,b -120
	saa 23
	swap cld sa dd
	ldt Lp193
	ldx ,b -126
	stf ,x 6
	ldx ,b -120
	ldt Lp191
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 104
	sta ,x 10
	jmp Lk11
Lp181:	.word Lt70
Lp183:	.word _5ERET
Lp184:	.word Lr22
Lp185:	.word Lt71
Lp187:	.word Lt72
Lp188:	.word _CMTXLEN
Lp189:	.word Lt73
Lp190:	.word 255
Lp191:	.word Lv27
Lp192:	.word _CMTXAT
Lp193:	.word Lt74
Lk11:
	jpl i Lp184
	jpl i Lp183
	saa 23
	swap cld sa dd
	ldt Lp196
	ldx ,b -126
	stf ,x 6
	ldx ,b -120
	aax 6
	ldt Lp191
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 117
	sta ,x 10
	jpl i Lp184
	jpl i Lp183
	saa 9
	sax 0
	ldt Lp191
	sbyt
	sax 1
	ldt Lp191
	saa 0
	sbyt
	sax 2
	ldt Lp191
	saa 0
	sbyt
	saa 2
	sax 3
	ldt Lp191
	sbyt
	saa 104
	sax 4
	ldt Lp191
	sbyt
	saa 105
	sax 5
	ldt Lp191
	sbyt
	saa 23
	swap cld sa dd
	ldt Lp197
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp190
	swap cld sa dd
	ldt Lp191
	ldx ,b -126
	stf ,x 6
	jpl i Lp198
	jpl i Lp183
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp184
	jpl i Lp183
	saa 23
	swap cld sa dd
	ldt Lp199
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp190
	swap cld sa dd
	ldt Lp191
	ldx ,b -126
	stf ,x 6
	jpl i Lp192
	jpl i Lp183
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 4
	sta ,x 10
	jpl i Lp184
	jpl i Lp183
	saa 23
	swap cld sa dd
	ldt Lp201
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp190
	swap cld sa dd
	ldt Lp191
	ldx ,b -126
	stf ,x 6
	jpl i Lp188
	jpl i Lp183
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 2
	sta ,x 10
	jpl i Lp184
	jpl i Lp183
	saa 5
	sax 0
	ldt Lp191
	sbyt
	saa 16
	sax 1
	jmp Lk12
Lp196:	.word Lt75
Lp197:	.word Lt76
Lp198:	.word _CMNMLEN
Lp199:	.word Lt77
Lp201:	.word Lt78
Lk12:
	ldt Lp203
	sbyt
	sax 18
	ldt Lp203
	saa 0
	sbyt
	saa 1
	sax 19
	ldt Lp203
	sbyt
	saa 88
	sax 20
	ldt Lp203
	sbyt
	saa 23
	swap cld sa dd
	ldt Lp204
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp205
	swap cld sa dd
	ldt Lp203
	ldx ,b -126
	stf ,x 6
	jpl i Lp198
	jpl i Lp207
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 16
	sta ,x 10
	jpl i Lp208
	jpl i Lp207
	saa 23
	swap cld sa dd
	ldt Lp209
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp205
	swap cld sa dd
	ldt Lp203
	ldx ,b -126
	stf ,x 6
	jpl i Lp210
	jpl i Lp207
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 20
	sta ,x 10
	jpl i Lp208
	jpl i Lp207
	saa 23
	swap cld sa dd
	ldt Lp211
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp205
	swap cld sa dd
	ldt Lp203
	ldx ,b -126
	stf ,x 6
	jpl i Lp212
	jpl i Lp207
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp208
	jpl i Lp207
	lda Lp205
	swap cld sa dd
	ldt Lp203
	ldx ,b -126
	stf ,x 6
	jpl i Lp210
	jpl i Lp207
	sta ,b -120
	saa 23
	swap cld sa dd
	ldt Lp213
	ldx ,b -126
	stf ,x 6
	ldx ,b -120
	ldt Lp203
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 88
	sta ,x 10
	jpl i Lp208
	jpl i Lp207
	saa 4
	swap cld sa dd
	ldt Lp214
	ldx ,b -126
	stf ,x 6
	saa 15
	swap cld sa dd
	ldt Lp215
	stf ,x 9
	ldd Lp216
	jmp Lk13
Lp203:	.word Lv27
Lp204:	.word Lt79
Lp205:	.word 255
Lp207:	.word _5ERET
Lp208:	.word Lr22
Lp209:	.word Lt80
Lp210:	.word _CMTXAT
Lp211:	.word Lt81
Lp212:	.word _CMTXLEN
Lp213:	.word Lt82
Lp214:	.word Lt83
Lp215:	.word Lv28
Lp216:	.word 1
	.word 1
Lk13:
	jpl i Lp217
	jpl i Lp207
	saa 4
	swap cld sa dd
	ldt Lp219
	ldx ,b -126
	stf ,x 6
	saa 63
	swap cld sa dd
	ldt Lp220
	stf ,x 9
	ldd Lp221
	jpl i Lp217
	jpl i Lp207
	lda Lp205
	swap cld sa dd
	ldt Lp203
	ldx ,b -126
	stf ,x 6
	lda i Lp222
	sta ,x 9
	saa 15
	swap cld sa dd
	ldt Lp215
	stf ,x 10
	saa 5
	sta ,x 13
	saa 63
	swap cld sa dd
	ldt Lp220
	stf ,x 14
	saa 5
	sta ,x 17
	lda Lp223
	sta ,x 18
	jpl i Lp224
	jpl i Lp207
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp225
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp205
	swap cld sa dd
	ldt Lp203
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	jpl i Lp226
	jpl i Lp207
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp208
	jpl i Lp207
	saa 23
	swap cld sa dd
	ldt Lp228
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp205
	swap cld sa dd
	ldt Lp203
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	jpl i Lp229
	jpl i Lp207
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp230
	jpl i Lp207
	saa 23
	swap cld sa dd
	ldt Lp231
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp205
	swap cld sa dd
	ldt Lp203
	ldx ,b -126
	stf ,x 6
	saa 8
	sta ,x 9
	jpl i Lp226
	jpl i Lp207
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa -1
	sta ,x 10
	jpl i Lp227
	jpl i Lp218
	saa 23
	swap cld sa dd
	jmp Lk14
Lp217:	.word _5MOVE
Lp218:	.word _5ERET
Lp219:	.word Lt84
Lp220:	.word Lv29
Lp221:	.word 1
	.word 1
Lp222:	.word _KSAY
Lp223:	.word 256
Lp224:	.word _CMENC
Lp225:	.word Lt85
Lp226:	.word _CMLENN
Lp227:	.word Lr22
Lp228:	.word Lt86
Lp229:	.word _CMSANE
Lp230:	.word Lr23
Lp231:	.word Lt87
Lk14:
	ldt Lp232
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp233
	swap cld sa dd
	ldt Lp234
	ldx ,b -126
	stf ,x 6
	saa 8
	sta ,x 9
	jpl i Lp229
	jpl i Lp218
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp230
	jpl i Lp218
	saa 23
	swap cld sa dd
	ldt Lp238
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp233
	swap cld sa dd
	ldt Lp234
	ldx ,b -126
	stf ,x 6
	saa 9
	sta ,x 9
	jpl i Lp226
	jpl i Lp218
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp227
	jpl i Lp218
	saa 23
	swap cld sa dd
	ldt Lp241
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp233
	swap cld sa dd
	ldt Lp234
	ldx ,b -126
	stf ,x 6
	saa 9
	sta ,x 9
	jpl i Lp229
	jpl i Lp218
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp230
	jpl i Lp218
	saa 23
	swap cld sa dd
	ldt Lp242
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp233
	swap cld sa dd
	ldt Lp234
	ldx ,b -126
	stf ,x 6
	stz ,x 9
	jpl i Lp226
	jpl i Lp218
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa -1
	sta ,x 10
	jpl i Lp227
	jpl i Lp218
	saa 23
	swap cld sa dd
	ldt Lp243
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp233
	swap cld sa dd
	ldt Lp234
	ldx ,b -126
	stf ,x 6
	stz ,x 9
	jmp Lk15
Lp232:	.word Lt88
Lp233:	.word 255
Lp234:	.word Lv27
Lp238:	.word Lt89
Lp241:	.word Lt90
Lp242:	.word Lt91
Lp243:	.word Lt92
Lk15:
	jpl i Lp244
	jpl i Lp245
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp246
	jpl i Lp245
	saa 23
	swap cld sa dd
	ldt Lp247
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp233
	swap cld sa dd
	ldt Lp234
	ldx ,b -126
	stf ,x 6
	saa 1
	sta ,x 9
	jpl i Lp244
	jpl i Lp245
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp246
	jpl i Lp245
	saa 23
	swap cld sa dd
	ldt Lp248
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp233
	swap cld sa dd
	ldt Lp234
	ldx ,b -126
	stf ,x 6
	saa 6
	sta ,x 9
	jpl i Lp244
	jpl i Lp245
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp246
	jpl i Lp245
	stz ,b -122
Ll15:
	saa 88
	ldx ,b -122
	ldt Lp249
	sbyt
	copy ad1 sx da
	sta ,b -122
	ldt Lp250
	skp dx eql st
	jmp Ll15
Ll16:
Ll13:
Ll14:
	lda Lp233
	swap cld sa dd
	ldt Lp234
	ldx ,b -126
	stf ,x 6
	lda i Lp251
	sta ,x 9
	lda Lp252
	swap cld sa dd
	ldt Lp249
	stf ,x 10
	lda Lp253
	sta ,x 13
	saa 63
	swap cld sa dd
	ldt Lp254
	stf ,x 14
	saa 5
	sta ,x 17
	lda Lp255
	sta ,x 18
	jpl i Lp256
	jpl i Lp245
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp257
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp233
	swap cld sa dd
	ldt Lp234
	ldx ,b -126
	stf ,x 6
	jpl i Lp258
	jpl i Lp245
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp259
	sta ,x 10
	jmp Lk16
Lp244:	.word _CMSANE
Lp245:	.word _5ERET
Lp246:	.word Lr23
Lp247:	.word Lt93
Lp248:	.word Lt94
Lp249:	.word Lv32
Lp250:	.word 255
Lp251:	.word _KSAY
Lp252:	.word 255
Lp253:	.word 255
Lp254:	.word Lv29
Lp255:	.word 256
Lp256:	.word _CMENC
Lp257:	.word Lt95
Lp258:	.word _CMNMLEN
Lp259:	.word 252
Lk16:
	jpl i Lp260
	jpl i Lp245
	saa 23
	swap cld sa dd
	ldt Lp262
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	lda Lp263
	sta ,x 10
	jpl i Lp260
	jpl i Lp245
	saa 23
	swap cld sa dd
	ldt Lp264
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp265
	swap cld sa dd
	ldt Lp266
	ldx ,b -126
	stf ,x 6
	jpl i Lp267
	jpl i Lp245
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp268
	sta ,x 10
	jpl i Lp260
	jpl i Lp245
	lda Lp265
	swap cld sa dd
	ldt Lp266
	ldx ,b -126
	stf ,x 6
	lda i Lp251
	sta ,x 9
	lda Lp252
	swap cld sa dd
	ldt Lp249
	stf ,x 10
	lda Lp269
	sta ,x 13
	saa 63
	swap cld sa dd
	ldt Lp254
	stf ,x 14
	stz ,x 17
	saa 5
	sta ,x 18
	lda Lp270
	sta ,x 19
	jpl i Lp271
	jpl i Lp245
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp272
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp265
	swap cld sa dd
	ldt Lp266
	ldx ,b -126
	stf ,x 6
	jpl i Lp258
	jpl i Lp245
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp274
	sta ,x 10
	jpl i Lp260
	jpl i Lp245
	saa 23
	swap cld sa dd
	ldt Lp275
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	lda Lp276
	sta ,x 10
	jpl i Lp260
	jpl i Lp245
	lda Lp265
	swap cld sa dd
	ldt Lp266
	ldx ,b -126
	stf ,x 6
	lda i Lp251
	sta ,x 9
	lda Lp252
	swap cld sa dd
	ldt Lp249
	stf ,x 10
	saa 16
	sta ,x 13
	saa 63
	swap cld sa dd
	ldt Lp254
	stf ,x 14
	saa 5
	sta ,x 17
	lda Lp277
	sta ,x 18
	jmp Lk17
Lp260:	.word Lr22
Lp262:	.word Lt96
Lp263:	.word 256
Lp264:	.word Lt97
Lp265:	.word 255
Lp266:	.word Lv27
Lp267:	.word _CMTXAT
Lp268:	.word 256
Lp269:	.word 255
Lp270:	.word 256
Lp271:	.word _CMENCAT
Lp272:	.word Lt98
Lp274:	.word 252
Lp275:	.word Lt99
Lp276:	.word 256
Lp277:	.word 256
Lk17:
	jpl i Lp278
	jpl i Lp279
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp280
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp265
	swap cld sa dd
	ldt Lp266
	ldx ,b -126
	stf ,x 6
	jpl i Lp281
	jpl i Lp279
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 16
	sta ,x 10
	jpl i Lp260
	jpl i Lp279
	saa 23
	swap cld sa dd
	ldt Lp283
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	saa 25
	sta ,x 10
	jpl i Lp260
	jpl i Lp279
	saa 23
	swap cld sa dd
	ldt Lp284
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp265
	swap cld sa dd
	ldt Lp266
	ldx ,b -126
	stf ,x 6
	jpl i Lp285
	jpl i Lp279
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp286
	sta ,x 10
	jpl i Lp260
	jpl i Lp279
	saa 23
	swap cld sa dd
	ldt Lp287
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 15
	swap cld sa dd
	ldt Lp288
	ldx ,b -126
	stf ,x 6
	jpl i Lp285
	jpl i Lp279
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 15
	sta ,x 10
	jpl i Lp260
	jpl i Lp279
	saa 23
	swap cld sa dd
	ldt Lp289
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 9
	swap cld sa dd
	ldt Lp290
	stf ,b -118
	ldf ,b -118
	ldx ,b -126
	stf ,x 6
	jpl i Lp285
	jpl i Lp279
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 9
	sta ,x 10
	jpl i Lp282
	jpl i Lp279
	saa 23
	swap cld sa dd
	ldt Lp291
	ldx ,b -126
	jmp Lk18
Lp278:	.word _CMENC
Lp279:	.word _5ERET
Lp280:	.word Lt100
Lp281:	.word _CMNMLEN
Lp282:	.word Lr22
Lp283:	.word Lt101
Lp284:	.word Lt102
Lp285:	.word Lr24
Lp286:	.word 255
Lp287:	.word Lt103
Lp288:	.word Lv28
Lp289:	.word Lt104
Lp290:	.word Lv29
Lp291:	.word Lt105
Lk18:
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 3
	swap cld sa dd
	ldt Lp292
	ldx ,b -126
	stf ,x 6
	jpl i Lp285
	jpl i Lp279
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	aaa 1
	ldx ,b -126
	sta ,x 9
	saa 4
	sta ,x 10
	jpl i Lp282
	jpl i Lp279
	saa 23
	swap cld sa dd
	ldt Lp296
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 10
	swap cld sa dd
	ldt Lp297
	ldx ,b -126
	stf ,x 6
	jpl i Lp285
	jpl i Lp279
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	aaa 1
	ldx ,b -126
	sta ,x 9
	saa 11
	sta ,x 10
	jpl i Lp282
	jpl i Lp279
	saa 23
	swap cld sa dd
	ldt Lp298
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 12
	swap cld sa dd
	ldt Lp299
	ldx ,b -126
	stf ,x 6
	jpl i Lp285
	jpl i Lp279
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	aaa 1
	ldx ,b -126
	sta ,x 9
	saa 13
	sta ,x 10
	jpl i Lp282
	jpl i Lp279
	lda Lp300
	sta ,b -120
	stz ,b -122
	copy sa dt
	lda ,b -122
	skp dt gre sa
	jmp Ll20
Ll19:
	lda i Lp302
	sax 0
	ldt Lp303
	sbyt
	lda ,b -122
	sax 1
	ldt Lp303
	sbyt
	saa 2
	add ,b -122
	sta ,b -119
	saa 1
	ldx ,b -119
	ldt Lp303
	sbyt
	saa 2
	add ,b -122
	aaa 1
	sta ,b -119
	saa 44
	ldx ,b -119
	ldt Lp303
	sbyt
	lda Lp304
	swap cld sa dd
	ldt Lp303
	ldx ,b -126
	stf ,x 6
	jpl i Lp305
	jpl i Lp279
	sta ,b -119
	saa 2
	add ,b -122
	aaa 2
	copy sa dt
	lda ,b -119
	skp da ueq st
	jmp Ll22
	saa 23
	swap cld sa dd
	ldt Lp307
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	jmp Lk19
Lp292:	.word Lv37
Lp296:	.word Lt106
Lp297:	.word Lv38
Lp298:	.word Lt107
Lp299:	.word Lv39
Lp300:	.word 252
Lp302:	.word _KSAID
Lp303:	.word Lv27
Lp304:	.word 255
Lp305:	.word _CMTXAT
Lp307:	.word Lt108
Lk19:
	lda Lp304
	swap cld sa dd
	ldt Lp303
	ldx ,b -126
	stf ,x 6
	jpl i Lp305
	jpl i Lp309
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 2
	add ,b -122
	aaa 2
	sta ,x 10
	jpl i Lp310
	jpl i Lp309
Ll22:
Ll21:
	lda Lp304
	swap cld sa dd
	ldt Lp303
	ldx ,b -126
	stf ,x 6
	jpl i Lp311
	jpl i Lp309
	ldt Lp312
	skp da ueq st
	jmp Ll24
	saa 23
	swap cld sa dd
	ldt Lp314
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp304
	swap cld sa dd
	ldt Lp303
	ldx ,b -126
	stf ,x 6
	jpl i Lp311
	jpl i Lp309
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp315
	sta ,x 10
	jpl i Lp310
	jpl i Lp309
Ll24:
Ll23:
	ldx ,b -122
	copy ad1 sx da
	sta ,b -122
	ldt ,b -120
	skp dx eql st
	jmp Ll19
Ll20:
Ll17:
Ll18:
	saa 23
	swap cld sa dd
	ldt Lp316
	ldx ,b -126
	stf ,x 6
	lda ,b -120
	aaa 1
	sta ,x 9
	lda Lp317
	sta ,x 10
	jpl i Lp310
	jpl i Lp309
	saa 23
	swap cld sa dd
	ldt Lp318
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda i Lp319
	ldx ,b -126
	sta ,x 6
	jpl i Lp320
	jpl i Lp309
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp310
	jpl i Lp309
	saa 23
	swap cld sa dd
	ldt Lp321
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda i Lp322
	ldx ,b -126
	sta ,x 6
	jpl i Lp320
	jpl i Lp309
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp310
	jpl i Lp309
	saa 23
	swap cld sa dd
	ldt Lp323
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda i Lp324
	jmp Lk20
Lp309:	.word _5ERET
Lp310:	.word Lr22
Lp311:	.word _CMTXLEN
Lp312:	.word 300
Lp314:	.word Lt109
Lp315:	.word 300
Lp316:	.word Lt110
Lp317:	.word 253
Lp318:	.word Lt111
Lp319:	.word _KTRKSAI
Lp320:	.word _TRHLEN
Lp321:	.word Lt112
Lp322:	.word _KSAY
Lp323:	.word Lt113
Lp324:	.word _KTRKRLY
Lk20:
	ldx ,b -126
	sta ,x 6
	jpl i Lp320
	jpl i Lp309
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 4
	sta ,x 10
	jpl i Lp310
	jpl i Lp309
	saa 23
	swap cld sa dd
	ldt Lp328
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda i Lp329
	ldx ,b -126
	sta ,x 6
	jpl i Lp320
	jpl i Lp309
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 6
	sta ,x 10
	jpl i Lp310
	jpl i Lp309
	saa 23
	swap cld sa dd
	ldt Lp330
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda i Lp331
	ldx ,b -126
	sta ,x 6
	jpl i Lp320
	jpl i Lp309
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 6
	sta ,x 10
	jpl i Lp310
	jpl i Lp309
	saa 23
	swap cld sa dd
	ldt Lp332
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda i Lp333
	ldx ,b -126
	sta ,x 6
	jpl i Lp320
	jpl i Lp309
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 6
	sta ,x 10
	jpl i Lp310
	jpl i Lp309
	saa 23
	swap cld sa dd
	ldt Lp334
	ldx ,b -126
	stf ,x 6
	lda i Lp333
	sta ,x 9
	saa 55
	sta ,x 10
	jpl i Lp310
	jpl i Lp309
	saa 23
	swap cld sa dd
	ldt Lp335
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda i Lp336
	ldx ,b -126
	sta ,x 6
	jpl i Lp320
	jpl i Lp309
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 8
	sta ,x 10
	jpl i Lp327
	jpl i Lp326
	lda i Lp336
	sax 0
	ldt Lp337
	sbyt
	jmp Lk21
Lp326:	.word _5ERET
Lp327:	.word Lr22
Lp328:	.word Lt114
Lp329:	.word _KTRKRLI
Lp330:	.word Lt115
Lp331:	.word _KTRKDIR
Lp332:	.word Lt116
Lp333:	.word _KTRKDBA
Lp334:	.word Lt117
Lp335:	.word Lt118
Lp336:	.word _KHIST
Lp337:	.word Lv27
Lk21:
	saa 5
	sax 1
	ldt Lp337
	sbyt
	saa 24
	sax 2
	ldt Lp337
	sbyt
	saa 13
	sax 3
	ldt Lp337
	sbyt
	saa 27
	sax 4
	ldt Lp337
	sbyt
	saa 8
	sax 5
	ldt Lp337
	sbyt
	saa 7
	sax 6
	ldt Lp337
	sbyt
	lda Lp338
	sax 7
	ldt Lp337
	sbyt
	saa 23
	swap cld sa dd
	ldt Lp339
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp340
	swap cld sa dd
	ldt Lp337
	ldx ,b -126
	stf ,x 6
	jpl i Lp341
	jpl i Lp326
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp327
	jpl i Lp326
	saa 23
	swap cld sa dd
	ldt Lp344
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp340
	swap cld sa dd
	ldt Lp337
	ldx ,b -126
	stf ,x 6
	jpl i Lp345
	jpl i Lp326
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 24
	sta ,x 10
	jpl i Lp327
	jpl i Lp326
	saa 23
	swap cld sa dd
	ldt Lp346
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp340
	swap cld sa dd
	ldt Lp337
	ldx ,b -126
	stf ,x 6
	jpl i Lp347
	jpl i Lp326
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 13
	sta ,x 10
	jpl i Lp327
	jpl i Lp326
	saa 23
	swap cld sa dd
	ldt Lp348
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp340
	swap cld sa dd
	ldt Lp337
	ldx ,b -126
	stf ,x 6
	jpl i Lp349
	jpl i Lp342
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 27
	sta ,x 10
	jpl i Lp343
	jpl i Lp342
	saa 23
	swap cld sa dd
	ldt Lp350
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp340
	swap cld sa dd
	ldt Lp351
	ldx ,b -126
	stf ,x 6
	jpl i Lp352
	jpl i Lp342
	sta ,b -119
	jmp Lk22
Lp338:	.word 206
Lp339:	.word Lt119
Lp340:	.word 255
Lp341:	.word _HSSEC
Lp342:	.word _5ERET
Lp343:	.word Lr22
Lp344:	.word Lt120
Lp345:	.word _HSMIN
Lp346:	.word Lt121
Lp347:	.word _HSHOUR
Lp348:	.word Lt122
Lp349:	.word _HSDAY
Lp350:	.word Lt123
Lp351:	.word Lv27
Lp352:	.word _HSMON
Lk22:
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 8
	sta ,x 10
	jpl i Lp343
	jpl i Lp342
	saa 23
	swap cld sa dd
	ldt Lp355
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp340
	swap cld sa dd
	ldt Lp351
	ldx ,b -126
	stf ,x 6
	jpl i Lp356
	jpl i Lp342
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp357
	sta ,x 10
	jpl i Lp343
	jpl i Lp342
	sax 1
	ldt Lp351
	saa 0
	sbyt
	sax 2
	ldt Lp351
	saa 0
	sbyt
	sax 3
	ldt Lp351
	saa 0
	sbyt
	sax 6
	ldt Lp351
	saa 0
	sbyt
	sax 7
	ldt Lp351
	saa 0
	sbyt
	saa 23
	swap cld sa dd
	ldt Lp358
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp340
	swap cld sa dd
	ldt Lp351
	ldx ,b -126
	stf ,x 6
	jpl i Lp356
	jpl i Lp342
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp343
	jpl i Lp342
	saa 23
	swap cld sa dd
	ldt Lp359
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp340
	swap cld sa dd
	ldt Lp351
	ldx ,b -126
	stf ,x 6
	jpl i Lp347
	jpl i Lp342
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp343
	jpl i Lp342
	lda i Lp361
	sax 0
	ldt Lp351
	sbyt
	saa 1
	sax 1
	ldt Lp351
	sbyt
	saa 2
	sax 2
	ldt Lp351
	sbyt
	saa 3
	sax 3
	ldt Lp351
	sbyt
	saa 4
	sax 4
	ldt Lp351
	sbyt
	saa 65
	sax 5
	ldt Lp362
	sbyt
	saa 78
	sax 6
	jmp Lk23
Lp355:	.word Lt124
Lp356:	.word _HSYEAR
Lp357:	.word 1998
Lp358:	.word Lt125
Lp359:	.word Lt126
Lp361:	.word _KTRKRLY
Lp362:	.word Lv27
Lk23:
	ldt Lp362
	sbyt
	saa 78
	sax 7
	ldt Lp362
	sbyt
	saa 65
	sax 8
	ldt Lp362
	sbyt
	sax 9
	ldt Lp362
	saa 0
	sbyt
	saa 2
	sax 10
	ldt Lp362
	sbyt
	saa 104
	sax 11
	ldt Lp362
	sbyt
	saa 105
	sax 12
	ldt Lp362
	sbyt
	saa 23
	swap cld sa dd
	ldt Lp363
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp364
	swap cld sa dd
	ldt Lp362
	ldx ,b -126
	stf ,x 6
	jpl i Lp365
	jpl i Lp366
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp367
	sta ,x 10
	jpl i Lp368
	jpl i Lp366
	saa 23
	swap cld sa dd
	ldt Lp369
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp364
	swap cld sa dd
	ldt Lp362
	ldx ,b -126
	stf ,x 6
	jpl i Lp370
	jpl i Lp366
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 3
	sta ,x 10
	jpl i Lp368
	jpl i Lp366
	lda Lp364
	swap cld sa dd
	ldt Lp362
	ldx ,b -126
	stf ,x 6
	saa 13
	sta ,x 9
	lda i Lp361
	sta ,x 10
	jpl i Lp371
	jpl i Lp366
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp372
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	saa 10
	sta ,x 10
	jpl i Lp368
	jpl i Lp366
	saa 23
	swap cld sa dd
	ldt Lp373
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp364
	swap cld sa dd
	ldt Lp362
	ldx ,b -126
	stf ,x 6
	jpl i Lp374
	jpl i Lp366
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda i Lp361
	sta ,x 10
	jpl i Lp368
	jpl i Lp366
	saa 23
	swap cld sa dd
	ldt Lp375
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp364
	swap cld sa dd
	ldt Lp376
	ldx ,b -126
	stf ,x 6
	jpl i Lp377
	jpl i Lp366
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 4
	sta ,x 10
	jmp Lk24
Lp363:	.word Lt127
Lp364:	.word 255
Lp365:	.word _TRORIG
Lp366:	.word _5ERET
Lp367:	.word 258
Lp368:	.word Lr22
Lp369:	.word Lt128
Lp370:	.word _TRHOPS
Lp371:	.word _TRSTRIP
Lp372:	.word Lt129
Lp373:	.word Lt130
Lp374:	.word _CMKIND
Lp375:	.word Lt131
Lp376:	.word Lv27
Lp377:	.word _CMNMLEN
Lk24:
	jpl i Lp368
	jpl i Lp366
	saa 23
	swap cld sa dd
	ldt Lp380
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp364
	swap cld sa dd
	ldt Lp376
	ldx ,b -126
	stf ,x 6
	jpl i Lp381
	jpl i Lp366
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 2
	sta ,x 10
	jpl i Lp368
	jpl i Lp366
	saa 23
	swap cld sa dd
	ldt Lp382
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp364
	swap cld sa dd
	ldt Lp376
	ldx ,b -126
	stf ,x 6
	jpl i Lp383
	jpl i Lp366
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 8
	sta ,x 10
	jpl i Lp368
	jpl i Lp366
	saa 23
	swap cld sa dd
	ldt Lp384
	ldx ,b -126
	stf ,x 6
	sax 2
	ldt Lp376
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 65
	sta ,x 10
	jpl i Lp368
	jpl i Lp366
	saa 23
	swap cld sa dd
	ldt Lp385
	ldx ,b -126
	stf ,x 6
	sax 8
	ldt Lp376
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 104
	sta ,x 10
	jpl i Lp368
	jpl i Lp366
	lda i Lp386
	sax 0
	ldt Lp376
	sbyt
	saa 1
	sax 1
	ldt Lp376
	sbyt
	saa 2
	sax 2
	ldt Lp376
	sbyt
	saa 3
	sax 3
	ldt Lp376
	sbyt
	saa 1
	sax 4
	ldt Lp376
	sbyt
	saa 44
	sax 5
	ldt Lp376
	sbyt
	saa 4
	sax 6
	ldt Lp376
	sbyt
	saa 65
	sax 7
	ldt Lp376
	sbyt
	saa 78
	sax 8
	ldt Lp376
	sbyt
	saa 78
	sax 9
	ldt Lp376
	sbyt
	saa 65
	sax 10
	jmp Lk25
Lp380:	.word Lt132
Lp381:	.word _CMTXLEN
Lp382:	.word Lt133
Lp383:	.word _CMTXAT
Lp384:	.word Lt134
Lp385:	.word Lt135
Lp386:	.word _KTRKRLI
Lk25:
	ldt Lp387
	sbyt
	sax 11
	ldt Lp387
	saa 0
	sbyt
	saa 2
	sax 12
	ldt Lp387
	sbyt
	saa 104
	sax 13
	ldt Lp387
	sbyt
	saa 105
	sax 14
	ldt Lp387
	sbyt
	saa 23
	swap cld sa dd
	ldt Lp388
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp389
	swap cld sa dd
	ldt Lp387
	ldx ,b -126
	stf ,x 6
	jpl i Lp390
	jpl i Lp391
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp392
	sta ,x 10
	jpl i Lp393
	jpl i Lp391
	saa 23
	swap cld sa dd
	ldt Lp394
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp389
	swap cld sa dd
	ldt Lp387
	ldx ,b -126
	stf ,x 6
	jpl i Lp395
	jpl i Lp391
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp396
	sta ,x 10
	jpl i Lp393
	jpl i Lp391
	lda Lp389
	swap cld sa dd
	ldt Lp387
	ldx ,b -126
	stf ,x 6
	saa 15
	sta ,x 9
	lda i Lp386
	sta ,x 10
	jpl i Lp397
	jpl i Lp391
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp398
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	saa 10
	sta ,x 10
	jpl i Lp393
	jpl i Lp391
	saa 23
	swap cld sa dd
	ldt Lp399
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp389
	swap cld sa dd
	ldt Lp387
	ldx ,b -126
	stf ,x 6
	jpl i Lp400
	jpl i Lp391
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 4
	sta ,x 10
	jpl i Lp393
	jpl i Lp391
	saa 23
	swap cld sa dd
	ldt Lp401
	ldx ,b -126
	stf ,x 6
	jmp Lk26
Lp387:	.word Lv27
Lp388:	.word Lt136
Lp389:	.word 255
Lp390:	.word _TRID
Lp391:	.word _5ERET
Lp392:	.word 300
Lp393:	.word Lr22
Lp394:	.word Lt137
Lp395:	.word _TRORIG
Lp396:	.word 258
Lp397:	.word _TRSTRIP
Lp398:	.word Lt138
Lp399:	.word Lt139
Lp400:	.word _CMNMLEN
Lp401:	.word Lt140
Lk26:
	sax 8
	ldt Lp387
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 104
	sta ,x 10
	jpl i Lp393
	jpl i Lp391
	lda i Lp404
	sax 0
	ldt Lp387
	sbyt
	saa 23
	swap cld sa dd
	ldt Lp405
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp389
	swap cld sa dd
	ldt Lp387
	ldx ,b -126
	stf ,x 6
	saa 4
	sta ,x 9
	lda i Lp404
	sta ,x 10
	jpl i Lp397
	jpl i Lp391
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa -1
	sta ,x 10
	jpl i Lp393
	jpl i Lp391
	saa 23
	swap cld sa dd
	ldt Lp407
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp389
	swap cld sa dd
	ldt Lp387
	ldx ,b -126
	stf ,x 6
	saa 3
	sta ,x 9
	lda i Lp404
	sta ,x 10
	jpl i Lp397
	jpl i Lp391
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa -1
	sta ,x 10
	jpl i Lp393
	jpl i Lp391
	saa 23
	swap cld sa dd
	ldt Lp408
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp389
	swap cld sa dd
	ldt Lp387
	ldx ,b -126
	stf ,x 6
	saa 5
	sta ,x 9
	lda i Lp404
	sta ,x 10
	jpl i Lp397
	jpl i Lp391
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 2
	sta ,x 10
	jpl i Lp393
	jpl i Lp391
	lda i Lp409
	sax 0
	ldt Lp387
	sbyt
	saa 23
	swap cld sa dd
	ldt Lp410
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp411
	swap cld sa dd
	ldt Lp412
	ldx ,b -126
	stf ,x 6
	saa 6
	sta ,x 9
	lda i Lp409
	sta ,x 10
	jpl i Lp406
	jpl i Lp403
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	jmp Lk27
Lp403:	.word _5ERET
Lp404:	.word _KTRKRLY
Lp405:	.word Lt141
Lp406:	.word _TRSTRIP
Lp407:	.word Lt142
Lp408:	.word Lt143
Lp409:	.word _KTRKRLI
Lp410:	.word Lt144
Lp411:	.word 255
Lp412:	.word Lv27
Lk27:
	ldx ,b -126
	sta ,x 9
	saa -1
	sta ,x 10
	jpl i Lp413
	jpl i Lp403
	saa 23
	swap cld sa dd
	ldt Lp415
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp411
	swap cld sa dd
	ldt Lp412
	ldx ,b -126
	stf ,x 6
	saa 5
	sta ,x 9
	lda i Lp409
	sta ,x 10
	jpl i Lp406
	jpl i Lp403
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa -1
	sta ,x 10
	jpl i Lp413
	jpl i Lp403
	saa 23
	swap cld sa dd
	ldt Lp417
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp411
	swap cld sa dd
	ldt Lp412
	ldx ,b -126
	stf ,x 6
	saa 7
	sta ,x 9
	lda i Lp409
	sta ,x 10
	jpl i Lp406
	jpl i Lp403
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 2
	sta ,x 10
	jpl i Lp413
	jpl i Lp403
	saa 24
	swap cld sa dd
	ldt Lp418
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp411
	swap cld sa dd
	ldt Lp412
	ldx ,b -126
	stf ,x 6
	saa 14
	sta ,x 9
	lda i Lp419
	sta ,x 10
	jpl i Lp406
	jpl i Lp403
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 14
	sta ,x 10
	jpl i Lp413
	jpl i Lp403
	saa 3
	swap cld sa dd
	ldt Lp420
	ldx ,b -126
	stf ,x 6
	saa 15
	swap cld sa dd
	ldt Lp421
	stf ,x 9
	ldd Lp422
	jpl i Lp423
	jpl i Lp403
	saa 4
	swap cld sa dd
	ldt Lp424
	ldx ,b -126
	stf ,x 6
	saa 63
	swap cld sa dd
	ldt Lp425
	stf ,x 9
	ldd Lp426
	jpl i Lp423
	jpl i Lp414
	lda Lp427
	swap cld sa dd
	ldt Lp428
	ldx ,b -126
	stf ,x 6
	lda i Lp429
	sta ,x 9
	lda Lp430
	jmp Lk28
Lp413:	.word Lr22
Lp414:	.word _5ERET
Lp415:	.word Lt145
Lp417:	.word Lt146
Lp418:	.word Lt147
Lp419:	.word _KSAY
Lp420:	.word Lt148
Lp421:	.word Lv28
Lp422:	.word 1
	.word 1
Lp423:	.word _5MOVE
Lp424:	.word Lt149
Lp425:	.word Lv29
Lp426:	.word 1
	.word 1
Lp427:	.word 511
Lp428:	.word Lv30
Lp429:	.word _KTRKRLI
Lp430:	.word 258
Lk28:
	sta ,x 10
	lda i Lp431
	sta ,x 11
	lda Lp432
	sta ,x 12
	saa 15
	swap cld sa dd
	ldt Lp421
	stf ,x 13
	saa 4
	sta ,x 16
	saa 63
	swap cld sa dd
	ldt Lp425
	stf ,x 17
	stz ,x 20
	saa 5
	sta ,x 21
	lda Lp433
	sta ,x 22
	jpl i Lp434
	jpl i Lp414
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp436
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	saa 18
	sta ,x 10
	jpl i Lp413
	jpl i Lp414
	saa 23
	swap cld sa dd
	ldt Lp438
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp427
	swap cld sa dd
	ldt Lp428
	ldx ,b -126
	stf ,x 6
	jpl i Lp439
	jpl i Lp414
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp440
	sta ,x 10
	jpl i Lp413
	jpl i Lp414
	saa 23
	swap cld sa dd
	ldt Lp441
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp427
	swap cld sa dd
	ldt Lp428
	ldx ,b -126
	stf ,x 6
	jpl i Lp442
	jpl i Lp414
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda i Lp431
	sta ,x 10
	jpl i Lp413
	jpl i Lp414
	saa 23
	swap cld sa dd
	ldt Lp443
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp427
	swap cld sa dd
	ldt Lp428
	ldx ,b -126
	stf ,x 6
	jpl i Lp444
	jpl i Lp414
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp445
	sta ,x 10
	jpl i Lp437
	jpl i Lp435
	saa 23
	swap cld sa dd
	ldt Lp446
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp427
	swap cld sa dd
	ldt Lp428
	ldx ,b -126
	stf ,x 6
	jmp Lk29
Lp431:	.word _MAXHOPS
Lp432:	.word 300
Lp433:	.word 512
Lp434:	.word _TRENC
Lp435:	.word _5ERET
Lp436:	.word Lt150
Lp437:	.word Lr22
Lp438:	.word Lt151
Lp439:	.word _TRORIG
Lp440:	.word 258
Lp441:	.word Lt152
Lp442:	.word _TRHOPS
Lp443:	.word Lt153
Lp444:	.word _TRID
Lp445:	.word 300
Lp446:	.word Lt154
Lk29:
	jpl i Lp447
	jpl i Lp435
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda i Lp449
	sta ,x 10
	jpl i Lp437
	jpl i Lp435
	lda Lp451
	swap cld sa dd
	ldt Lp452
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	lda i Lp449
	sta ,x 10
	jpl i Lp453
	jpl i Lp435
	sta ,b -121
	saa 23
	swap cld sa dd
	ldt Lp454
	ldx ,b -126
	stf ,x 6
	lda ,b -121
	sta ,x 9
	saa 13
	sta ,x 10
	jpl i Lp437
	jpl i Lp435
	saa 23
	swap cld sa dd
	ldt Lp455
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp451
	swap cld sa dd
	ldt Lp452
	ldx ,b -126
	stf ,x 6
	jpl i Lp456
	jpl i Lp435
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 4
	sta ,x 10
	jpl i Lp437
	jpl i Lp435
	saa 23
	swap cld sa dd
	ldt Lp457
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp451
	swap cld sa dd
	ldt Lp452
	ldx ,b -126
	stf ,x 6
	jpl i Lp458
	jpl i Lp435
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp437
	jpl i Lp435
	saa 23
	swap cld sa dd
	ldt Lp459
	ldx ,b -126
	stf ,x 6
	sax 2
	ldt Lp452
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 65
	sta ,x 10
	jpl i Lp437
	jpl i Lp435
	saa 23
	swap cld sa dd
	ldt Lp460
	ldx ,b -126
	stf ,x 6
	sax 8
	ldt Lp452
	lbyt
	ldx ,b -126
	sta ,x 9
	saa 104
	sta ,x 10
	jpl i Lp437
	jpl i Lp435
	saa 23
	swap cld sa dd
	ldt Lp461
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	jmp Lk30
Lp447:	.word _CMKIND
Lp449:	.word _KTRKRLI
Lp451:	.word 511
Lp452:	.word Lv30
Lp453:	.word _TRSTRIP
Lp454:	.word Lt155
Lp455:	.word Lt156
Lp456:	.word _CMNMLEN
Lp457:	.word Lt157
Lp458:	.word _CMTXLEN
Lp459:	.word Lt158
Lp460:	.word Lt159
Lp461:	.word Lt160
Lk30:
	lda Lp451
	swap cld sa dd
	ldt Lp452
	ldx ,b -126
	stf ,x 6
	lda i Lp462
	sta ,x 9
	lda Lp463
	sta ,x 10
	saa 3
	sta ,x 11
	lda Lp464
	sta ,x 12
	saa 15
	swap cld sa dd
	ldt Lp465
	stf ,x 13
	saa 4
	sta ,x 16
	saa 63
	swap cld sa dd
	ldt Lp466
	stf ,x 17
	stz ,x 20
	saa 5
	sta ,x 21
	lda Lp467
	sta ,x 22
	jpl i Lp468
	jpl i Lp469
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa -1
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp471
	ldx ,b -126
	stf ,x 6
	lda i Lp472
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp473
	ldx ,b -126
	stf ,x 6
	lda i Lp474
	sta ,x 9
	saa 2
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp475
	ldx ,b -126
	stf ,x 6
	lda i Lp476
	sta ,x 9
	saa 3
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp477
	ldx ,b -126
	stf ,x 6
	lda i Lp462
	sta ,x 9
	saa 4
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp478
	ldx ,b -126
	stf ,x 6
	lda i Lp479
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp480
	ldx ,b -126
	stf ,x 6
	lda i Lp481
	sta ,x 9
	saa 6
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp482
	ldx ,b -126
	stf ,x 6
	lda i Lp483
	sta ,x 9
	saa 7
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp484
	ldx ,b -126
	stf ,x 6
	lda i Lp485
	sta ,x 9
	saa 8
	sta ,x 10
	jmp Lk31
Lp462:	.word _KSAY
Lp463:	.word 258
Lp464:	.word 300
Lp465:	.word Lv28
Lp466:	.word Lv29
Lp467:	.word 512
Lp468:	.word _TRENC
Lp469:	.word _5ERET
Lp470:	.word Lr22
Lp471:	.word Lt161
Lp472:	.word _KJOIN
Lp473:	.word Lt162
Lp474:	.word _KWELCOM
Lp475:	.word Lt163
Lp476:	.word _KREJECT
Lp477:	.word Lt164
Lp478:	.word Lt165
Lp479:	.word _KSAID
Lp480:	.word Lt166
Lp481:	.word _KLEAVE
Lp482:	.word Lt167
Lp483:	.word _KJOINED
Lp484:	.word Lt168
Lp485:	.word _KLEFT
Lk31:
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp488
	ldx ,b -126
	stf ,x 6
	lda i Lp489
	sta ,x 9
	saa 9
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp490
	ldx ,b -126
	stf ,x 6
	lda i Lp491
	sta ,x 9
	saa 10
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp492
	ldx ,b -126
	stf ,x 6
	lda i Lp493
	sta ,x 9
	saa 11
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp494
	ldx ,b -126
	stf ,x 6
	lda i Lp495
	sta ,x 9
	saa 12
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp496
	ldx ,b -126
	stf ,x 6
	lda i Lp497
	sta ,x 9
	saa 13
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp498
	ldx ,b -126
	stf ,x 6
	lda i Lp499
	sta ,x 9
	saa 14
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp500
	ldx ,b -126
	stf ,x 6
	lda i Lp501
	sta ,x 9
	saa 15
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp502
	ldx ,b -126
	stf ,x 6
	lda i Lp503
	sta ,x 9
	saa 16
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp504
	ldx ,b -126
	stf ,x 6
	lda i Lp505
	sta ,x 9
	saa 17
	sta ,x 10
	jpl i Lp470
	jpl i Lp469
	saa 23
	swap cld sa dd
	ldt Lp506
	ldx ,b -126
	stf ,x 6
	lda i Lp507
	sta ,x 9
	saa 18
	sta ,x 10
	jpl i Lp470
	jpl i Lp487
	saa 23
	swap cld sa dd
	ldt Lp508
	ldx ,b -126
	stf ,x 6
	lda i Lp509
	sta ,x 9
	saa 19
	sta ,x 10
	jpl i Lp486
	jpl i Lp487
	saa 23
	jmp Lk32
Lp486:	.word Lr22
Lp487:	.word _5ERET
Lp488:	.word Lt169
Lp489:	.word _KRENAME
Lp490:	.word Lt170
Lp491:	.word _KRENOK
Lp492:	.word Lt171
Lp493:	.word _KWHO
Lp494:	.word Lt172
Lp495:	.word _KMAP
Lp496:	.word Lt173
Lp497:	.word _KROOMS
Lp498:	.word Lt174
Lp499:	.word _KTOPIC
Lp500:	.word Lt175
Lp501:	.word _KALLWHO
Lp502:	.word Lt176
Lp503:	.word _KHIST
Lp504:	.word Lt177
Lp505:	.word _KDIRECT
Lp506:	.word Lt178
Lp507:	.word _KDIRGOT
Lp508:	.word Lt179
Lp509:	.word _KDIRSEN
Lk32:
	swap cld sa dd
	ldt Lp510
	ldx ,b -126
	stf ,x 6
	lda i Lp511
	sta ,x 9
	saa 20
	sta ,x 10
	jpl i Lp486
	jpl i Lp487
	saa 23
	swap cld sa dd
	ldt Lp514
	ldx ,b -126
	stf ,x 6
	lda i Lp515
	sta ,x 9
	saa 51
	sta ,x 10
	jpl i Lp486
	jpl i Lp487
	saa 23
	swap cld sa dd
	ldt Lp516
	ldx ,b -126
	stf ,x 6
	lda i Lp517
	sta ,x 9
	saa 52
	sta ,x 10
	jpl i Lp486
	jpl i Lp487
	saa 23
	swap cld sa dd
	ldt Lp518
	ldx ,b -126
	stf ,x 6
	lda i Lp519
	sta ,x 9
	saa 53
	sta ,x 10
	jpl i Lp486
	jpl i Lp487
	saa 23
	swap cld sa dd
	ldt Lp520
	ldx ,b -126
	stf ,x 6
	lda i Lp521
	sta ,x 9
	saa 54
	sta ,x 10
	jpl i Lp486
	jpl i Lp487
	saa 23
	swap cld sa dd
	ldt Lp522
	ldx ,b -126
	stf ,x 6
	lda i Lp523
	sta ,x 9
	saa 3
	sta ,x 10
	jpl i Lp486
	jpl i Lp487
	saa 23
	swap cld sa dd
	ldt Lp524
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 10
	ldx ,b -126
	sta ,x 6
	saa 15
	swap cld sa dd
	ldt Lp525
	stf ,x 7
	jpl i Lp526
	jpl i Lp487
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 10
	sta ,x 10
	jpl i Lp486
	jpl i Lp487
	saa 23
	swap cld sa dd
	ldt Lp527
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 99
	ldx ,b -126
	sta ,x 6
	saa 15
	swap cld sa dd
	ldt Lp525
	stf ,x 7
	jpl i Lp526
	jpl i Lp513
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 16
	sta ,x 10
	jpl i Lp512
	jpl i Lp513
	saa 23
	swap cld sa dd
	ldt Lp528
	ldx ,b -126
	jmp Lk33
Lp510:	.word Lt180
Lp511:	.word _KDIRBAD
Lp512:	.word Lr22
Lp513:	.word _5ERET
Lp514:	.word Lt181
Lp515:	.word _KTRKSAI
Lp516:	.word Lt182
Lp517:	.word _KTRKRLY
Lp518:	.word Lt183
Lp519:	.word _KTRKRLI
Lp520:	.word Lt184
Lp521:	.word _KTRKDIR
Lp522:	.word Lt185
Lp523:	.word _MAXHOPS
Lp524:	.word Lt186
Lp525:	.word Lv28
Lp526:	.word _XRCLAMP
Lp527:	.word Lt187
Lp528:	.word Lt188
Lk33:
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 99
	ldx ,b -126
	sta ,x 6
	saa 63
	swap cld sa dd
	ldt Lp529
	stf ,x 7
	jpl i Lp526
	jpl i Lp513
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 64
	sta ,x 10
	jpl i Lp512
	jpl i Lp513
	saa 23
	swap cld sa dd
	ldt Lp533
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 99
	ldx ,b -126
	sta ,x 6
	lda Lp534
	swap cld sa dd
	ldt Lp535
	stf ,x 7
	jpl i Lp526
	jpl i Lp513
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	saa 99
	sta ,x 10
	jpl i Lp512
	jpl i Lp513
	saa 23
	swap cld sa dd
	ldt Lp536
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp537
	ldx ,b -126
	sta ,x 6
	lda Lp534
	swap cld sa dd
	ldt Lp535
	stf ,x 7
	jpl i Lp526
	jpl i Lp513
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp538
	sta ,x 10
	jpl i Lp512
	jpl i Lp513
	saa 23
	swap cld sa dd
	ldt Lp539
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp540
	ldx ,b -126
	sta ,x 6
	lda Lp541
	swap cld sa dd
	ldt Lp542
	stf ,x 7
	jpl i Lp526
	jpl i Lp513
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp543
	sta ,x 10
	jpl i Lp512
	jpl i Lp513
	saa 23
	swap cld sa dd
	ldt Lp544
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp545
	ldx ,b -126
	sta ,x 6
	lda Lp534
	swap cld sa dd
	ldt Lp535
	stf ,x 7
	jpl i Lp526
	jpl i Lp531
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp546
	jmp Lk34
Lp529:	.word Lv29
Lp531:	.word _5ERET
Lp533:	.word Lt189
Lp534:	.word 255
Lp535:	.word Lv27
Lp536:	.word Lt190
Lp537:	.word 999
Lp538:	.word 256
Lp539:	.word Lt191
Lp540:	.word 999
Lp541:	.word 511
Lp542:	.word Lv30
Lp543:	.word 512
Lp544:	.word Lt192
Lp545:	.word 256
Lp546:	.word 256
Lk34:
	sta ,x 10
	jpl i Lp547
	jpl i Lp531
	saa 23
	swap cld sa dd
	ldt Lp549
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp550
	ldx ,b -126
	sta ,x 6
	lda Lp534
	swap cld sa dd
	ldt Lp535
	stf ,x 7
	jpl i Lp551
	jpl i Lp531
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	lda Lp552
	sta ,x 10
	jpl i Lp547
	jpl i Lp531
	saa 23
	swap cld sa dd
	ldt Lp553
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	copy sa dx
	stz ,x 6
	lda Lp534
	swap cld sa dd
	ldt Lp535
	stf ,x 7
	jpl i Lp551
	jpl i Lp531
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp547
	jpl i Lp531
	saa 23
	swap cld sa dd
	ldt Lp554
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa -1
	ldx ,b -126
	sta ,x 6
	lda Lp534
	swap cld sa dd
	ldt Lp535
	stf ,x 7
	jpl i Lp551
	jpl i Lp531
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp547
	jpl i Lp531
	saa 23
	swap cld sa dd
	ldt Lp555
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp556
	ldx ,b -126
	sta ,x 6
	lda Lp534
	swap cld sa dd
	ldt Lp535
	stf ,x 7
	jpl i Lp551
	jpl i Lp531
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp547
	jpl i Lp531
	lda Lp534
	swap cld sa dd
	ldt Lp535
	ldx ,b -126
	stf ,x 6
	jpl i Lp557
	jpl i Lp548
	sta i Lp558
	sat 0
	sht shr 1
	lda Lp559
	radd st da
	sta i Lp560
	saa 1
	jmp Lk35
Lp547:	.word Lr22
Lp548:	.word _5ERET
Lp549:	.word Lt193
Lp550:	.word 257
Lp551:	.word _XRCLAMP
Lp552:	.word 256
Lp553:	.word Lt194
Lp554:	.word Lt195
Lp555:	.word Lt196
Lp556:	.word 33536
Lp557:	.word _XRADDRO
Lp558:	.word Lv33
Lp559:	.word Lv27
Lp560:	.word Lv34
Lk35:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp561
	stf ,x 7
	saa 11
	swap cld sa dd
	ldt Lp562
	stf ,x 10
	jpl i Lp563
	jpl i Lp548
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp565
	stf ,x 7
	lda i Lp558
	.word 0154760
	std ,x 10
	jpl i Lp566
	jpl i Lp548
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp567
	stf ,x 7
	saa 13
	swap cld sa dd
	ldt Lp568
	stf ,x 10
	jpl i Lp563
	jpl i Lp548
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp569
	stf ,x 7
	lda i Lp560
	.word 0154760
	std ,x 10
	jpl i Lp566
	jpl i Lp548
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp570
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp571
	stf ,x 10
	jpl i Lp563
	jpl i Lp548
	saa 23
	swap cld sa dd
	ldt Lp572
	ldx ,b -126
	stf ,x 6
	lda i Lp558
	ldt i Lp560
	skp da eql st
	jmp Ll27
	saa 1
	jmp Ll28
Ll27:
	saa 0
Ll28:
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp575
	jpl i Lp548
	saa 15
	swap cld sa dd
	ldt Lp576
	ldx ,b -126
	stf ,x 6
	jpl i Lp557
	jpl i Lp548
	sta i Lp558
	sat 0
	sht shr 1
	lda Lp576
	radd st da
	sta i Lp560
	saa 23
	swap cld sa dd
	ldt Lp578
	ldx ,b -126
	stf ,x 6
	lda i Lp558
	ldt i Lp560
	skp da eql st
	jmp Ll29
	saa 1
	jmp Ll30
Ll29:
	saa 0
Ll30:
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp575
	jpl i Lp548
	lda Lp581
	swap cld sa dd
	ldt Lp582
	ldx ,b -126
	stf ,x 6
	jpl i Lp557
	jpl i Lp564
	sta i Lp558
	sat 0
	sht shr 1
	lda Lp582
	radd st da
	sta i Lp560
	saa 23
	swap cld sa dd
	ldt Lp583
	ldx ,b -126
	stf ,x 6
	lda i Lp584
	jmp Lk36
Lp561:	.word Lt197
Lp562:	.word Lt198
Lp563:	.word _5UTBY
Lp564:	.word _5ERET
Lp565:	.word Lt199
Lp566:	.word _5UTI4
Lp567:	.word Lt200
Lp568:	.word Lt201
Lp569:	.word Lt202
Lp570:	.word Lt203
Lp571:	.word Lt204
Lp572:	.word Lt205
Lp575:	.word Lr23
Lp576:	.word Lv28
Lp578:	.word Lt206
Lp581:	.word 511
Lp582:	.word Lv30
Lp583:	.word Lt207
Lp584:	.word Lv33
Lk36:
	ldt i Lp585
	skp da eql st
	jmp Ll31
	saa 1
	jmp Ll32
Ll31:
	saa 0
Ll32:
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp575
	jpl i Lp564
	saa 23
	swap cld sa dd
	ldt Lp590
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	lda Lp591
	swap cld sa dd
	ldt Lp592
	ldx ,b -126
	stf ,x 6
	jpl i Lp593
	jpl i Lp564
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	aaa 9
	sta ,b -126
	saa 15
	swap cld sa dd
	ldt Lp576
	ldx ,b -126
	stf ,x 6
	jpl i Lp593
	jpl i Lp564
	sta ,b -115
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldt ,b -115
	skp da eql st
	jmp Ll33
	saa 1
	jmp Ll34
Ll33:
	saa 0
Ll34:
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp575
	jpl i Lp564
	saa 23
	swap cld sa dd
	ldt Lp596
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 15
	swap cld sa dd
	ldt Lp576
	ldx ,b -126
	stf ,x 6
	jpl i Lp593
	jpl i Lp564
	sta ,b -119
	lda ,b -126
	aaa -9
	sta ,b -126
	aaa 9
	sta ,b -126
	lda Lp581
	swap cld sa dd
	ldt Lp582
	ldx ,b -126
	stf ,x 6
	jpl i Lp593
	jpl i Lp564
	sta ,b -115
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -119
	ldt ,b -115
	skp da eql st
	jmp Ll35
	saa 1
	jmp Ll36
Ll35:
	saa 0
Ll36:
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp575
	jpl i Lp564
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp599
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp600
	stf ,x 10
	jpl i Lp563
	jpl i Lp564
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp602
	stf ,x 7
	saa 6
	swap cld sa dd
	ldt Lp603
	stf ,x 10
	jmp Lk37
Lp585:	.word Lv34
Lp590:	.word Lt208
Lp591:	.word 255
Lp592:	.word Lv27
Lp593:	.word _XRADDRO
Lp596:	.word Lt209
Lp599:	.word Lt210
Lp600:	.word Lt211
Lp602:	.word Lt212
Lp603:	.word Lt213
Lk37:
	jpl i Lp604
	jpl i Lp605
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp606
	stf ,x 7
	lda i Lp607
	.word 0154760
	std ,x 10
	jpl i Lp608
	jpl i Lp605
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp609
	stf ,x 7
	saa 9
	swap cld sa dd
	ldt Lp610
	stf ,x 10
	jpl i Lp604
	jpl i Lp605
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp611
	stf ,x 7
	lda i Lp612
	.word 0154760
	std ,x 10
	jpl i Lp608
	jpl i Lp605
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp613
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp614
	stf ,x 10
	jpl i Lp604
	jpl i Lp605
	lda i Lp612
	skp lst sa
	jmp Ll26
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp616
	stf ,x 7
	saa 49
	swap cld sa dd
	ldt Lp617
	stf ,x 10
	jpl i Lp604
	jpl i Lp605
	jmp Ll25
Ll26:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp619
	stf ,x 7
	saa 13
	swap cld sa dd
	ldt Lp620
	stf ,x 10
	jpl i Lp604
	jpl i Lp605
Ll25:
	jpl i Lp621
Lp604:	.word _5UTBY
Lp605:	.word _5ERET
Lp606:	.word Lt214
Lp607:	.word Lv35
Lp608:	.word _5UTI4
Lp609:	.word Lt215
Lp610:	.word Lt216
Lp611:	.word Lt217
Lp612:	.word Lv36
Lp613:	.word Lt218
Lp614:	.word Lt219
Lp616:	.word Lt220
Lp617:	.word Lt221
Lp619:	.word Lt222
Lp620:	.word Lt223
Lp621:	.word _5QUIT
Lt30:
	.word 0x414c
Lt31:
	.word 0x4348
	.word 0x4154
	.word 0x4c49
	.word 0x4220
	.word 0x636f
	.word 0x6465
	.word 0x6320
	.word 0x6368
	.word 0x6563
	.word 0x6b73
	.word 0x2400
Lt32:
	.word 0x524f
	.word 0x4e4e
	.word 0x5900
Lt33:
	.word 0x6865
	.word 0x6c6c
	.word 0x6f00
Lt34:
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x206f
	.word 0x6620
	.word 0x6120
	.word 0x352b
	.word 0x3520
	.word 0x6d65
	.word 0x7373
	.word 0x6167
	.word 0x6500
Lt35:
	.word 0x6b69
	.word 0x6e64
	.word 0x2073
	.word 0x7572
	.word 0x7669
	.word 0x7665
	.word 0x7320
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt36:
	.word 0x6e61
	.word 0x6d65
	.word 0x206c
	.word 0x656e
	.word 0x6774
	.word 0x6820
	.word 0x7375
	.word 0x7276
	.word 0x6976
	.word 0x6573
	.word 0x2020
	.word 0x2020
Lt37:
	.word 0x7465
	.word 0x7874
	.word 0x206c
	.word 0x656e
	.word 0x6774
	.word 0x6820
	.word 0x7375
	.word 0x7276
	.word 0x6976
	.word 0x6573
	.word 0x2020
	.word 0x2020
Lt38:
	.word 0x7465
	.word 0x7874
	.word 0x2073
	.word 0x7461
	.word 0x7274
	.word 0x7320
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x6e61
	.word 0x6d65
	.word 0x2020
Lt39:
	.word 0x6279
	.word 0x7465
	.word 0x2030
	.word 0x2069
	.word 0x7320
	.word 0x7468
	.word 0x6520
	.word 0x6b69
	.word 0x6e64
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt40:
	.word 0x6279
	.word 0x7465
	.word 0x2031
	.word 0x2069
	.word 0x7320
	.word 0x7468
	.word 0x6520
	.word 0x6e61
	.word 0x6d65
	.word 0x206c
	.word 0x656e
	.word 0x2020
Lt41:
	.word 0x6e61
	.word 0x6d65
	.word 0x2066
	.word 0x6972
	.word 0x7374
	.word 0x2062
	.word 0x7974
	.word 0x6520
	.word 0x6973
	.word 0x2052
	.word 0x2020
	.word 0x2020
Lt42:
	.word 0x6e61
	.word 0x6d65
	.word 0x206c
	.word 0x6173
	.word 0x7420
	.word 0x6279
	.word 0x7465
	.word 0x2069
	.word 0x7320
	.word 0x5920
	.word 0x2020
	.word 0x2020
Lt43:
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2068
	.word 0x6967
	.word 0x6820
	.word 0x6279
	.word 0x7465
	.word 0x2069
	.word 0x7320
	.word 0x3020
	.word 0x2020
Lt44:
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x206c
	.word 0x6f77
	.word 0x2062
	.word 0x7974
	.word 0x6520
	.word 0x6973
	.word 0x2035
	.word 0x2020
	.word 0x2020
Lt45:
	.word 0x7465
	.word 0x7874
	.word 0x2066
	.word 0x6972
	.word 0x7374
	.word 0x2062
	.word 0x7974
	.word 0x6520
	.word 0x6973
	.word 0x2068
	.word 0x2020
	.word 0x2020
Lt46:
	.word 0x424f
	.word 0x4200
Lt47:
	.word 0x656d
	.word 0x7074
	.word 0x7920
	.word 0x7465
	.word 0x7874
	.word 0x206c
	.word 0x656e
	.word 0x6774
	.word 0x6820
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt48:
	.word 0x656d
	.word 0x7074
	.word 0x7920
	.word 0x7465
	.word 0x7874
	.word 0x2072
	.word 0x6561
	.word 0x6473
	.word 0x2030
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt49:
	.word 0x656d
	.word 0x7074
	.word 0x7920
	.word 0x7465
	.word 0x7874
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x696e
	.word 0x7461
	.word 0x6374
	.word 0x2020
Lt50:
	.word 0x6869
Lt51:
	.word 0x6e6f
	.word 0x206e
	.word 0x616d
	.word 0x652c
	.word 0x206c
	.word 0x656e
	.word 0x6774
	.word 0x6820
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt52:
	.word 0x6e6f
	.word 0x206e
	.word 0x616d
	.word 0x652c
	.word 0x206b
	.word 0x696e
	.word 0x6420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt53:
	.word 0x6e6f
	.word 0x206e
	.word 0x616d
	.word 0x652c
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2020
	.word 0x2020
Lt54:
	.word 0x6e6f
	.word 0x206e
	.word 0x616d
	.word 0x652c
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6174
	.word 0x2034
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt55:
	.word 0x524f
	.word 0x4e4e
	.word 0x5900
Lt56:
	.word 0x636c
	.word 0x616d
	.word 0x7065
	.word 0x6420
	.word 0x746f
	.word 0x2062
	.word 0x7566
	.word 0x6665
	.word 0x7220
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt57:
	.word 0x636c
	.word 0x616d
	.word 0x7065
	.word 0x6420
	.word 0x7465
	.word 0x7874
	.word 0x206c
	.word 0x656e
	.word 0x6774
	.word 0x6820
	.word 0x2020
	.word 0x2020
Lt58:
	.word 0x6c6f
	.word 0x6e67
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x746f
	.word 0x7461
	.word 0x6c20
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2020
Lt59:
	.word 0x6c6f
	.word 0x6e67
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt60:
	.word 0x6c6f
	.word 0x6e67
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6869
	.word 0x6768
	.word 0x2062
	.word 0x7974
	.word 0x6520
	.word 0x2020
	.word 0x2020
Lt61:
	.word 0x6c6f
	.word 0x6e67
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6c6f
	.word 0x7720
	.word 0x6279
	.word 0x7465
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt62:
	.word 0x6c6f
	.word 0x6e67
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6c61
	.word 0x7374
	.word 0x2062
	.word 0x7974
	.word 0x6520
	.word 0x2020
	.word 0x2020
Lt63:
	.word 0x524f
	.word 0x4e4e
	.word 0x5968
	.word 0x656c
	.word 0x6c6f
	.word 0x2074
	.word 0x6865
	.word 0x7265
Lt64:
	.word 0x6f66
	.word 0x6673
	.word 0x6574
	.word 0x2065
	.word 0x6e63
	.word 0x6f64
	.word 0x6572
	.word 0x206c
	.word 0x656e
	.word 0x6774
	.word 0x6820
	.word 0x2020
Lt65:
	.word 0x6f66
	.word 0x6673
	.word 0x6574
	.word 0x2065
	.word 0x6e63
	.word 0x6f64
	.word 0x6572
	.word 0x206b
	.word 0x696e
	.word 0x6420
	.word 0x2020
	.word 0x2020
Lt66:
	.word 0x6f66
	.word 0x6673
	.word 0x6574
	.word 0x2065
	.word 0x6e63
	.word 0x6f64
	.word 0x6572
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x6c65
	.word 0x6e20
Lt67:
	.word 0x6f66
	.word 0x6673
	.word 0x6574
	.word 0x2065
	.word 0x6e63
	.word 0x6f64
	.word 0x6572
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6c65
	.word 0x6e20
Lt68:
	.word 0x6f66
	.word 0x6673
	.word 0x6574
	.word 0x2065
	.word 0x6e63
	.word 0x6f64
	.word 0x6572
	.word 0x2073
	.word 0x6b69
	.word 0x7070
	.word 0x6564
	.word 0x2035
Lt69:
	.word 0x6f66
	.word 0x6673
	.word 0x6574
	.word 0x2065
	.word 0x6e63
	.word 0x6f64
	.word 0x6572
	.word 0x206c
	.word 0x6173
	.word 0x7420
	.word 0x6279
	.word 0x7465
Lt70:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x206b
	.word 0x696e
	.word 0x6420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt71:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2020
Lt72:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2020
Lt73:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x7374
	.word 0x6172
	.word 0x7473
	.word 0x2020
Lt74:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6279
	.word 0x7465
	.word 0x2030
	.word 0x2020
Lt75:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6279
	.word 0x7465
	.word 0x2036
	.word 0x2020
Lt76:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x2065
	.word 0x6d70
	.word 0x7479
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x2020
Lt77:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x2065
	.word 0x6d70
	.word 0x7479
	.word 0x2061
	.word 0x7420
	.word 0x3420
	.word 0x2020
Lt78:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x2065
	.word 0x6d70
	.word 0x7479
	.word 0x206c
	.word 0x656e
	.word 0x6774
	.word 0x6820
Lt79:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x206c
	.word 0x6f6e
	.word 0x6720
	.word 0x6e61
	.word 0x6d65
	.word 0x2020
	.word 0x2020
Lt80:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x206c
	.word 0x6f6e
	.word 0x6720
	.word 0x6e61
	.word 0x6d65
	.word 0x2061
	.word 0x7420
Lt81:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x206c
	.word 0x6f6e
	.word 0x6720
	.word 0x6e61
	.word 0x6d65
	.word 0x206c
	.word 0x656e
Lt82:
	.word 0x6861
	.word 0x6e64
	.word 0x2d62
	.word 0x7569
	.word 0x6c74
	.word 0x206c
	.word 0x6f6e
	.word 0x6720
	.word 0x6e61
	.word 0x6d65
	.word 0x2074
	.word 0x7874
Lt83:
	.word 0x524f
	.word 0x4e4e
	.word 0x5900
Lt84:
	.word 0x6865
	.word 0x6c6c
	.word 0x6f00
Lt85:
	.word 0x626f
	.word 0x756e
	.word 0x6465
	.word 0x6420
	.word 0x6c65
	.word 0x6e2c
	.word 0x2066
	.word 0x756c
	.word 0x6c20
	.word 0x6d73
	.word 0x6720
	.word 0x2020
Lt86:
	.word 0x7361
	.word 0x6e65
	.word 0x2c20
	.word 0x6675
	.word 0x6c6c
	.word 0x206d
	.word 0x6573
	.word 0x7361
	.word 0x6765
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt87:
	.word 0x626f
	.word 0x756e
	.word 0x6465
	.word 0x6420
	.word 0x6c65
	.word 0x6e2c
	.word 0x2074
	.word 0x7275
	.word 0x6e63
	.word 0x6174
	.word 0x6564
	.word 0x2020
Lt88:
	.word 0x7361
	.word 0x6e65
	.word 0x2c20
	.word 0x7472
	.word 0x756e
	.word 0x6361
	.word 0x7465
	.word 0x6420
	.word 0x6865
	.word 0x6164
	.word 0x6572
	.word 0x2020
Lt89:
	.word 0x626f
	.word 0x756e
	.word 0x6465
	.word 0x6420
	.word 0x6c65
	.word 0x6e2c
	.word 0x2068
	.word 0x6561
	.word 0x6465
	.word 0x7220
	.word 0x6f6e
	.word 0x6c79
Lt90:
	.word 0x7361
	.word 0x6e65
	.word 0x2c20
	.word 0x6865
	.word 0x6164
	.word 0x6572
	.word 0x206f
	.word 0x6e6c
	.word 0x7920
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt91:
	.word 0x626f
	.word 0x756e
	.word 0x6465
	.word 0x6420
	.word 0x6c65
	.word 0x6e2c
	.word 0x2065
	.word 0x6d70
	.word 0x7479
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt92:
	.word 0x7361
	.word 0x6e65
	.word 0x2c20
	.word 0x656d
	.word 0x7074
	.word 0x7920
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt93:
	.word 0x7361
	.word 0x6e65
	.word 0x2c20
	.word 0x6f6e
	.word 0x6520
	.word 0x6279
	.word 0x7465
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt94:
	.word 0x7361
	.word 0x6e65
	.word 0x2c20
	.word 0x6e61
	.word 0x6d65
	.word 0x2070
	.word 0x6173
	.word 0x7420
	.word 0x656e
	.word 0x6420
	.word 0x2020
	.word 0x2020
Lt95:
	.word 0x6875
	.word 0x6765
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x636c
	.word 0x616d
	.word 0x7065
	.word 0x6420
	.word 0x746f
	.word 0x2032
	.word 0x3532
Lt96:
	.word 0x6875
	.word 0x6765
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x746f
	.word 0x7461
	.word 0x6c20
	.word 0x6973
	.word 0x2032
	.word 0x3536
	.word 0x2020
Lt97:
	.word 0x6875
	.word 0x6765
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x7465
	.word 0x7874
	.word 0x2061
	.word 0x7420
	.word 0x3235
	.word 0x3620
	.word 0x2020
Lt98:
	.word 0x636d
	.word 0x456e
	.word 0x6341
	.word 0x7420
	.word 0x6e61
	.word 0x6d65
	.word 0x2063
	.word 0x6c61
	.word 0x6d70
	.word 0x6564
	.word 0x2020
	.word 0x2020
Lt99:
	.word 0x636d
	.word 0x456e
	.word 0x6341
	.word 0x7420
	.word 0x746f
	.word 0x7461
	.word 0x6c20
	.word 0x6973
	.word 0x2032
	.word 0x3536
	.word 0x2020
	.word 0x2020
Lt100:
	.word 0x6120
	.word 0x3136
	.word 0x2d62
	.word 0x7974
	.word 0x6520
	.word 0x6e61
	.word 0x6d65
	.word 0x2073
	.word 0x7572
	.word 0x7669
	.word 0x7665
	.word 0x7320
Lt101:
	.word 0x3136
	.word 0x2d62
	.word 0x7974
	.word 0x6520
	.word 0x6e61
	.word 0x6d65
	.word 0x2074
	.word 0x6f74
	.word 0x616c
	.word 0x206c
	.word 0x656e
	.word 0x2020
Lt102:
	.word 0x4d41
	.word 0x5849
	.word 0x4e44
	.word 0x4558
	.word 0x206f
	.word 0x6e20
	.word 0x6120
	.word 0x7061
	.word 0x7261
	.word 0x6d65
	.word 0x7465
	.word 0x7220
Lt103:
	.word 0x4d41
	.word 0x5849
	.word 0x4e44
	.word 0x4558
	.word 0x2073
	.word 0x6565
	.word 0x7320
	.word 0x6120
	.word 0x534d
	.word 0x414c
	.word 0x4c45
	.word 0x5220
Lt104:
	.word 0x4d41
	.word 0x5849
	.word 0x4e44
	.word 0x4558
	.word 0x206f
	.word 0x6e20
	.word 0x6120
	.word 0x5355
	.word 0x4241
	.word 0x5252
	.word 0x4159
	.word 0x2020
Lt105:
	.word 0x4d41
	.word 0x5849
	.word 0x4e44
	.word 0x4558
	.word 0x206f
	.word 0x6e20
	.word 0x6120
	.word 0x6c69
	.word 0x7465
	.word 0x7261
	.word 0x6c20
	.word 0x2020
Lt106:
	.word 0x4d41
	.word 0x5849
	.word 0x4e44
	.word 0x4558
	.word 0x206c
	.word 0x6974
	.word 0x6572
	.word 0x616c
	.word 0x2c20
	.word 0x6c6f
	.word 0x6e67
	.word 0x6572
Lt107:
	.word 0x4d41
	.word 0x5849
	.word 0x4e44
	.word 0x4558
	.word 0x206c
	.word 0x6974
	.word 0x6572
	.word 0x616c
	.word 0x2c20
	.word 0x3133
	.word 0x2063
	.word 0x6872
Lt108:
	.word 0x636d
	.word 0x5478
	.word 0x4174
	.word 0x206d
	.word 0x6174
	.word 0x6368
	.word 0x6573
	.word 0x2062
	.word 0x7920
	.word 0x6861
	.word 0x6e64
	.word 0x2020
Lt109:
	.word 0x636d
	.word 0x5478
	.word 0x4c65
	.word 0x6e20
	.word 0x6d61
	.word 0x7463
	.word 0x6865
	.word 0x7320
	.word 0x6279
	.word 0x2068
	.word 0x616e
	.word 0x6420
Lt110:
	.word 0x6865
	.word 0x6164
	.word 0x6572
	.word 0x206c
	.word 0x656e
	.word 0x6774
	.word 0x6873
	.word 0x2061
	.word 0x6772
	.word 0x6565
	.word 0x6420
	.word 0x2020
Lt111:
	.word 0x7472
	.word 0x484c
	.word 0x656e
	.word 0x206f
	.word 0x6620
	.word 0x6120
	.word 0x706c
	.word 0x6169
	.word 0x6e20
	.word 0x6b69
	.word 0x6e64
	.word 0x2020
Lt112:
	.word 0x7472
	.word 0x484c
	.word 0x656e
	.word 0x206f
	.word 0x6620
	.word 0x6120
	.word 0x7361
	.word 0x7920
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt113:
	.word 0x7472
	.word 0x484c
	.word 0x656e
	.word 0x206f
	.word 0x6620
	.word 0x6b54
	.word 0x726b
	.word 0x526c
	.word 0x7920
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt114:
	.word 0x7472
	.word 0x484c
	.word 0x656e
	.word 0x206f
	.word 0x6620
	.word 0x6b54
	.word 0x726b
	.word 0x526c
	.word 0x4964
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt115:
	.word 0x7472
	.word 0x484c
	.word 0x656e
	.word 0x206f
	.word 0x6620
	.word 0x6b54
	.word 0x726b
	.word 0x4469
	.word 0x7220
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt116:
	.word 0x7472
	.word 0x484c
	.word 0x656e
	.word 0x206f
	.word 0x6620
	.word 0x6b54
	.word 0x726b
	.word 0x4442
	.word 0x6164
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt117:
	.word 0x6b54
	.word 0x726b
	.word 0x4442
	.word 0x6164
	.word 0x2069
	.word 0x7320
	.word 0x3535
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt118:
	.word 0x7472
	.word 0x484c
	.word 0x656e
	.word 0x206f
	.word 0x6620
	.word 0x6b48
	.word 0x6973
	.word 0x7420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt119:
	.word 0x6873
	.word 0x5365
	.word 0x6320
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt120:
	.word 0x6873
	.word 0x4d69
	.word 0x6e20
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt121:
	.word 0x6873
	.word 0x486f
	.word 0x7572
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt122:
	.word 0x6873
	.word 0x4461
	.word 0x7920
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt123:
	.word 0x6873
	.word 0x4d6f
	.word 0x6e20
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt124:
	.word 0x6873
	.word 0x5965
	.word 0x6172
	.word 0x2069
	.word 0x7320
	.word 0x7468
	.word 0x6520
	.word 0x4655
	.word 0x4c4c
	.word 0x2079
	.word 0x6561
	.word 0x7220
Lt125:
	.word 0x616e
	.word 0x2075
	.word 0x6e72
	.word 0x6563
	.word 0x6f72
	.word 0x6465
	.word 0x6420
	.word 0x7965
	.word 0x6172
	.word 0x2069
	.word 0x7320
	.word 0x3020
Lt126:
	.word 0x6d69
	.word 0x646e
	.word 0x6967
	.word 0x6874
	.word 0x2068
	.word 0x6f75
	.word 0x7220
	.word 0x6973
	.word 0x2073
	.word 0x7469
	.word 0x6c6c
	.word 0x2030
Lt127:
	.word 0x7265
	.word 0x6c61
	.word 0x7920
	.word 0x6f72
	.word 0x6967
	.word 0x696e
	.word 0x2069
	.word 0x7320
	.word 0x3235
	.word 0x3820
	.word 0x2020
	.word 0x2020
Lt128:
	.word 0x7265
	.word 0x6c61
	.word 0x7920
	.word 0x686f
	.word 0x7073
	.word 0x2069
	.word 0x7320
	.word 0x3320
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt129:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3220
	.word 0x7374
	.word 0x7269
	.word 0x7073
	.word 0x2074
	.word 0x6f20
	.word 0x3130
	.word 0x2020
	.word 0x2020
Lt130:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7374
	.word 0x7269
	.word 0x702c
	.word 0x206b
	.word 0x696e
	.word 0x6420
	.word 0x6b65
	.word 0x7074
	.word 0x2020
Lt131:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7374
	.word 0x7269
	.word 0x702c
	.word 0x206e
	.word 0x616d
	.word 0x6520
	.word 0x6c65
	.word 0x6e20
	.word 0x3420
Lt132:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7374
	.word 0x7269
	.word 0x702c
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6c65
	.word 0x6e20
	.word 0x3220
Lt133:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7374
	.word 0x7269
	.word 0x702c
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6174
	.word 0x2038
	.word 0x2020
Lt134:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7374
	.word 0x7269
	.word 0x702c
	.word 0x2066
	.word 0x6972
	.word 0x7374
	.word 0x2069
	.word 0x7320
	.word 0x4120
Lt135:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7374
	.word 0x7269
	.word 0x702c
	.word 0x2074
	.word 0x6578
	.word 0x7420
	.word 0x6973
	.word 0x2068
	.word 0x2020
Lt136:
	.word 0x7265
	.word 0x6c61
	.word 0x7920
	.word 0x6964
	.word 0x2069
	.word 0x7320
	.word 0x3330
	.word 0x3020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt137:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3320
	.word 0x6f72
	.word 0x6967
	.word 0x696e
	.word 0x2073
	.word 0x7469
	.word 0x6c6c
	.word 0x2032
	.word 0x3538
Lt138:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3320
	.word 0x7374
	.word 0x7269
	.word 0x7073
	.word 0x2074
	.word 0x6f20
	.word 0x3130
	.word 0x2020
	.word 0x2020
Lt139:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3320
	.word 0x6e61
	.word 0x6d65
	.word 0x206c
	.word 0x656e
	.word 0x2034
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt140:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3320
	.word 0x7465
	.word 0x7874
	.word 0x2069
	.word 0x7320
	.word 0x6820
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt141:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3220
	.word 0x6174
	.word 0x2034
	.word 0x2069
	.word 0x7320
	.word 0x7265
	.word 0x6675
	.word 0x7365
	.word 0x6420
Lt142:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3220
	.word 0x6174
	.word 0x2033
	.word 0x2069
	.word 0x7320
	.word 0x7265
	.word 0x6675
	.word 0x7365
	.word 0x6420
Lt143:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3220
	.word 0x6174
	.word 0x2035
	.word 0x2069
	.word 0x7320
	.word 0x616c
	.word 0x6c6f
	.word 0x7765
	.word 0x6420
Lt144:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3320
	.word 0x6174
	.word 0x2036
	.word 0x2069
	.word 0x7320
	.word 0x7265
	.word 0x6675
	.word 0x7365
	.word 0x6420
Lt145:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3320
	.word 0x6174
	.word 0x2035
	.word 0x2069
	.word 0x7320
	.word 0x7265
	.word 0x6675
	.word 0x7365
	.word 0x6420
Lt146:
	.word 0x6b69
	.word 0x6e64
	.word 0x2035
	.word 0x3320
	.word 0x6174
	.word 0x2037
	.word 0x2069
	.word 0x7320
	.word 0x616c
	.word 0x6c6f
	.word 0x7765
	.word 0x6420
Lt147:
	.word 0x6120
	.word 0x706c
	.word 0x6169
	.word 0x6e20
	.word 0x6b69
	.word 0x6e64
	.word 0x2069
	.word 0x7320
	.word 0x756e
	.word 0x746f
	.word 0x7563
	.word 0x6865
	.word 0x6400
Lt148:
	.word 0x414e
	.word 0x4e41
Lt149:
	.word 0x6865
	.word 0x6c6c
	.word 0x6f00
Lt150:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x746f
	.word 0x7461
	.word 0x6c20
	.word 0x6c65
	.word 0x6e67
	.word 0x7468
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt151:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x6f72
	.word 0x6967
	.word 0x696e
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt152:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x686f
	.word 0x7073
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt153:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x6964
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt154:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x6b69
	.word 0x6e64
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt155:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x7374
	.word 0x7269
	.word 0x7073
	.word 0x2074
	.word 0x6f20
	.word 0x3133
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt156:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x6e61
	.word 0x6d65
	.word 0x2073
	.word 0x7572
	.word 0x7669
	.word 0x7665
	.word 0x7320
	.word 0x2020
	.word 0x2020
Lt157:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x7465
	.word 0x7874
	.word 0x2073
	.word 0x7572
	.word 0x7669
	.word 0x7665
	.word 0x7320
	.word 0x2020
	.word 0x2020
Lt158:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x6e61
	.word 0x6d65
	.word 0x2066
	.word 0x6972
	.word 0x7374
	.word 0x2062
	.word 0x7974
	.word 0x6520
	.word 0x4120
Lt159:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x7465
	.word 0x7874
	.word 0x2066
	.word 0x6972
	.word 0x7374
	.word 0x2062
	.word 0x7974
	.word 0x6520
	.word 0x6820
Lt160:
	.word 0x7472
	.word 0x456e
	.word 0x6320
	.word 0x7265
	.word 0x6675
	.word 0x7365
	.word 0x7320
	.word 0x6120
	.word 0x7361
	.word 0x7920
	.word 0x2020
	.word 0x2020
Lt161:
	.word 0x6b4a
	.word 0x6f69
	.word 0x6e20
	.word 0x6973
	.word 0x2031
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt162:
	.word 0x6b57
	.word 0x656c
	.word 0x636f
	.word 0x6d65
	.word 0x2069
	.word 0x7320
	.word 0x3220
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt163:
	.word 0x6b52
	.word 0x656a
	.word 0x6563
	.word 0x7420
	.word 0x6973
	.word 0x2033
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt164:
	.word 0x6b53
	.word 0x6179
	.word 0x2069
	.word 0x7320
	.word 0x3420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt165:
	.word 0x6b53
	.word 0x6169
	.word 0x6420
	.word 0x6973
	.word 0x2035
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt166:
	.word 0x6b4c
	.word 0x6561
	.word 0x7665
	.word 0x2069
	.word 0x7320
	.word 0x3620
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt167:
	.word 0x6b4a
	.word 0x6f69
	.word 0x6e65
	.word 0x6420
	.word 0x6973
	.word 0x2037
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt168:
	.word 0x6b4c
	.word 0x6566
	.word 0x7420
	.word 0x6973
	.word 0x2038
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt169:
	.word 0x6b52
	.word 0x656e
	.word 0x616d
	.word 0x6520
	.word 0x6973
	.word 0x2039
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt170:
	.word 0x6b52
	.word 0x656e
	.word 0x4f6b
	.word 0x2069
	.word 0x7320
	.word 0x3130
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt171:
	.word 0x6b57
	.word 0x686f
	.word 0x2069
	.word 0x7320
	.word 0x3131
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt172:
	.word 0x6b4d
	.word 0x6170
	.word 0x2069
	.word 0x7320
	.word 0x3132
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt173:
	.word 0x6b52
	.word 0x6f6f
	.word 0x6d73
	.word 0x2069
	.word 0x7320
	.word 0x3133
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt174:
	.word 0x6b54
	.word 0x6f70
	.word 0x6963
	.word 0x2069
	.word 0x7320
	.word 0x3134
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt175:
	.word 0x6b41
	.word 0x6c6c
	.word 0x5768
	.word 0x6f20
	.word 0x6973
	.word 0x2031
	.word 0x3520
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt176:
	.word 0x6b48
	.word 0x6973
	.word 0x7420
	.word 0x6973
	.word 0x2031
	.word 0x3620
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt177:
	.word 0x6b44
	.word 0x6972
	.word 0x6563
	.word 0x7420
	.word 0x6973
	.word 0x2031
	.word 0x3720
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt178:
	.word 0x6b44
	.word 0x6972
	.word 0x476f
	.word 0x7420
	.word 0x6973
	.word 0x2031
	.word 0x3820
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt179:
	.word 0x6b44
	.word 0x6972
	.word 0x5365
	.word 0x6e74
	.word 0x2069
	.word 0x7320
	.word 0x3139
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt180:
	.word 0x6b44
	.word 0x6972
	.word 0x4261
	.word 0x6420
	.word 0x6973
	.word 0x2032
	.word 0x3020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt181:
	.word 0x6b54
	.word 0x726b
	.word 0x5361
	.word 0x6964
	.word 0x2069
	.word 0x7320
	.word 0x3531
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt182:
	.word 0x6b54
	.word 0x726b
	.word 0x526c
	.word 0x7920
	.word 0x6973
	.word 0x2035
	.word 0x3220
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt183:
	.word 0x6b54
	.word 0x726b
	.word 0x526c
	.word 0x4964
	.word 0x2069
	.word 0x7320
	.word 0x3533
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt184:
	.word 0x6b54
	.word 0x726b
	.word 0x4469
	.word 0x7220
	.word 0x6973
	.word 0x2035
	.word 0x3420
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt185:
	.word 0x6d61
	.word 0x7848
	.word 0x6f70
	.word 0x7320
	.word 0x6973
	.word 0x2033
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt186:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x3130
	.word 0x2069
	.word 0x6e74
	.word 0x6f20
	.word 0x6e6d
	.word 0x2831
	.word 0x3629
	.word 0x2020
	.word 0x2020
Lt187:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x3939
	.word 0x2069
	.word 0x6e74
	.word 0x6f20
	.word 0x6e6d
	.word 0x2831
	.word 0x3629
	.word 0x2020
	.word 0x2020
Lt188:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x3939
	.word 0x2069
	.word 0x6e74
	.word 0x6f20
	.word 0x7478
	.word 0x2836
	.word 0x3429
	.word 0x2020
	.word 0x2020
Lt189:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x3939
	.word 0x2069
	.word 0x6e74
	.word 0x6f20
	.word 0x6275
	.word 0x6628
	.word 0x3235
	.word 0x3629
	.word 0x2020
Lt190:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x3939
	.word 0x3920
	.word 0x696e
	.word 0x746f
	.word 0x2062
	.word 0x7566
	.word 0x2832
	.word 0x3536
	.word 0x2920
Lt191:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x3939
	.word 0x3920
	.word 0x696e
	.word 0x746f
	.word 0x2062
	.word 0x6967
	.word 0x4275
	.word 0x6620
	.word 0x2020
Lt192:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x3235
	.word 0x3620
	.word 0x696e
	.word 0x746f
	.word 0x2062
	.word 0x7566
	.word 0x2832
	.word 0x3536
	.word 0x2920
Lt193:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x3235
	.word 0x3720
	.word 0x696e
	.word 0x746f
	.word 0x2062
	.word 0x7566
	.word 0x2832
	.word 0x3536
	.word 0x2920
Lt194:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x3020
	.word 0x696e
	.word 0x746f
	.word 0x2062
	.word 0x7566
	.word 0x2020
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt195:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x2d31
	.word 0x2069
	.word 0x6e74
	.word 0x6f20
	.word 0x6275
	.word 0x6620
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt196:
	.word 0x636c
	.word 0x616d
	.word 0x7020
	.word 0x2d33
	.word 0x3230
	.word 0x3030
	.word 0x2069
	.word 0x6e74
	.word 0x6f20
	.word 0x6275
	.word 0x6620
	.word 0x2020
Lt197:
	.word 0x414c
Lt198:
	.word 0x4144
	.word 0x4452
	.word 0x2070
	.word 0x6172
	.word 0x616d
	.word 0x2020
Lt199:
	.word 0x4900
Lt200:
	.word 0x414c
Lt201:
	.word 0x2020
	.word 0x2041
	.word 0x4444
	.word 0x5220
	.word 0x6865
	.word 0x7265
	.word 0x2020
Lt202:
	.word 0x4900
Lt203:
	.word 0x414c
Lt204:
	.word 0x2400
Lt205:
	.word 0x7061
	.word 0x7261
	.word 0x6d20
	.word 0x6164
	.word 0x6472
	.word 0x203d
	.word 0x2068
	.word 0x6572
	.word 0x6520
	.word 0x6275
	.word 0x6620
	.word 0x2020
Lt206:
	.word 0x7061
	.word 0x7261
	.word 0x6d20
	.word 0x6164
	.word 0x6472
	.word 0x203d
	.word 0x2068
	.word 0x6572
	.word 0x6520
	.word 0x6e6d
	.word 0x2020
	.word 0x2020
Lt207:
	.word 0x7061
	.word 0x7261
	.word 0x6d20
	.word 0x6164
	.word 0x6472
	.word 0x203d
	.word 0x2068
	.word 0x6572
	.word 0x6520
	.word 0x6269
	.word 0x6742
	.word 0x7566
Lt208:
	.word 0x6275
	.word 0x6620
	.word 0x616e
	.word 0x6420
	.word 0x6e6d
	.word 0x2064
	.word 0x6966
	.word 0x6665
	.word 0x7220
	.word 0x2020
	.word 0x2020
	.word 0x2020
Lt209:
	.word 0x6e6d
	.word 0x2061
	.word 0x6e64
	.word 0x2062
	.word 0x6967
	.word 0x4275
	.word 0x6620
	.word 0x6469
	.word 0x6666
	.word 0x6572
	.word 0x2020
	.word 0x2020
Lt210:
	.word 0x414c
Lt211:
	.word 0x2400
Lt212:
	.word 0x414c
Lt213:
	.word 0x7061
	.word 0x7373
	.word 0x6564
	.word 0x2000
Lt214:
	.word 0x4900
Lt215:
	.word 0x414c
Lt216:
	.word 0x2020
	.word 0x2066
	.word 0x6169
	.word 0x6c65
	.word 0x6420
Lt217:
	.word 0x4900
Lt218:
	.word 0x414c
Lt219:
	.word 0x2400
Lt220:
	.word 0x414c
Lt221:
	.word 0x2a2a
	.word 0x2a20
	.word 0x5448
	.word 0x4520
	.word 0x434f
	.word 0x4445
	.word 0x4320
	.word 0x4953
	.word 0x2057
	.word 0x524f
	.word 0x4e47
	.word 0x202d
	.word 0x2064
	.word 0x6f20
	.word 0x6e6f
	.word 0x7420
	.word 0x6275
	.word 0x696c
	.word 0x6420
	.word 0x7468
	.word 0x6520
	.word 0x7072
	.word 0x6f64
	.word 0x7563
	.word 0x7424
Lt222:
	.word 0x414c
Lt223:
	.word 0x636f
	.word 0x6465
	.word 0x6320
	.word 0x6973
	.word 0x2067
	.word 0x6f6f
	.word 0x6424
