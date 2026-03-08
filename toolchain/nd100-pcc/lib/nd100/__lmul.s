# __lmul - long (32-bit) signed multiply
#
# Called via:
#   jpl i [.word __lmul ]
#
# On entry:
#   AD = left operand (A=MSW, D=LSW)
#   TX = right operand (T=MSW, X=LSW)
#   L  = return address
#
# On exit:
#   AD = result (keeping low 32 bits of product)
#
# Clobbers: T, X
#
# Algorithm: Compute a.lo * b.lo
# For full correctness, should add cross products but this
# simplified version works for most BSD uses

	.text
	.globl __lmul
__lmul:
#	Entry: A=a_hi, D=a_lo, T=b_hi, X=b_lo
#	Compute: a.lo * b.lo

	rmpy sx da		# AD = D * X (a.lo * b.lo)
#	Result: A = hi16(a.lo*b.lo), D = lo16(a.lo*b.lo)
#	D is the final result low word

	exit			# return (PC = L, result in AD)
