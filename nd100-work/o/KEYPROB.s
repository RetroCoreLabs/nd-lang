# module KEYPROB: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 601
Lv1:			# OBSST
	.space 120
Lv2:			# OBSA1
	.space 120
Lv3:			# OBSA2
	.space 120
Lv4:			# OBSA3
	.space 120
Lv5:			# OBSA4
	.space 120
Lv6:			# NOBS
	.word 0x0000
Lv7:			# PROBEMODE
	.word 0x0002
Lv8:			# PROBEARG4
	.word 0x0003
Lv9:			# ECHOTAB
	.space 8
Lv10:			# TERMTYPE
	.space 2
	.space 8
	.globl _KEYPROB
	.stabs "_KEYPROB",0x2a,0,0,0
_KEYPROB:
	sax 0
	jpl i Lp0
	.word 10
	.word Lv0
	.word 601
	.word 0
	.word 0
	jpl i Lp1
	jpl i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp3
	jpl i Lp2
	.word 0154760
	std i Lp4
	saa 1
	sta ,b -122
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd Lp5
	rand st dd
	rand sl da
	skp da ueq
	skp dd eql
	jmp Ll1
	stz ,b -122
Ll1:
Ll0:
	ldd i Lp4
	copy sd dt
	copy sa dl
	ldd Lp7
	rand st dd
	rand sl da
	skp da ueq
	skp dd eql
	jmp Ll3
	stz ,b -122
Ll3:
Ll2:
	lda ,b -122
	jaf Ll5
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp10
	stf ,x 7
	saa 32
	swap cld sa dd
	ldt Lp11
	stf ,x 10
	jpl i Lp12
	jpl i Lp2
	jmp i Lp13
Ll5:
Ll4:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	stz ,x 8
	saa 51
	swap cld sa dd
	ldt Lp14
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp15
	stf ,x 12
	jpl i Lp16
	jpl i Lp2
	saa 2
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	stz ,x 8
	saa 47
	swap cld sa dd
	ldt Lp17
	stf ,x 9
	saa -1
	swap cld sa dd
	ldt Lp18
	stf ,x 12
	jpl i Lp16
	jpl i Lp2
	jpl i Lp19
	jpl i Lp2
	sta ,b -120
	saa 1
	ldx ,b -126
	sta ,x 6
	saa -1
	sta ,x 7
	saa 127
	swap cld sa dd
	ldt Lp20
	stf ,x 8
	jpl i Lp21
	jpl i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp22
	jpl i Lp2
Ll7:
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp23
	jpl i Lp2
	sta ,b -121
	skp gre sa
	jmp Ll10
	saa 5
	ldx ,b -126
	sta ,x 6
	saa 1
	sta ,x 7
	jpl i Lp25
	jpl i Lp2
	jmp Ll9
Ll10:
	saa 1
	sta ,b -119
	lda i Lp27
	jmp Lk0
Lp0:	.word _5INIT
Lp1:	.word _BLANKSC
Lp2:	.word _5ERET
Lp3:	.word _MON16
Lp4:	.word Lv10
Lp5:	.word 0
	.word 16384
Lp7:	.word 0
	.word 2048
Lp10:	.word Lt0
Lp11:	.word Lt1
Lp12:	.word _5UTBY
Lp13:	.word Ll6
Lp14:	.word Lt2
Lp15:	.word Lt3
Lp16:	.word _BYTDIS
Lp17:	.word Lt4
Lp18:	.word Lt5
Lp19:	.word _VTWBUF
Lp20:	.word Lv9
Lp21:	.word _MON3
Lp22:	.word _MON71
Lp23:	.word _MON66
Lp25:	.word _MN104
Lp27:	.word Lv7
Lk0:
	sta ,b -118
	stz ,b -117
	lda i Lp28
	sta ,b -116
	lda ,b -119
	ldx ,b -126
	sta ,x 6
	lda ,b -118
	sta ,x 7
	lda ,b -116
	sta ,x 9
	jpl i Lp29
	jpl i Lp2
	sta ,b -113
	ldx ,b -126
	lda ,x 8
	sta ,b -117
	lda ,b -113
	sta ,b -120
	lda i Lp31
	sat 120
	skp da lst st
	jmp Ll12
	lda ,b -120
	ldx i Lp31
	sta ,x i Lp33
	lda ,b -119
	sta ,x i Lp34
	lda ,b -118
	sta ,x i Lp35
	lda ,b -117
	sta ,x i Lp36
	lda ,b -116
	sta ,x i Lp37
	copy ad1 sx da
	sta i Lp31
Ll12:
Ll11:
	lda ,b -119
	sat 81
	skp da ueq st
	jmp Ll29
	sat 113
	skp da eql st
	jmp Ll14
Ll29:
	jmp Ll6
Ll14:
Ll13:
	lda ,b -117
	sat 81
	skp da ueq st
	jmp Ll30
	sat 113
	skp da eql st
	jmp Ll16
Ll30:
	jmp Ll6
Ll16:
Ll15:
	lda ,b -120
	sat 81
	skp da ueq st
	jmp Ll31
	sat 113
	skp da eql st
	jmp Ll18
Ll31:
	jmp Ll6
Ll18:
Ll17:
	lda i Lp31
	sat 120
	skp da gre st
	jmp Ll20
	jmp Ll6
Ll20:
Ll19:
Ll9:
	jmp Ll7
Ll8:
Ll6:
	jpl i Lp1
	jpl i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	stz ,x 7
	saa 127
	swap cld sa dd
	ldt Lp20
	stf ,x 8
	jpl i Lp21
	jpl i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp48
	jpl i Lp2
	jpl i Lp49
	jpl i Lp2
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp50
	stf ,x 7
	saa 31
	swap cld sa dd
	ldt Lp51
	stf ,x 10
	jpl i Lp12
	jpl i Lp2
	lda i Lp31
	skp lst sa
	jmp Ll22
	aaa -1
	sta ,b -114
	stz ,b -115
	copy sa dt
	lda ,b -115
	skp dt gre sa
	jmp Ll26
Ll25:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp55
	stf ,x 7
	lda ,b -115
	.word 0154760
	std ,x 10
	jpl i Lp62
	jpl i Lp60
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp57
	jmp Lk1
Lp28:	.word Lv8
Lp29:	.word _VTINBT
Lp30:	.word _5ERET
Lp31:	.word Lv6
Lp33:	.word Lv1
Lp34:	.word Lv2
Lp35:	.word Lv3
Lp36:	.word Lv4
Lp37:	.word Lv5
Lp48:	.word _MON72
Lp49:	.word _RESETSC
Lp50:	.word Lt6
Lp51:	.word Lt7
Lp55:	.word Lt8
Lp56:	.word _5UTI4
Lp57:	.word Lt9
Lk1:
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp58
	stf ,x 10
	jpl i Lp59
	jpl i Lp30
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 0
	swap cld sa dd
	ldt Lp61
	stf ,x 7
	ldx ,b -115
	lda ,x i Lp36
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp56
	jpl i Lp30
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp63
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp64
	stf ,x 10
	jpl i Lp59
	jpl i Lp30
	lda ,b -115
	aaa 1
	.word 0154760
	sat 10
	rdiv st
	copy sd da
	jaf Ll28
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp66
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp67
	stf ,x 10
	jpl i Lp59
	jpl i Lp30
Ll28:
Ll27:
	ldx ,b -115
	copy ad1 sx da
	sta ,b -115
	ldt ,b -114
	skp dx eql st
	jmp Ll25
Ll26:
Ll23:
Ll24:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp68
	stf ,x 7
	saa 0
	swap cld sa dd
	ldt Lp69
	stf ,x 10
	jpl i Lp59
	jpl i Lp30
Ll22:
Ll21:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp70
	stf ,x 7
	saa 21
	swap cld sa dd
	ldt Lp71
	stf ,x 10
	jpl i Lp59
	jpl i Lp30
	jpl i Lp72
Lp58:	.word Lt10
Lp59:	.word _5UTBY
Lp60:	.word _5ERET
Lp61:	.word Lt11
Lp62:	.word _5UTI4
Lp63:	.word Lt12
Lp64:	.word Lt13
Lp66:	.word Lt14
Lp67:	.word Lt15
Lp68:	.word Lt16
Lp69:	.word Lt17
Lp70:	.word Lt18
Lp71:	.word Lt19
Lp72:	.word _5QUIT
Lt0:
	.word 0x414c
Lt1:
	.word 0x4b45
	.word 0x5950
	.word 0x524f
	.word 0x4220
	.word 0x6e65
	.word 0x6564
	.word 0x7320
	.word 0x6120
	.word 0x7363
	.word 0x7265
	.word 0x656e
	.word 0x2074
	.word 0x6572
	.word 0x6d69
	.word 0x6e61
	.word 0x6c2e
	.word 0x2400
Lt2:
	.word 0x4b45
	.word 0x5950
	.word 0x524f
	.word 0x4220
	.word 0x2d20
	.word 0x7072
	.word 0x6573
	.word 0x7320
	.word 0x6b65
	.word 0x7973
	.word 0x2c20
	.word 0x5041
	.word 0x4745
	.word 0x2055
	.word 0x502c
	.word 0x2050
	.word 0x4147
	.word 0x4520
	.word 0x444f
	.word 0x574e
	.word 0x2e20
	.word 0x5120
	.word 0x746f
	.word 0x2073
	.word 0x746f
	.word 0x702e
Lt3:
Lt4:
	.word 0x4e6f
	.word 0x7468
	.word 0x696e
	.word 0x6720
	.word 0x6973
	.word 0x2065
	.word 0x6368
	.word 0x6f65
	.word 0x642e
	.word 0x2052
	.word 0x6573
	.word 0x756c
	.word 0x7473
	.word 0x2070
	.word 0x7269
	.word 0x6e74
	.word 0x206f
	.word 0x6e20
	.word 0x7468
	.word 0x6520
	.word 0x7761
	.word 0x7920
	.word 0x6f75
	.word 0x742e
Lt5:
Lt6:
	.word 0x414c
Lt7:
	.word 0x4b45
	.word 0x5920
	.word 0x434f
	.word 0x4445
	.word 0x5320
	.word 0x696e
	.word 0x2074
	.word 0x6865
	.word 0x206f
	.word 0x7264
	.word 0x6572
	.word 0x2070
	.word 0x7265
	.word 0x7373
	.word 0x6564
	.word 0x3a24
Lt8:
	.word 0x4900
Lt9:
	.word 0x414c
Lt10:
	.word 0x3d00
Lt11:
	.word 0x4900
Lt12:
	.word 0x414c
Lt13:
	.word 0x2000
Lt14:
	.word 0x414c
Lt15:
	.word 0x2400
Lt16:
	.word 0x414c
Lt17:
	.word 0x2400
Lt18:
	.word 0x414c
Lt19:
	.word 0x2d20
	.word 0x4558
	.word 0x4954
	.word 0x2066
	.word 0x726f
	.word 0x6d20
	.word 0x4b45
	.word 0x5950
	.word 0x524f
	.word 0x4220
	.word 0x2d24
