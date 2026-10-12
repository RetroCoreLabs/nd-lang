# module PQ2: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# HDEV
	.space 8
Lv2:			# HUSER
	.word 0x5359
	.word 0x5354
	.word 0x454d
	.word 0x2020
Lv3:			# HNAME
	.space 11
Lv4:			# LENU
	.word 0x0008
Lv5:			# HSTEM
	.word 0x4348
	.word 0x4154
	.word 0x4800
Lv6:			# HTYPE
	.word 0x4441
	.word 0x5441
Lv7:			# DZERO
	.word 0x0030
Lv8:			# G
	.space 1
Lr0:			# M50
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 8
	lda ,b -116
	ldt ,b -120
	skp dt lst sa
	jmp Ll1
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -120
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word _5ERET
Lp3:	.word _5LEAV
Lr1:			# MKFILE
Ll3:
	copy ad1 sl dx
	jpl i Lp4
	.word 1
	lda ,b -122
	sta i Lp5
	jpl i Lp6
Lp4:	.word _5ENTR
Lp5:	.word Lv8
Lp6:	.word _5LEAV
Lr2:			# HO
Ll24:
	copy ad1 sl dx
	jpl i Lp7
	.word 10
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll5
	saa 0
	jpl i Lp9
Ll5:
Ll4:
	ldx ,b -122
	lda ,x i Lp10
	jaz Ll7
	lda ,x i Lp10
	jpl i Lp25
Ll7:
Ll6:
	saa 1
	sta ,b -119
	ldt i Lp12
	skp dt gre sa
	jmp Ll11
Ll10:
	ldx ,b -119
	aax -1
	stx ,b -117
	ldx ,b -119
	aax -1
	stx ,b -116
	ldx ,b -117
	ldt Lp14
	lbyt
	ldx ,b -116
	ldt Lp15
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp12
	skp dx eql st
	jmp Ll10
Ll11:
Ll8:
Ll9:
	saa 1
	sta ,b -119
Ll14:
	ldx ,b -119
	aax -1
	lda i Lp12
	add ,b -119
	aaa -1
	sta ,b -117
	ldt Lp16
	lbyt
	ldx ,b -117
	ldt Lp15
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	sat 5
	skp dx eql st
	jmp Ll14
Ll15:
Ll12:
Ll13:
	lda i Lp17
	add ,b -122
	ldx i Lp12
	aax 5
	ldt Lp15
	sbyt
	stz ,b -120
	jmp Ll16
Ll17:
	copy sl dx
	stx ,b -117
	sta ,b -123
	saa 1
	sta ,b -118
	jmp i ,b -117
Ll16:
	stz ,b -118
	lda i Lp12
	aaa 5
	swap cld sa dd
	ldt Lp15
	stf ,b -115
	ldf ,b -115
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp19
	stf ,x 9
	saa 2
	sta ,x 12
	jpl i Lp20
	jpl Ll17
	sta ,b -120
	lda ,b -118
	jaz Ll19
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp22
	jpl Ll17
	jmp Ll20
Ll21:
	copy sl dx
	stx ,b -116
	sta ,b -123
	saa 1
	sta ,b -118
	jmp i ,b -116
Ll20:
	stz ,b -118
	lda i Lp12
	aaa 5
	swap cld sa dd
	ldt Lp15
	stf ,b -115
	ldf ,b -115
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp19
	stf ,x 9
	saa 2
	sta ,x 12
	jpl i Lp20
	jpl Ll21
	sta ,b -120
Ll19:
Ll18:
	lda ,b -118
	jmp Lk2
Lp7:	.word _5ENTR
Lp9:	.word _5LEAV
Lp10:	.word Lv1-1
Lp12:	.word Lv4
Lp14:	.word Lv2
Lp15:	.word Lv3
Lp16:	.word Lv5
Lp17:	.word Lv7
Lp19:	.word Lv6
Lp20:	.word Lr0
Lp22:	.word Lr1
Lk2:
	jaz Ll23
	stz ,b -120
Ll23:
Ll22:
	lda ,b -120
	ldx ,b -122
	sta ,x i Lp10
	jpl i Lp9
Lp25:	.word _5LEAV
Lr3:			# HB
Ll43:
	copy ad1 sl dx
	jpl i Lp26
	.word 10
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll26
	saa 0
	jpl i Lp28
Ll26:
Ll25:
	ldx ,b -122
	lda ,x i Lp29
	jaz Ll28
	lda ,x i Lp29
	jpl i Lp43
Ll28:
Ll27:
	saa 1
	sta ,b -119
	ldt i Lp31
	skp dt gre sa
	jmp Ll32
Ll31:
	ldx ,b -119
	aax -1
	stx ,b -117
	ldx ,b -119
	aax -1
	stx ,b -116
	ldx ,b -117
	ldt Lp33
	lbyt
	ldx ,b -116
	ldt Lp34
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	ldt i Lp31
	skp dx eql st
	jmp Ll31
Ll32:
Ll29:
Ll30:
	saa 1
	sta ,b -119
Ll35:
	ldx ,b -119
	aax -1
	lda i Lp31
	add ,b -119
	aaa -1
	sta ,b -117
	ldt Lp35
	lbyt
	ldx ,b -117
	ldt Lp34
	sbyt
	ldx ,b -119
	copy ad1 sx da
	sta ,b -119
	sat 5
	skp dx eql st
	jmp Ll35
Ll36:
Ll33:
Ll34:
	lda i Lp36
	add ,b -122
	ldx i Lp31
	aax 5
	ldt Lp34
	sbyt
	stz ,b -120
	jmp Ll37
Ll38:
	copy sl dx
	stx ,b -117
	sta ,b -123
	saa 1
	sta ,b -118
	jmp i ,b -117
Ll37:
	stz ,b -118
	lda i Lp31
	aaa 5
	swap cld sa dd
	ldt Lp34
	stf ,b -115
	ldf ,b -115
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp38
	stf ,x 9
	saa 2
	sta ,x 12
	jpl i Lp39
	jpl Ll38
	sta ,b -120
	lda ,b -118
	jaz Ll40
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp41
	jpl Ll38
	jmp Ll41
Ll42:
	copy sl dx
	stx ,b -116
	sta ,b -123
	saa 1
	sta ,b -118
	jmp i ,b -116
Ll41:
	stz ,b -118
	lda i Lp31
	aaa 5
	swap cld sa dd
	ldt Lp34
	stf ,b -115
	ldf ,b -115
	ldx ,b -126
	stf ,x 6
	saa 3
	swap cld sa dd
	ldt Lp38
	stf ,x 9
	saa 2
	sta ,x 12
	jpl i Lp39
	jpl Ll42
	sta ,b -120
Ll40:
Ll39:
	lda ,b -120
	ldx ,b -122
	sta ,x i Lp29
	jmp Lk4
Lp26:	.word _5ENTR
Lp28:	.word _5LEAV
Lp29:	.word Lv1-1
Lp31:	.word Lv4
Lp33:	.word Lv2
Lp34:	.word Lv3
Lp35:	.word Lv5
Lp36:	.word Lv7
Lp38:	.word Lv6
Lp39:	.word Lr0
Lp41:	.word Lr1
Lk4:
	jpl i Lp28
Lp43:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp44
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp45
	jpl i Lp46
	sta i Lp47
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp48
	stf ,x 7
	lda i Lp47
	.word 0154760
	std ,x 10
	jpl i Lp49
	jpl i Lp46
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp50
	jpl i Lp46
	sta i Lp47
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp51
	stf ,x 7
	lda i Lp47
	.word 0154760
	std ,x 10
	jpl i Lp49
	jpl i Lp46
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp52
	stf ,x 7
	sax 2
	lda ,x i Lp53
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp49
	jpl i Lp46
	jpl i Lp54
Lp44:	.word _5INIT
Lp45:	.word Lr2
Lp46:	.word _5ERET
Lp47:	.word Lv8
Lp48:	.word Lt0
Lp49:	.word _5UTI4
Lp50:	.word Lr3
Lp51:	.word Lt1
Lp52:	.word Lt2
Lp53:	.word Lv1-1
Lp54:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
