# The three stab directives. Each value field must come out big-endian,
# like every other number in an ND-500 a.out file.
	.stabs	"stabs.c",0144,0,0,0
	.text
_start:
	.stabd	0104,0,5
	w1 := $42
	.stabd	0104,0,291
	w1 + $1
	.stabn	0104,0,7,4660
	ret
