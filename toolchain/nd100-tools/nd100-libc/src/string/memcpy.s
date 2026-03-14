# memcpy.s - Copy memory (leaf, hand-optimized)
#
# void *memcpy(void *dst, void *src, size_t n)
#
# Leaf function using MOVBF hardware instruction.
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
	.globl _memcpy
_memcpy:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load all args to .data scratch
	lda ,x 0	# dst.T
	sta i Lmc_dT
	lda ,x 1	# dst.X
	sta i Lmc_dX
	lda ,x 2	# src.T
	sta i Lmc_sT
	lda ,x 3	# src.X
	sta i Lmc_sX
	lda ,x 4	# n
	jaz mc3		# if n == 0, skip copy
	copy sa dt	# T = n (dst descriptor: bit15=0=MSB start)
	copy sa dd	# D = n (src descriptor: bit15=0=MSB start)
	# Set byte position bit for dst
	lda i Lmc_dX	# A = dst.X (byte index)
	jaz mc1		# if dst.X == 0, MSB start, T is correct
	saa 01
	sha zin 017	# A = 0x8000
	rora sa dt	# T = T | 0x8000 (set bit 15 for LSB start)
mc1:
	# Set byte position bit for src
	lda i Lmc_sX	# A = src.X (byte index)
	jaz mc2		# if src.X == 0, MSB start, D is correct
	saa 01
	sha zin 017	# A = 0x8000
	rora sa dd	# D = D | 0x8000 (set bit 15 for LSB start)
mc2:
	lda i Lmc_dT	# A = dst.T (word address)
	copy sa dx	# X = dst word address (for MOVBF)
	lda i Lmc_sT	# A = src.T (word address, stays in A for MOVBF)
	movbf		# copy n bytes from src to dst
	saa 0		# overlap: should not happen for memcpy
mc3:
	lda i Lmc_dT	# A = dst.T (word address, void* return)
	exit		# return dst in A

Lmc_dT:	.word mc_dT
Lmc_dX:	.word mc_dX
Lmc_sT:	.word mc_sT
Lmc_sX:	.word mc_sX

	.data
mc_dT:	.word 0
mc_dX:	.word 0
mc_sT:	.word 0
mc_sX:	.word 0
