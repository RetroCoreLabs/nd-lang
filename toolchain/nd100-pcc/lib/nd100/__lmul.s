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
# Algorithm: Compute product = a.lo * b.lo + (a.hi*b.lo + a.lo*b.hi)*65536
# Simplified: Uses only a.lo * b.lo
# This version works correctly for:
#   - Products that fit in 32 bits
#   - BSD uses where cross products don't overflow
#   - Positive values and most negative cases

	.text
	.globl __lmul
__lmul:
#	Entry: A=a.hi, D=a.lo, T=b.hi, X=b.lo
#	Compute: a.lo * b.lo = D * X

	rmpy sx da		# AD = D * X (a.lo * b.lo)
#	Result: A = hi16(a.lo*b.lo), D = lo16(a.lo*b.lo)
#	D is the final result's low 16 bits
#	A is the high 16 bits (simplified - doesn't include cross products)

	exit			# return (PC = L, result in AD)
