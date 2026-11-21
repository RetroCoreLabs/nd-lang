# pcc2 : Version: 3.4
	.data
	.stabs	"lines.c",0144,0,0,LL0
LL0:
	.text
	.stabs	"int:t1=r1;-2147483648;2147483647;",0x80,0,0,0
	.stabs	"char:t2=r2;0;127;",0x80,0,0,0
	.stabs	"long:t3=r1;-2147483648;2147483647;",0x80,0,0,0
	.stabs	"short:t4=r1;-32768;32767;",0x80,0,0,0
	.stabs	"unsigned char:t5=r1;0;255;",0x80,0,0,0
	.stabs	"unsigned short:t6=r1;0;65535;",0x80,0,0,0
	.stabs	"unsigned long:t7=r1;0;-1;",0x80,0,0,0
	.stabs	"unsigned int:t8=r1;0;-1;",0x80,0,0,0
	.stabs	"float:t9=r1;4;0;",0x80,0,0,0
	.stabs	"double:t10=r1;8;0;",0x80,0,0,0
	.stabs	"void:t11=11",0x80,0,0,0
	.stabs	"???:t12=1",0x80,0,0,0
	.stabs	"twice:F1",0x24,0,4,_twice
	.stabs	"a:p1",0xa0,0,4,20
	.file	"lines.c"
_twice:
	ents	$LFU1
	.stabd	0104,0,03
	w move $4,b.16	#k1
	.stabd	0104,0,04
	w1 := b.20	#o5
	w1 * $2	#o5
	go	L12
	.stabd	0104,0,05
L12:
	ret
	.set LFU1, 24
	.stabs	"sum:F1",0x24,0,4,_sum
	.stabs	"n:p1",0xa0,0,4,20
	.file	"lines.c"
_sum:
	ents	$LFU2
	.stabd	0104,0,011
	w move $4,b.16	#k1
	.stabd	0104,0,012
	.stabs	"i:1",0x80,0,4,24
	.stabs	"t:1",0x80,0,4,28
	.stabd	0104,0,013
	.stabd	0300,0,02
	w stz b.28	#k1
	.stabd	0104,0,014
	w set1 b.24	#k1
L17:
	w comp2 b.24,b.20	#f3
	if >  go	L16:h
	.stabd	0104,0,015
	.stabd	0104,0,016
	w comp2 b.28,$10	#f3
	if <= go	L18:h
	.stabd	0104,0,017
	w decr b.28	#p2
	.stabd	0104,0,020
	go	L19
L18:
	.stabd	0104,0,021
	w move b.24,b.20+LFU2	#c2
	call _twice,$0	#h1
	w1 + b.28	#q8
	w1 =: b.28	#k1
L19:
	.stabd	0104,0,022
L15:
	# opleaf : l3
	w incr b.24	#j1
	go	L17
L16:
	.stabd	0104,0,023
L20:
	w comp2 b.28,$100	#f3
	if <= go	L21:h
	.stabd	0104,0,024
	w1 := b.28	#o5
	w1 / $2	#o5
	w1 =: b.28	#k1
	go	L20
L21:
	.stabd	0104,0,025
	w1 := b.28	#m1
	go	L14
	.stabd	0104,0,026
	.stabd	0340,0,02
L14:
	ret
	.set LFU2, 32
	.data
	.globl	_twice
	.globl	_sum
