	.stabs	"/tmp/ctm.tAJ0y9",100,0,0,LL10
LL10:
	.stabs "int:t1=r1;-32768;32767;",128,0,0,0
	.stabs "char:t2=r2;0;127;",128,0,0,0
	.stabs "short:t3=r1;-32768;32767;",128,0,0,0
	.stabs "long:t4=r1;2147483648;2147483647;",128,0,0,0
	.stabs "long long:t5=r1;-9223372036854775808;9223372036854775807;",128,0,0,0
	.stabs "unsigned char:t6=r1;0;255;",128,0,0,0
	.stabs "unsigned short:t7=r1;0;65535;",128,0,0,0
	.stabs "unsigned int:t8=r1;0;65535;",128,0,0,0
	.stabs "unsigned long:t9=r1;0;4294967295;",128,0,0,0
	.stabs "unsigned long long:t10=r1;0;-1;",128,0,0,0
	.stabs "float:t11=r1;4;0;",128,0,0,0
	.stabs "double:t12=r1;8;0;",128,0,0,0
	.stabs "long double:t13=r1;12;0;",128,0,0,0
	.stabs "void:t14=r14",128,0,0,0
	.stabs	"long.c",132,0,0,LL11
LL11:
	.file "long.c"
	.stabs "_a:p1",160,0,02,-1275
	.stabs "_i:1",128,0,02,-14
	.text
#BEGFTN
	.globl _f
_f:
	ldt [.word 020 ]
	copy sl da
	jpl i [.word csav ]
	.word 020
	jmp L250
L250:
	.stabs	"_f:F1",36,0,0,_f

	.stabn 68,0,3,LL12
LL12:

	.stabn 68,0,3,LL13
LL13:

L249:
L253:
	.stabn 68,0,4,LL14
LL14:

	.stabn 68,0,5,LL15
LL15:

	stz ,b -7		# 0->mem int
	.stabn 68,0,6,LL16
LL16:

	.stabn 68,0,7,LL17
LL17:

	.stabn 68,0,8,LL18
LL18:

	.stabn 68,0,9,LL19
LL19:

	lda ,b 2		# opltype oreg
	sta ,b -7		# reg-mem int 
	.stabn 68,0,10,LL20
LL20:

	lda ,b -7		# opltype oreg
	aaa 01
	sta ,b -7		# reg-mem int 
	.stabn 68,0,11,LL21
LL21:

	lda ,b -7		# opltype oreg
	sta ,b -8		# reg-mem int 
	jmp i [.word L251 ]
	.stabn 68,0,12,LL22
LL22:

L251:
	lda ,b -8		# opltype oreg
	jmp i [.word cret ]
#ENDFTN
	.stabs	"",100,0,0,LL23
LL23:
