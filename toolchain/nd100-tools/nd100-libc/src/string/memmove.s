# memmove.s - Copy memory, handle overlapping regions (leaf, hand-optimized)
#
# void *memmove(void *dst, void *src, size_t n)
#
# Leaf function using MOVBF (forward) or MOVB (backward).
# Chooses direction based on src vs dst addresses.
#
# Note: Compiler passes char* (2 words) for pointer args in K&R C.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (dst): dst.T at B-076, dst.X at B-075
#   arg1 (src): src.T at B-074, src.X at B-073
#   arg2 (n):   size_t (byte count) at B-072
#
# Returns: dst (word address) in A register (void* return)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memmove
_memmove:
	lda ,b -072	# A = n (byte count)
	jaz mm3		# if n == 0, nothing to do
	# Compare dst.T vs src.T to choose direction
	lda ,b -076	# A = dst.T
	copy sa dd	# D = dst.T
	lda ,b -074	# A = src.T
	# If dst <= src: forward copy (MOVBF)
	# If dst > src: backward copy (MOVB)
	skp dd gre sa	# skip if D(dst.T) > A(src.T) (signed greater)
	jmp mm_fwd	# dst <= src: forward copy
	# dst > src: backward copy with MOVB
	lda ,b -072	# A = n
	copy sa dt	# T = n (dst descriptor: bit15=0=MSB)
	copy sa dd	# D = n (src descriptor: bit15=0=MSB)
	# Set byte position bits
	lda ,b -075	# dst.X
	jaz mm1b
	saa 01
	sha zin 017
	rora sa dt	# T |= 0x8000 (dst starts at LSB)
mm1b:
	lda ,b -073	# src.X
	jaz mm2b
	saa 01
	sha zin 017
	rora sa dd	# D |= 0x8000 (src starts at LSB)
mm2b:
	lda ,b -076	# A = dst.T
	copy sa dx	# X = dst word addr
	lda ,b -074	# A = src.T word addr
	movb		# backward copy
	saa 0		# skip return filler
	jmp mm3
mm_fwd:
	# Forward copy with MOVBF
	lda ,b -072	# A = n
	copy sa dt	# T = n (dst descriptor: bit15=0=MSB)
	copy sa dd	# D = n (src descriptor: bit15=0=MSB)
	# Set byte position bits
	lda ,b -075	# dst.X
	jaz mm1f
	saa 01
	sha zin 017
	rora sa dt	# T |= 0x8000
mm1f:
	lda ,b -073	# src.X
	jaz mm2f
	saa 01
	sha zin 017
	rora sa dd	# D |= 0x8000
mm2f:
	lda ,b -076	# A = dst.T
	copy sa dx	# X = dst word addr
	lda ,b -074	# A = src.T word addr
	movbf		# forward copy
	saa 0		# overlap filler
mm3:
	lda ,b -076	# A = dst.T (word address, void* return)
	exit		# return dst in A
