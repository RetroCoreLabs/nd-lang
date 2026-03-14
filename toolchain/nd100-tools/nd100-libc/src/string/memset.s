# memset.s - Fill memory with constant byte (leaf, hand-optimized)
#
# void *memset(void *s, int c, size_t n)
#
# Leaf function using BFILL hardware instruction.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (s):  char* s.T at arg_base+0, s.X at arg_base+1
#   arg1 (c):  int at arg_base+2
#   arg2 (n):  size_t (byte count) at arg_base+3
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns: s (word address) in A register (void* return)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memset
_memset:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load all args to .data scratch
	lda ,x 0	# s.T
	sta i Lms_sT
	lda ,x 1	# s.X
	sta i Lms_sX
	lda ,x 2	# c
	sta i Lms_c
	lda ,x 3	# n
	jaz ms3		# if n == 0, skip fill
	copy sa dt	# T = n (field descriptor: bit15=0=MSB start)
	# Set byte position bit in T based on s.X
	lda i Lms_sX	# A = s.X (byte index)
	jaz ms1		# if s.X == 0, start at MSB (bit15=0), T is correct
	# s.X != 0: start at LSB (bit15=1)
	saa 01
	sha zin 017	# A = 0x8000
	rora sa dt	# T = T | 0x8000 (set bit 15)
ms1:
	lda i Lms_sT	# A = s.T (word address)
	copy sa dx	# X = dest word address (for BFILL)
	lda i Lms_c	# A = c (fill byte, bits 0-7 used)
	bfill		# fill n bytes starting at byte position
	saa 0		# skipped by BFILL (skip return)
ms3:
	lda i Lms_sT	# A = s.T (word address, void* return)
	exit		# return s in A

Lms_sT:	.word ms_sT
Lms_sX:	.word ms_sX
Lms_c:	.word ms_c

	.data
ms_sT:	.word 0
ms_sX:	.word 0
ms_c:	.word 0
