# __lmul - long (32-bit) multiply
#
# On entry: AD=left(A=hi,D=lo), TX=right(T=hi,X=lo). L=return.
# On exit:  AD=result (low 32 bits).
# Clobbers: T, X
# Bug #106: scratch at stkcallpos (dynamic).
# Scratch layout (X-relative, 6 words):
#   +0=a.hi +1=a.lo +2=b.lo +3=result_lo +4=result_hi +5=b.hi

	.text
	.globl __lmul
__lmul:
	# Fast path: both MSW=0 and both LSW positive
	skp da eql 0
	jmp __lmul_full
	skp dt eql 0
	jmp __lmul_full
	skp dd gre 0
	jmp __lmul_full
	skp dx gre 0
	jmp __lmul_full
	copy sd da
	rmpy sx da
	exit

__lmul_full:
	# Save inputs to .comm
	sta i [.word __lmul_sa]
	copy sx da
	sta i [.word __lmul_sx]
	copy st da
	sta i [.word __lmul_st]
	# Compute scratch base
	lda ,b -1
	rinc da
	copy sb dx
	rsub sa dx		# X = scratch base
	# Move to scratch
	lda i [.word __lmul_sa]
	sta ,x 0		# a.hi
	copy sd da		# D = a.lo (still from entry)
	sta ,x 1		# a.lo
	lda i [.word __lmul_sx]
	sta ,x 2		# b.lo
	lda i [.word __lmul_st]
	sta ,x 5		# b.hi

	# Step 1: base product = signed_rmpy(a.lo, b.lo)
	# Need rmpy with operands in A and X, but X is scratch base.
	# Save scratch base, load b.lo into X, rmpy, restore.
	copy sx da		# A = scratch_base
	sta i [.word __lmul_sa]	# reuse .comm as scratch_base save
	lda ,x 1		# A = a.lo
	ldx ,x 2		# X = b.lo (scratch base now lost in X)
	rmpy sx da		# AD = signed(a.lo * b.lo)
	# Restore scratch base
	copy sa dt		# T = signed_hi (save)
	copy sd da
	sta i [.word __lmul_sx]	# save result_lo
	lda i [.word __lmul_sa]
	copy sa dx		# X = scratch_base (restored)
	copy st da		# A = signed_hi
	sta ,x 4		# result_hi
	lda i [.word __lmul_sx]
	sta ,x 3		# result_lo

	# Step 2: unsigned correction
	lda ,x 1		# a.lo
	skp da lst 0
	jmp __lmul_nc1
	lda ,x 4
	ldt ,x 2		# T = b.lo
	radd st da
	sta ,x 4
__lmul_nc1:
	lda ,x 2		# b.lo
	skp da lst 0
	jmp __lmul_nc2
	lda ,x 4
	ldt ,x 1		# T = a.lo
	radd st da
	sta ,x 4
__lmul_nc2:

	# Step 3: cross1 = lo16(a.hi * b.lo)
	copy sx da
	sta i [.word __lmul_sa]	# save scratch_base
	lda ,x 0		# a.hi
	ldx ,x 2		# X = b.lo (scratch base lost)
	rmpy sx da		# D = lo16(a.hi * b.lo)
	copy sd dt		# T = cross1_lo
	lda i [.word __lmul_sa]
	copy sa dx		# X = scratch_base
	lda ,x 4
	radd st da
	sta ,x 4

	# Step 4: cross2 = lo16(a.lo * b.hi)
	copy sx da
	sta i [.word __lmul_sa]
	lda ,x 1		# a.lo
	ldx ,x 5		# X = b.hi (scratch base lost)
	rmpy sx da		# D = lo16(a.lo * b.hi)
	copy sd dt
	lda i [.word __lmul_sa]
	copy sa dx		# X = scratch_base
	lda ,x 4
	radd st da		# result_hi += cross2_lo

	# Assemble result
	copy sa dt		# T = result_hi
	lda ,x 3		# result_lo
	copy sa dd
	copy st da		# A = result_hi
	exit

	.comm __lmul_sa, 1
	.comm __lmul_sx, 1
	.comm __lmul_st, 1
