# memmove.s - Copy memory, handle overlapping regions (leaf, hand-optimized)
#
# void *memmove(void *dst, void *src, size_t n)
#
# Leaf function using MOVBF (forward) or MOVB (backward).
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (dst): dst.T at arg_base+0, dst.X at arg_base+1
#   arg1 (src): src.T at arg_base+2, src.X at arg_base+3
#   arg2 (n):   size_t (byte count) at arg_base+4
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns: dst (word address) in A register (void* return)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memmove
_memmove:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load all args to .data scratch
	lda ,x 0	# dst.T
	sta i Lmm_dT
	lda ,x 1	# dst.X
	sta i Lmm_dX
	lda ,x 2	# src.T
	sta i Lmm_sT
	lda ,x 3	# src.X
	sta i Lmm_sX
	lda ,x 4	# n
	jaz mm3		# if n == 0, nothing to do
	sta i Lmm_n	# save n
	# Compare dst.T vs src.T to choose direction
	lda i Lmm_dT	# A = dst.T
	copy sa dd	# D = dst.T
	lda i Lmm_sT	# A = src.T
	# If dst <= src: forward copy (MOVBF)
	# If dst > src: backward copy (MOVB)
	skp dd gre sa	# skip if D(dst.T) > A(src.T) (signed greater)
	jmp mm_fwd	# dst <= src: forward copy
	# dst > src: backward copy with MOVB
	lda i Lmm_n	# A = n
	copy sa dt	# T = n (dst descriptor: bit15=0=MSB)
	copy sa dd	# D = n (src descriptor: bit15=0=MSB)
	# Set byte position bits
	lda i Lmm_dX	# dst.X
	jaz mm1b
	saa 01
	sha zin 017
	rora sa dt	# T |= 0x8000 (dst starts at LSB)
mm1b:
	lda i Lmm_sX	# src.X
	jaz mm2b
	saa 01
	sha zin 017
	rora sa dd	# D |= 0x8000 (src starts at LSB)
mm2b:
	lda i Lmm_dT	# A = dst.T
	copy sa dx	# X = dst word addr
	lda i Lmm_sT	# A = src.T word addr
	movb		# backward copy
	saa 0		# skip return filler
	jmp mm3
mm_fwd:
	# Forward copy with MOVBF
	lda i Lmm_n	# A = n
	copy sa dt	# T = n (dst descriptor: bit15=0=MSB)
	copy sa dd	# D = n (src descriptor: bit15=0=MSB)
	# Set byte position bits
	lda i Lmm_dX	# dst.X
	jaz mm1f
	saa 01
	sha zin 017
	rora sa dt	# T |= 0x8000
mm1f:
	lda i Lmm_sX	# src.X
	jaz mm2f
	saa 01
	sha zin 017
	rora sa dd	# D |= 0x8000
mm2f:
	lda i Lmm_dT	# A = dst.T
	copy sa dx	# X = dst word addr
	lda i Lmm_sT	# A = src.T word addr
	movbf		# forward copy
	saa 0		# overlap filler
mm3:
	lda i Lmm_dT	# A = dst.T (word address, void* return)
	exit		# return dst in A

Lmm_dT:	.word mm_dT
Lmm_dX:	.word mm_dX
Lmm_sT:	.word mm_sT
Lmm_sX:	.word mm_sX
Lmm_n:	.word mm_n

	.data
mm_dT:	.word 0
mm_dX:	.word 0
mm_sT:	.word 0
mm_sX:	.word 0
mm_n:	.word 0
