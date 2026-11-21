# pcc2 : Version: 3.4
	.data
	.stabs	"long.c",0144,0,0,LL0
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
	.stabs	"f:F1",0x24,0,4,_f
	.stabs	"a:p1",0xa0,0,4,20
	.file	"long.c"
_f:
	ents	$LFU1
	.stabd	0104,0,03
	w move $4,b.16	#k1
	.stabd	0104,0,04
	.stabs	"i:1",0x80,0,4,24
	.stabd	0104,0,05
	.stabd	0300,0,02
	w stz b.24	#k1
	.stabd	0104,0,06
	.stabd	0104,0,07
	.stabd	0104,0,010
	.stabd	0104,0,011
	w move b.20,b.24	#k1
	.stabd	0104,0,012
	w incr b.24	#p1
	.stabd	0104,0,013
	w1 := b.24	#m1
	go	L12
	.stabd	0104,0,014
	.stabd	0340,0,02
L12:
	ret
	.set LFU1, 28
	.data
	.globl	_f
