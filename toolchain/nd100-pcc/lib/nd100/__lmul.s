# __lmul - long (32-bit) multiply
#
# Called via:
#   jpl i [.word __lmul ]
#
# On entry:
#   AD = left operand  (A=MSW=a.hi, D=LSW=a.lo)
#   TX = right operand (T=MSW=b.hi, X=LSW=b.lo)
#   L  = return address
#
# On exit:
#   AD = result (low 32 bits of product, A=MSW, D=LSW)
#
# Clobbers: T, X
#
# Algorithm:
#   result = a.lo*b.lo + (a.hi*b.lo + a.lo*b.hi) * 65536  (mod 2^32)
#
#   ND100 RMPY is signed 16x16->32. For unsigned 16-bit operands where
#   bit 15 may be set, the low 16 bits of the product are always correct
#   but the high 16 bits need correction:
#     unsigned_hi = signed_hi + (a>=0x8000 ? b : 0) + (b>=0x8000 ? a : 0)
#
#   For cross products, only lo16 matters (hi16 shifts to bit 32+ and is
#   discarded mod 2^32), and lo16 of signed == lo16 of unsigned always.
#
# Uses caller stack temps: B-50 through B-46 (5 words)
# T register is preserved through RMPY/SKP/JMP/LDA/STA so b.hi
# stays in T until explicitly overwritten.

	.text
	.globl __lmul
__lmul:
#	Entry: A=a.hi, D=a.lo, T=b.hi, X=b.lo

#	--- Fast path: small positive * small positive ---
#	If both MSW=0 and both LSW < 0x8000, signed RMPY = unsigned
	skp da eql 0
	jmp __lmul_full
	skp dt eql 0
	jmp __lmul_full
	skp dd gre 0
	jmp __lmul_full
	skp dx gre 0
	jmp __lmul_full
#	All checks passed: a.lo and b.lo are both 0..32767
	copy sd da		# A = a.lo
	rmpy sx da		# AD = a.lo * b.lo (signed = unsigned)
	exit

__lmul_full:
#	--- Full 32x32 -> 32 multiply ---
#	Save operands to stack (T=b.hi stays in register)
	sta ,b -50		# B-50 = a.hi
	copy sd da
	sta ,b -49		# B-49 = a.lo
	copy sx da
	sta ,b -48		# B-48 = b.lo

#	Step 1: Base product = signed_rmpy(a.lo, b.lo)
	lda ,b -49		# A = a.lo
	ldx ,b -48		# X = b.lo
	rmpy sx da		# AD = signed(a.lo * b.lo)
#	A = signed_hi, D = result_lo (D is always correct)
	sta ,b -46		# B-46 = signed_hi (result_hi accumulator)
	copy sd da
	sta ,b -47		# B-47 = result_lo (FINAL low word)

#	Step 2: Unsigned correction for base product high word
#	If a.lo >= 0x8000 (sign bit set): result_hi += b.lo
	lda ,b -49		# A = a.lo
	skp da lst 0		# skip if A < 0 (i.e., unsigned >= 0x8000)
	jmp __lmul_nc1		# a.lo < 0x8000, no correction
	lda ,b -46		# A = result_hi
	ldx ,b -48		# X = b.lo
	radd sx da		# A += b.lo
	sta ,b -46		# update result_hi
__lmul_nc1:
#	If b.lo >= 0x8000: result_hi += a.lo
	lda ,b -48		# A = b.lo
	skp da lst 0		# skip if b.lo < 0 (>= 0x8000)
	jmp __lmul_nc2		# b.lo < 0x8000, no correction
	lda ,b -46		# A = result_hi
	ldx ,b -49		# X = a.lo
	radd sx da		# A += a.lo
	sta ,b -46		# update result_hi
__lmul_nc2:

#	Step 3: Cross product 1: lo16(a.hi * b.lo) -> add to result_hi
	lda ,b -50		# A = a.hi
	ldx ,b -48		# X = b.lo
	rmpy sx da		# AD = signed(a.hi * b.lo), D = lo16 (correct)
	lda ,b -46		# A = result_hi
	radd sd da		# A += lo16(cross1)
	sta ,b -46		# update result_hi

#	Step 4: Cross product 2: lo16(a.lo * b.hi) -> add to result_hi
#	T still has b.hi (never clobbered by lda/sta/ldx/rmpy/radd/skp/jmp)
	lda ,b -49		# A = a.lo
	copy st dx		# X = b.hi (T preserved since entry)
	rmpy sx da		# AD = signed(a.lo * b.hi), D = lo16 (correct)
	lda ,b -46		# A = result_hi
	radd sd da		# A += lo16(cross2)
#	A = final result_hi

#	Step 5: Assemble result (A=MSW, D=LSW)
	copy sa dt		# T = result_hi (save)
	lda ,b -47		# A = result_lo
	copy sa dd		# D = result_lo
	copy st da		# A = result_hi
	exit
