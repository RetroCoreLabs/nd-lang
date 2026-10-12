# module N100I: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# I
	.space 1
Lv2:			# N
	.space 1
Lv3:			# S
	.space 1
Lr0:			# LP
Ll4:
	copy ad1 sl dx
	jpl i Lp0
	.word 4
	stz ,b -119
	saa 1
	sta ,b -120
	ldt ,b -122
	skp dt gre sa
	jmp Ll3
Ll2:
	lda ,b -119
	add ,b -120
	sta ,b -119
	ldx ,b -120
	copy ad1 sx da
	sta ,b -120
	ldt ,b -122
	skp dx eql st
	jmp Ll2
Ll3:
Ll0:
Ll1:
	lda ,b -119
	jpl i Lp2
Lp0:	.word _5ENTR
Lp2:	.word _5LEAV
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp3
	.word 2
	.word Lv0
	.word 301
	.word 0
	.word 0
	stz i Lp4
	saa 1
	sta i Lp5
Ll7:
	lda i Lp4
	add i Lp5
	sta i Lp4
	ldx i Lp5
	copy ad1 sx da
	sta i Lp5
	sat 10
	skp dx eql st
	jmp Ll7
Ll8:
Ll5:
Ll6:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp6
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp9
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	saa 5
	sta i Lp10
	stz i Lp4
	saa 1
	sta i Lp5
	ldt i Lp10
	skp dt gre sa
	jmp Ll12
Ll11:
	lda i Lp4
	add i Lp5
	sta i Lp4
	ldx i Lp5
	copy ad1 sx da
	sta i Lp5
	ldt i Lp10
	skp dx eql st
	jmp Ll11
Ll12:
Ll9:
Ll10:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp12
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp13
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	stz i Lp10
	saa 1
	sta i Lp5
	ldt i Lp10
	skp dt gre sa
	jmp Ll16
Ll15:
	lda i Lp4
	aaa 100
	sta i Lp4
	ldx i Lp5
	copy ad1 sx da
	sta i Lp5
	ldt i Lp10
	skp dx eql st
	jmp Ll15
Ll16:
Ll13:
Ll14:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp15
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp16
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	saa 4
	sta i Lp10
	jmp Lk1
Lp3:	.word _5INIT
Lp4:	.word Lv3
Lp5:	.word Lv1
Lp6:	.word Lt0
Lp7:	.word _5UTI4
Lp8:	.word _5ERET
Lp9:	.word Lt1
Lp10:	.word Lv2
Lp12:	.word Lt2
Lp13:	.word Lt3
Lp15:	.word Lt4
Lp16:	.word Lt5
Lk1:
	stz i Lp4
	sta i Lp5
	lda i Lp10
	aaa 3
	sta ,b -122
	copy sa dt
	lda i Lp5
	skp dt gre sa
	jmp Ll20
Ll19:
	lda i Lp4
	add i Lp5
	sta i Lp4
	ldx i Lp5
	copy ad1 sx da
	sta i Lp5
	ldt ,b -122
	skp dx eql st
	jmp Ll19
Ll20:
Ll17:
Ll18:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp18
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp21
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	stz i Lp4
	saa 10
	sta i Lp5
Ll23:
	lda i Lp4
	add i Lp5
	sta i Lp4
	ldx i Lp5
	copy sx da
	aaa -1
	sta i Lp5
	sat 1
	skp dx eql st
	jmp Ll23
Ll24:
Ll21:
Ll22:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp22
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp23
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	stz i Lp4
	lda i Lp10
	sta i Lp5
	sat 2
	skp da gre st
	jmp Ll28
Ll27:
	lda i Lp4
	add i Lp5
	sta i Lp4
	ldx i Lp5
	copy sx da
	aaa -1
	sta i Lp5
	sat 2
	skp dx eql st
	jmp Ll27
Ll28:
Ll25:
Ll26:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp25
	stf ,x 7
	lda i Lp4
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp26
	stf ,x 7
	lda i Lp5
	.word 0154760
	std ,x 10
	jpl i Lp7
	jpl i Lp8
	stz i Lp27
	saa 1
	sta i Lp28
Ll31:
	lda i Lp27
	aaa 2
	sta i Lp27
	ldx i Lp28
	copy ad1 sx da
	sta i Lp28
	ldt Lp29
	skp dx eql st
	jmp Ll31
Ll32:
Ll29:
Ll30:
	saa 1
	jmp Lk2
Lp18:	.word Lt6
Lp21:	.word Lt7
Lp22:	.word Lt8
Lp23:	.word Lt9
Lp25:	.word Lt10
Lp26:	.word Lt11
Lp27:	.word Lv3
Lp28:	.word Lv1
Lp29:	.word 300
Lk2:
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp30
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	stz i Lp27
	saa 1
	sta i Lp28
Ll35:
	lda i Lp27
	add i Lp28
	sta i Lp27
	sat 20
	skp da lst st
	jmp Ll33
	ldx i Lp28
	copy ad1 sx da
	sta i Lp28
	sat 10
	skp dx eql st
	jmp Ll35
Ll36:
Ll33:
Ll34:
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp34
	stf ,x 7
	lda i Lp27
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp35
	stf ,x 7
	lda i Lp28
	.word 0154760
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp36
	stf ,x 7
	copy sx da
	aaa 10
	sta ,b -126
	saa 4
	ldx ,b -126
	sta ,x 6
	jpl i Lp37
	jpl i Lp32
	sta ,b -121
	lda ,b -126
	aaa -10
	sta ,b -126
	lda ,b -121
	.word 0154760
	ldx ,b -126
	std ,x 10
	jpl i Lp31
	jpl i Lp32
	jpl i Lp38
Lp30:	.word Lt12
Lp31:	.word _5UTI4
Lp32:	.word _5ERET
Lp34:	.word Lt13
Lp35:	.word Lt14
Lp36:	.word Lt15
Lp37:	.word Lr0
Lp38:	.word _5QUIT
Lt0:
	.word 0x4936
Lt1:
	.word 0x4936
Lt2:
	.word 0x4936
Lt3:
	.word 0x4936
Lt4:
	.word 0x4936
Lt5:
	.word 0x4936
Lt6:
	.word 0x4936
Lt7:
	.word 0x4936
Lt8:
	.word 0x4936
Lt9:
	.word 0x4936
Lt10:
	.word 0x4936
Lt11:
	.word 0x4936
Lt12:
	.word 0x4936
Lt13:
	.word 0x4936
Lt14:
	.word 0x4936
Lt15:
	.word 0x4936
