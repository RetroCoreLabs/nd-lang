# memcpy.s - Copy memory (leaf, hand-optimized)
#
# void *memcpy(void *dst, void *src, size_t n)
#
# Leaf function using MOVBF hardware instruction.
# Single instruction for entire copy regardless of size.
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
# MOVBF register setup:
#   A = source word address
#   D = source field descriptor (bit15=byte pos, bits 11-0=count)
#   X = destination word address
#   T = destination field descriptor (bit15=byte pos, bits 11-0=count)
#   MOVBF has skip return on success, non-skip on overlap
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memcpy
_memcpy:
	lda ,b -072	# A = n (byte count)
	jaz mc3		# if n == 0, skip copy
	copy sa dt	# T = n (dst descriptor: bit15=0=MSB start)
	copy sa dd	# D = n (src descriptor: bit15=0=MSB start)
	# Set byte position bit for dst
	lda ,b -075	# A = dst.X (byte index)
	jaz mc1		# if dst.X == 0, MSB start, T is correct
	saa 01
	sha zin 017	# A = 0x8000
	rora sa dt	# T = T | 0x8000 (set bit 15 for LSB start)
mc1:
	# Set byte position bit for src
	lda ,b -073	# A = src.X (byte index)
	jaz mc2		# if src.X == 0, MSB start, D is correct
	saa 01
	sha zin 017	# A = 0x8000
	rora sa dd	# D = D | 0x8000 (set bit 15 for LSB start)
mc2:
	lda ,b -076	# A = dst.T (word address)
	copy sa dx	# X = dst word address (for MOVBF)
	lda ,b -074	# A = src.T (word address, stays in A for MOVBF)
	movbf		# copy n bytes from src to dst
	saa 0		# overlap: should not happen for memcpy
mc3:
	lda ,b -076	# A = dst.T (word address, void* return)
	exit		# return dst in A
