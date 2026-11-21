	.stabs	"/tmp/ctm.BqexKN",100,0,0,LL10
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
	.stabs	"lines.c",132,0,0,LL11
LL11:
	.file "lines.c"
	.stabs "_a:p1",160,0,02,-1275
	.text
#BEGFTN
	.globl _twice
_twice:
	ldt [.word 017 ]
	copy sl da
	jpl i [.word csav ]
	.word 017
	jmp L250
L250:
	.stabs	"_twice:F1",36,0,0,_twice

	.stabn 68,0,3,LL12
LL12:

	.stabn 68,0,3,LL13
LL13:

L249:
L253:
	.stabn 68,0,4,LL14
LL14:

	lda ,b 2		# opltype oreg
	sha zin 01
	sta ,b -7		# reg-mem int 
	jmp i [.word L251 ]
	.stabn 68,0,5,LL15
LL15:

L251:
	lda ,b -7		# opltype oreg
	jmp i [.word cret ]
#ENDFTN
	.stabs "_n:p1",160,0,02,-1275
	.stabs "_i:1",128,0,02,-14
	.stabs "_t:1",128,0,02,-16
#BEGFTN
	.globl _sum
_sum:
	ldt [.word 022 ]
	copy sl da
	jpl i [.word csav ]
	.word 022
	jmp L258
L258:
	.stabs	"_sum:F1",36,0,0,_sum

	.stabn 68,0,9,LL16
LL16:

	.stabn 68,0,9,LL17
LL17:

L257:
L261:
	.stabn 68,0,10,LL18
LL18:

	.stabn 68,0,11,LL19
LL19:

	stz ,b -8		# 0->mem int
	.stabn 68,0,12,LL20
LL20:

	saa 01		# opltype char con
	sta ,b -7		# reg-mem int 
L267:
	ldt ,b -7		# opltype oreg
	lda ,b 2		# opltype oreg
	skp da gre st
	  jmp i [.word L265 ]
	jmp L260
L260:
	.stabn 192,0,4,LL21
LL21:

	.stabn 68,0,13,LL22
LL22:

	.stabn 68,0,14,LL23
LL23:

	ldt ,b -8		# opltype oreg
	saa 012		# opltype char con
	skp da lst st
	  jmp i [.word L269 ]
	jmp L262
L262:
	.stabn 68,0,15,LL24
LL24:

	lda ,b -8		# opltype oreg
	aaa -(01)
	sta ,b -8		# reg-mem int 
	.stabn 68,0,16,LL25
LL25:

	jmp i [.word L271 ]
L269:
	.stabn 68,0,17,LL26
LL26:

	lda ,b -7		# opltype oreg
	sta ,b -19
	jpl i [.word _twice]
	copy sa dt
	lda ,b -8		# opltype oreg
	radd st da	# opsimp
	sta ,b -8		# reg-mem int 
L271:
	.stabn 68,0,18,LL27
LL27:

	.stabn 224,0,4,LL28
LL28:

L263:
	lda ,b -7		# opltype oreg
	sta ,b -9		# reg-mem int 
	lda ,b -7		# opltype oreg
	aaa 01
	sta ,b -7		# reg-mem int 
	jmp i [.word L267 ]
L265:
	.stabn 68,0,19,LL29
LL29:

L273:
	ldt ,b -8		# opltype oreg
	saa 0144		# opltype char con
	skp da lst st
	  jmp i [.word L275 ]
	jmp L264
L264:
	.stabn 68,0,20,LL30
LL30:

	lda ,b -8		# opltype oreg
	sat 02		# opltype char con
	copy sa dd
	rclr da
	bskp zro 0170 dd
	  rdcr da
	rdiv st da
	sta ,b -8		# reg-mem int 
	jmp i [.word L273 ]
L275:
	.stabn 68,0,21,LL31
LL31:

	lda ,b -8		# opltype oreg
	sta ,b -10		# reg-mem int 
	jmp i [.word L259 ]
	.stabn 68,0,22,LL32
LL32:

L259:
	lda ,b -10		# opltype oreg
	jmp i [.word cret ]
#ENDFTN
	.stabs	"",100,0,0,LL33
LL33:
