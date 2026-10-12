# module CHATCTST: ND-100 code for nd100-as, written by plancc
	.text
Lv9:			# STACK
	.space 1001
Lv10:			# PASSED
	.word 0x0000
Lv11:			# FAILED
	.word 0x0000
Lr5:			# CHECK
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
Lp2:	.word Lv10
Lp3:	.word Lt0
Lp4:	.word Lt1
Lp5:	.word _5UTBY
Lp6:	.word _5ERET
Lp7:	.word Lt2
Lp8:	.word Lt3
Lp9:	.word Lt4
Lp10:	.word _5LEAV
Lp11:	.word Lv11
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
Lr6:			# ATCOL
Ll5:
	copy ad1 sl dx
	jpl i Lp28
	.word 8
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp29
	jpl i Lp30
	sta ,b -116
	mpy Lp31
	sta ,b -116
	aaa 20
	add ,b -121
	copy sa dx
	ldt Lp32
	lbyt
	sax 0
	ldt ,b -120
	sta ,b -115
	lbyt
	copy sa dt
	lda ,b -115
	skp da eql st
	jmp Ll4
	saa 1
	jpl i Lp34
Ll4:
Ll3:
	saa 0
	jpl i Lp34
Lp28:	.word _5ENTR
Lp29:	.word _SLOTAT
Lp30:	.word _5ERET
Lp31:	.word 77
Lp32:	.word _CACHE
Lp34:	.word _5LEAV
	.space 8
	.globl _CHATCAC
	.stabs "_CHATCAC",0x2a,0,0,0
_CHATCAC:
	sax 0
	jpl i Lp35
	.word 37
	.word Lv9
	.word 1001
	.word 0
	.word 0
	copy sb da
	aaa -109
	sta ,b -116
	aaa 2
	sta ,b -115
	aaa 2
	sta ,b -114
	aaa 2
	sta ,b -119
	aaa 2
	sta ,b -118
	aaa 2
	sta ,b -117
	aaa 2
	sta ,b -113
	aaa 2
	sta ,b -112
	aaa 2
	sta ,b -111
	aaa 2
	sta ,b -122
	aaa 2
	sta ,b -121
	aaa 2
	sta ,b -120
	saa 2
	swap cld sa dd
	ldt Lp36
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -122
	stf ,x 9
	ldd Lp37
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp40
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -121
	stf ,x 9
	ldd Lp41
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp42
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -120
	stf ,x 9
	ldd Lp43
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp44
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -119
	stf ,x 9
	ldd Lp45
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp46
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -118
	stf ,x 9
	ldd Lp47
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp48
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -117
	stf ,x 9
	ldd Lp49
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp50
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -116
	stf ,x 9
	ldd Lp51
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp52
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -115
	stf ,x 9
	jmp Lk3
Lp35:	.word _5INIT
Lp36:	.word Lt16
Lp37:	.word 1
	.word 1
Lp38:	.word _5MOVE
Lp39:	.word _5ERET
Lp40:	.word Lt17
Lp41:	.word 1
	.word 1
Lp42:	.word Lt18
Lp43:	.word 1
	.word 1
Lp44:	.word Lt19
Lp45:	.word 1
	.word 1
Lp46:	.word Lt20
Lp47:	.word 1
	.word 1
Lp48:	.word Lt21
Lp49:	.word 1
	.word 1
Lp50:	.word Lt22
Lp51:	.word 1
	.word 1
Lp52:	.word Lt23
Lk3:
	ldd Lp53
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp56
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -114
	stf ,x 9
	ldd Lp57
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp58
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -113
	stf ,x 9
	ldd Lp59
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp60
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -112
	stf ,x 9
	ldd Lp61
	jpl i Lp38
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt Lp62
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -111
	stf ,x 9
	ldd Lp63
	jpl i Lp38
	jpl i Lp39
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp64
	stf ,x 7
	saa 39
	swap cld sa dd
	ldt Lp65
	stf ,x 10
	jpl i Lp66
	jpl i Lp39
	saa 22
	swap cld sa dd
	ldt Lp67
	ldx ,b -126
	stf ,x 6
	lda i Lp68
	sta ,x 9
	stz ,x 10
	jpl i Lp69
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt ,b -122
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -119
	stf ,x 9
	jpl i Lp70
	jpl i Lp39
	saa 17
	swap cld sa dd
	ldt Lp71
	ldx ,b -126
	stf ,x 6
	lda i Lp68
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp69
	jpl i Lp39
	saa 2
	swap cld sa dd
	ldt ,b -121
	ldx ,b -126
	stf ,x 6
	saa 2
	swap cld sa dd
	ldt ,b -118
	stf ,x 9
	jpl i Lp70
	jpl i Lp39
	saa 17
	swap cld sa dd
	ldt Lp72
	ldx ,b -126
	stf ,x 6
	lda i Lp68
	sta ,x 9
	saa 2
	sta ,x 10
	jpl i Lp69
	jpl i Lp55
	saa 2
	swap cld sa dd
	ldt ,b -120
	ldx ,b -126
	stf ,x 6
	jmp Lk4
Lp53:	.word 1
	.word 1
Lp55:	.word _5ERET
Lp56:	.word Lt24
Lp57:	.word 1
	.word 1
Lp58:	.word Lt25
Lp59:	.word 1
	.word 1
Lp60:	.word Lt26
Lp61:	.word 1
	.word 1
Lp62:	.word Lt27
Lp63:	.word 1
	.word 1
Lp64:	.word Lt28
Lp65:	.word Lt29
Lp66:	.word _5UTBY
Lp67:	.word Lt30
Lp68:	.word _CACHECO
Lp69:	.word Lr5
Lp70:	.word _ADDSAID
Lp71:	.word Lt31
Lp72:	.word Lt32
Lk4:
	saa 2
	swap cld sa dd
	ldt ,b -117
	stf ,x 9
	jpl i Lp70
	jpl i Lp55
	saa 17
	swap cld sa dd
	ldt Lp75
	ldx ,b -126
	stf ,x 6
	lda i Lp68
	sta ,x 9
	saa 3
	sta ,x 10
	jpl i Lp69
	jpl i Lp55
	saa 25
	swap cld sa dd
	ldt Lp77
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	copy sa dx
	stz ,x 6
	stz ,x 7
	saa 0
	swap cld sa dd
	ldt Lp78
	stf ,x 8
	jpl i Lp79
	jpl i Lp55
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp69
	jpl i Lp55
	saa 25
	swap cld sa dd
	ldt Lp80
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 1
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 0
	swap cld sa dd
	ldt Lp81
	stf ,x 8
	jpl i Lp79
	jpl i Lp55
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp69
	jpl i Lp55
	saa 25
	swap cld sa dd
	ldt Lp82
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 2
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 0
	swap cld sa dd
	ldt Lp83
	stf ,x 8
	jpl i Lp79
	jpl i Lp55
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp69
	jpl i Lp55
	saa 25
	swap cld sa dd
	ldt Lp84
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	copy sa dx
	stz ,x 6
	stz ,x 7
	saa 0
	swap cld sa dd
	ldt Lp85
	stf ,x 8
	jpl i Lp79
	jpl i Lp74
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jmp Lk5
Lp74:	.word _5ERET
Lp75:	.word Lt33
Lp77:	.word Lt34
Lp78:	.word Lt35
Lp79:	.word Lr6
Lp80:	.word Lt36
Lp81:	.word Lt37
Lp82:	.word Lt38
Lp83:	.word Lt39
Lp84:	.word Lt40
Lp85:	.word Lt41
Lk5:
	jpl i Lp86
	jpl i Lp74
	saa 25
	swap cld sa dd
	ldt Lp88
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 2
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 0
	swap cld sa dd
	ldt Lp89
	stf ,x 8
	jpl i Lp79
	jpl i Lp74
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp86
	jpl i Lp74
	saa 25
	swap cld sa dd
	ldt Lp91
	ldx ,b -126
	stf ,x 6
	sax 1
	lda ,x i Lp92
	ldx ,b -126
	sta ,x 9
	saa 3
	sta ,x 10
	jpl i Lp86
	jpl i Lp74
	saa 22
	swap cld sa dd
	ldt Lp93
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	copy sa dx
	stz ,x 6
	jpl i Lp94
	jpl i Lp74
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp86
	jpl i Lp74
	saa 22
	swap cld sa dd
	ldt Lp95
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp94
	jpl i Lp74
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp86
	jpl i Lp74
	saa 22
	swap cld sa dd
	ldt Lp96
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp94
	jpl i Lp74
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	saa 2
	sta ,x 10
	jpl i Lp86
	jpl i Lp74
	saa 22
	swap cld sa dd
	ldt Lp97
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 3
	ldx ,b -126
	sta ,x 6
	jmp Lk6
Lp86:	.word Lr5
Lp88:	.word Lt42
Lp89:	.word Lt43
Lp91:	.word Lt44
Lp92:	.word _WINTOTA
Lp93:	.word Lt45
Lp94:	.word _WANTFOR
Lp95:	.word Lt46
Lp96:	.word Lt47
Lp97:	.word Lt48
Lk6:
	jpl i Lp94
	jpl i Lp99
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	saa -1
	sta ,x 10
	jpl i Lp86
	jpl i Lp99
	saa 23
	swap cld sa dd
	ldt Lp101
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 16
	ldx ,b -126
	sta ,x 6
	jpl i Lp94
	jpl i Lp99
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	saa -1
	sta ,x 10
	jpl i Lp86
	jpl i Lp99
	saa 1
	sta i Lp102
	lda Lp103
	swap cld sa dd
	ldt Lp104
	ldx ,b -126
	stf ,x 6
	lda i Lp105
	sta ,x 9
	saa 2
	swap cld sa dd
	ldt ,b -116
	stf ,x 10
	saa 3
	sta ,x 13
	saa 2
	swap cld sa dd
	ldt ,b -113
	stf ,x 14
	saa 3
	sta ,x 17
	lda Lp106
	sta ,x 18
	jpl i Lp107
	jpl i Lp99
	sta i Lp108
	jpl i Lp109
	jpl i Lp99
	saa 17
	swap cld sa dd
	ldt Lp110
	ldx ,b -126
	stf ,x 6
	lda i Lp111
	sta ,x 9
	saa 4
	sta ,x 10
	jpl i Lp86
	jpl i Lp99
	lda Lp103
	swap cld sa dd
	ldt Lp104
	ldx ,b -126
	stf ,x 6
	lda i Lp105
	sta ,x 9
	saa 2
	swap cld sa dd
	ldt ,b -115
	stf ,x 10
	saa 3
	sta ,x 13
	saa 2
	swap cld sa dd
	ldt ,b -112
	stf ,x 14
	saa 3
	sta ,x 17
	lda Lp112
	sta ,x 18
	jpl i Lp107
	jpl i Lp99
	sta i Lp108
	jpl i Lp109
	jpl i Lp99
	saa 17
	swap cld sa dd
	ldt Lp113
	ldx ,b -126
	stf ,x 6
	lda i Lp111
	sta ,x 9
	saa 5
	sta ,x 10
	jpl i Lp86
	jpl i Lp99
	lda Lp103
	swap cld sa dd
	ldt Lp104
	ldx ,b -126
	stf ,x 6
	lda i Lp105
	sta ,x 9
	saa 2
	swap cld sa dd
	ldt ,b -114
	stf ,x 10
	jmp Lk7
Lp99:	.word _5ERET
Lp101:	.word Lt49
Lp102:	.word _SCREENO
Lp103:	.word 255
Lp104:	.word _INBUF
Lp105:	.word _KSAID
Lp106:	.word 256
Lp107:	.word _CMENC
Lp108:	.word _READLEN
Lp109:	.word _SHOWARR
Lp110:	.word Lt50
Lp111:	.word _CACHECO
Lp112:	.word 256
Lp113:	.word Lt51
Lk7:
	saa 3
	sta ,x 13
	saa 2
	swap cld sa dd
	ldt ,b -111
	stf ,x 14
	saa 3
	sta ,x 17
	lda Lp114
	sta ,x 18
	jpl i Lp107
	jpl i Lp99
	sta i Lp108
	jpl i Lp109
	jpl i Lp99
	saa 17
	swap cld sa dd
	ldt Lp118
	ldx ,b -126
	stf ,x 6
	lda i Lp111
	sta ,x 9
	saa 6
	sta ,x 10
	jpl i Lp119
	jpl i Lp99
	saa 31
	swap cld sa dd
	ldt Lp120
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 3
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 0
	swap cld sa dd
	ldt Lp121
	stf ,x 8
	jpl i Lp122
	jpl i Lp99
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp119
	jpl i Lp99
	saa 31
	swap cld sa dd
	ldt Lp123
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 4
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 0
	swap cld sa dd
	ldt Lp124
	stf ,x 8
	jpl i Lp122
	jpl i Lp99
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp119
	jpl i Lp99
	saa 31
	swap cld sa dd
	ldt Lp125
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 5
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 0
	swap cld sa dd
	ldt Lp126
	stf ,x 8
	jpl i Lp122
	jpl i Lp99
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	saa 1
	sta ,x 10
	jpl i Lp119
	jpl i Lp99
	saa 31
	swap cld sa dd
	ldt Lp127
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 3
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 0
	swap cld sa dd
	ldt Lp128
	stf ,x 8
	jpl i Lp122
	jpl i Lp116
	sta ,b -110
	jmp Lk8
Lp114:	.word 256
Lp116:	.word _5ERET
Lp118:	.word Lt52
Lp119:	.word Lr5
Lp120:	.word Lt53
Lp121:	.word Lt54
Lp122:	.word Lr6
Lp123:	.word Lt55
Lp124:	.word Lt56
Lp125:	.word Lt57
Lp126:	.word Lt58
Lp127:	.word Lt59
Lp128:	.word Lt60
Lk8:
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp119
	jpl i Lp116
	saa 31
	swap cld sa dd
	ldt Lp131
	ldx ,b -126
	stf ,x 6
	copy sx da
	aaa 9
	sta ,b -126
	saa 5
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 0
	swap cld sa dd
	ldt Lp132
	stf ,x 8
	jpl i Lp122
	jpl i Lp116
	sta ,b -110
	lda ,b -126
	aaa -9
	sta ,b -126
	lda ,b -110
	ldx ,b -126
	sta ,x 9
	stz ,x 10
	jpl i Lp119
	jpl i Lp116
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
	jpl i Lp154
	jpl i Lp116
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp137
	stf ,x 7
	saa 6
	swap cld sa dd
	ldt Lp138
	stf ,x 10
	jpl i Lp154
	jpl i Lp116
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp139
	stf ,x 7
	lda i Lp140
	.word 0154760
	std ,x 10
	jpl i Lp141
	jpl i Lp116
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp142
	stf ,x 7
	saa 8
	swap cld sa dd
	ldt Lp143
	stf ,x 10
	jpl i Lp154
	jpl i Lp116
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp144
	stf ,x 7
	lda i Lp145
	.word 0154760
	std ,x 10
	jpl i Lp141
	jpl i Lp116
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp146
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp147
	stf ,x 10
	jpl i Lp154
	jpl i Lp116
	lda i Lp145
	jaf Ll7
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp149
	stf ,x 7
	saa 13
	swap cld sa dd
	ldt Lp150
	stf ,x 10
	jpl i Lp154
	jpl i Lp155
	jmp Ll6
Ll7:
	saa 1
	jmp Lk9
Lp130:	.word _5ERET
Lp131:	.word Lt61
Lp132:	.word Lt62
Lp134:	.word Lt63
Lp135:	.word Lt64
Lp136:	.word _5UTBY
Lp137:	.word Lt65
Lp138:	.word Lt66
Lp139:	.word Lt67
Lp140:	.word Lv10
Lp141:	.word _5UTI4
Lp142:	.word Lt68
Lp143:	.word Lt69
Lp144:	.word Lt70
Lp145:	.word Lv11
Lp146:	.word Lt71
Lp147:	.word Lt72
Lp149:	.word Lt73
Lp150:	.word Lt74
Lk9:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp152
	stf ,x 7
	saa 27
	swap cld sa dd
	ldt Lp153
	stf ,x 10
	jpl i Lp136
	jpl i Lp130
Ll6:
	jpl i Lp156
Lp152:	.word Lt75
Lp153:	.word Lt76
Lp154:	.word _5UTBY
Lp155:	.word _5ERET
Lp156:	.word _5QUIT
Lt16:
	.word 0x4141
	.word 0x4100
Lt17:
	.word 0x4242
	.word 0x4200
Lt18:
	.word 0x4343
	.word 0x4300
Lt19:
	.word 0x6f6e
	.word 0x6500
Lt20:
	.word 0x7477
	.word 0x6f00
Lt21:
	.word 0x7369
	.word 0x7800
Lt22:
	.word 0x4444
	.word 0x4400
Lt23:
	.word 0x4545
	.word 0x4500
Lt24:
	.word 0x4646
	.word 0x4600
Lt25:
	.word 0x7465
	.word 0x6e00
Lt26:
	.word 0x6675
	.word 0x6e00
Lt27:
	.word 0x7769
	.word 0x6e00
Lt28:
	.word 0x414c
Lt29:
	.word 0x4348
	.word 0x4154
	.word 0x4354
	.word 0x5354
	.word 0x202d
	.word 0x2074
	.word 0x6865
	.word 0x2072
	.word 0x6f6f
	.word 0x6d20
	.word 0x6361
	.word 0x6368
	.word 0x652c
	.word 0x2069
	.word 0x6e20
	.word 0x6973
	.word 0x6f6c
	.word 0x6174
	.word 0x696f
	.word 0x6e24
Lt30:
	.word 0x6361
	.word 0x6368
	.word 0x6543
	.word 0x6f75
	.word 0x6e74
	.word 0x2073
	.word 0x7461
	.word 0x7274
	.word 0x7320
	.word 0x656d
	.word 0x7074
	.word 0x7900
Lt31:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x6669
	.word 0x7273
	.word 0x7420
	.word 0x6164
	.word 0x6420
	.word 0x2020
Lt32:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7365
	.word 0x636f
	.word 0x6e64
	.word 0x2061
	.word 0x6464
	.word 0x2020
Lt33:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7468
	.word 0x6972
	.word 0x6420
	.word 0x6164
	.word 0x6420
	.word 0x2020
Lt34:
	.word 0x736c
	.word 0x6f74
	.word 0x2030
	.word 0x2073
	.word 0x7461
	.word 0x7274
	.word 0x7320
	.word 0x7769
	.word 0x7468
	.word 0x206f
	.word 0x2028
	.word 0x6f6e
	.word 0x6529
Lt35:
	.word 0x6f00
Lt36:
	.word 0x736c
	.word 0x6f74
	.word 0x2031
	.word 0x2073
	.word 0x7461
	.word 0x7274
	.word 0x7320
	.word 0x7769
	.word 0x7468
	.word 0x2074
	.word 0x2028
	.word 0x7477
	.word 0x6f29
Lt37:
	.word 0x7400
Lt38:
	.word 0x736c
	.word 0x6f74
	.word 0x2032
	.word 0x2073
	.word 0x7461
	.word 0x7274
	.word 0x7320
	.word 0x7769
	.word 0x7468
	.word 0x2073
	.word 0x2028
	.word 0x7369
	.word 0x7829
Lt39:
	.word 0x7300
Lt40:
	.word 0x736c
	.word 0x6f74
	.word 0x2030
	.word 0x2069
	.word 0x7320
	.word 0x6e6f
	.word 0x7420
	.word 0x736c
	.word 0x6f74
	.word 0x2032
	.word 0x7320
	.word 0x7465
	.word 0x7874
Lt41:
	.word 0x7300
Lt42:
	.word 0x736c
	.word 0x6f74
	.word 0x2032
	.word 0x2069
	.word 0x7320
	.word 0x6e6f
	.word 0x7420
	.word 0x736c
	.word 0x6f74
	.word 0x2030
	.word 0x7320
	.word 0x7465
	.word 0x7874
Lt43:
	.word 0x6f00
Lt44:
	.word 0x7769
	.word 0x6e54
	.word 0x6f74
	.word 0x616c
	.word 0x2063
	.word 0x6f75
	.word 0x6e74
	.word 0x6564
	.word 0x2061
	.word 0x6c6c
	.word 0x2074
	.word 0x6872
	.word 0x6565
Lt45:
	.word 0x726f
	.word 0x7720
	.word 0x3020
	.word 0x7761
	.word 0x6e74
	.word 0x7320
	.word 0x6c69
	.word 0x6e65
	.word 0x2030
	.word 0x2020
	.word 0x2020
	.word 0x2000
Lt46:
	.word 0x726f
	.word 0x7720
	.word 0x3120
	.word 0x7761
	.word 0x6e74
	.word 0x7320
	.word 0x6c69
	.word 0x6e65
	.word 0x2031
	.word 0x2020
	.word 0x2020
	.word 0x2000
Lt47:
	.word 0x726f
	.word 0x7720
	.word 0x3220
	.word 0x7761
	.word 0x6e74
	.word 0x7320
	.word 0x6c69
	.word 0x6e65
	.word 0x2032
	.word 0x2020
	.word 0x2020
	.word 0x2000
Lt48:
	.word 0x726f
	.word 0x7720
	.word 0x3320
	.word 0x7761
	.word 0x6e74
	.word 0x7320
	.word 0x6e6f
	.word 0x7468
	.word 0x696e
	.word 0x6720
	.word 0x7965
	.word 0x7400
Lt49:
	.word 0x726f
	.word 0x7720
	.word 0x3136
	.word 0x2077
	.word 0x616e
	.word 0x7473
	.word 0x206e
	.word 0x6f74
	.word 0x6869
	.word 0x6e67
	.word 0x2079
	.word 0x6574
Lt50:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7769
	.word 0x7265
	.word 0x206d
	.word 0x7367
	.word 0x2031
	.word 0x2020
Lt51:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7769
	.word 0x7265
	.word 0x206d
	.word 0x7367
	.word 0x2032
	.word 0x2020
Lt52:
	.word 0x6166
	.word 0x7465
	.word 0x7220
	.word 0x7769
	.word 0x7265
	.word 0x206d
	.word 0x7367
	.word 0x2033
	.word 0x2020
Lt53:
	.word 0x7769
	.word 0x7265
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x3320
	.word 0x6973
	.word 0x2074
	.word 0x656e
	.word 0x2028
	.word 0x6e6f
	.word 0x7420
	.word 0x6675
	.word 0x6e2f
	.word 0x7769
	.word 0x6e29
Lt54:
	.word 0x7400
Lt55:
	.word 0x7769
	.word 0x7265
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x3420
	.word 0x6973
	.word 0x2066
	.word 0x756e
	.word 0x2028
	.word 0x6e6f
	.word 0x7420
	.word 0x7465
	.word 0x6e2f
	.word 0x7769
	.word 0x6e29
Lt56:
	.word 0x6600
Lt57:
	.word 0x7769
	.word 0x7265
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x3520
	.word 0x6973
	.word 0x2077
	.word 0x696e
	.word 0x2028
	.word 0x6e6f
	.word 0x7420
	.word 0x7465
	.word 0x6e2f
	.word 0x6675
	.word 0x6e29
Lt58:
	.word 0x7700
Lt59:
	.word 0x7769
	.word 0x7265
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x3320
	.word 0x6973
	.word 0x206e
	.word 0x6f74
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x3573
	.word 0x2074
	.word 0x6578
	.word 0x7420
Lt60:
	.word 0x7700
Lt61:
	.word 0x7769
	.word 0x7265
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x3520
	.word 0x6973
	.word 0x206e
	.word 0x6f74
	.word 0x2073
	.word 0x6c6f
	.word 0x7420
	.word 0x3373
	.word 0x2074
	.word 0x6578
	.word 0x7420
Lt62:
	.word 0x7400
Lt63:
	.word 0x414c
Lt64:
	.word 0x2400
Lt65:
	.word 0x414c
Lt66:
	.word 0x7061
	.word 0x7373
	.word 0x6564
	.word 0x2000
Lt67:
	.word 0x4900
Lt68:
	.word 0x414c
Lt69:
	.word 0x2020
	.word 0x6661
	.word 0x696c
	.word 0x6564
	.word 0x2000
Lt70:
	.word 0x4900
Lt71:
	.word 0x414c
Lt72:
	.word 0x2400
Lt73:
	.word 0x414c
Lt74:
	.word 0x6361
	.word 0x6368
	.word 0x6520
	.word 0x6973
	.word 0x2067
	.word 0x6f6f
	.word 0x6424
Lt75:
	.word 0x414c
Lt76:
	.word 0x4341
	.word 0x4348
	.word 0x4520
	.word 0x4953
	.word 0x2042
	.word 0x524f
	.word 0x4b45
	.word 0x4e20
	.word 0x2d20
	.word 0x7365
	.word 0x6520
	.word 0x6162
	.word 0x6f76
	.word 0x6524
