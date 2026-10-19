# Probe for the short-constant fault in nd500x (see nd500x-real-literal-fault-2026-10-19.md).
# Assemble with nd500-as, link with nd500-ld, run: nd500x --aout <file> --debug,
# then "step 6" and "m 0 64". Data starts with 16 bytes of padding.
#
# Manual (ND-05.009.4, Table 13): a 6-bit constant (:S) in an F instruction is converted to
# float, in a D instruction to double float.
#   expected a = 40 40 00 00 00 00 00 00   (1.0 as D)
#   expected b = 41 10 00 00 00 00 00 00   (10.0 as D)
#   expected c = 40 40 00 00               (1.0 as F)
#   expected x = 41 10 00 00 00 00 00 00   (1.0 * 10)
#   expected v = 40 E0 00 00 00 00 00 00   (1.0 + 5 = 6.0)
# nd500x at b9eaf72 gives a = ...01, b = ...0A, c = 00 00 00 01, x = 0, v = 1.0 (unchanged).
.text
.globl _start
_start:
	d move $1,a
	d move $10,b
	f move $1,c
	d mul2 x,$10
	d mul2 u,y
	d add2 v,$5
	bp
.data
pad:	.space 16
a:	.space 8
b:	.space 8
c:	.space 4
x:	.long 0x40400000,0
y:	.long 0x41100000,0
u:	.long 0x40400000,0
v:	.long 0x40400000,0
