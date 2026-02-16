# memset.s - Fill memory with constant byte (leaf, hand-optimized)
#
# void *memset(void *s, int c, size_t n)
#
# Leaf function using BFILL hardware instruction.
# Single instruction for entire fill regardless of size.
#
# Note: Compiler passes char* (2 words) for pointer args in K&R C.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (s):  char* s.T at B-076, s.X at B-075
#   arg1 (c):  int at B-074
#   arg2 (n):  size_t (byte count) at B-073
#
# Returns: s (word address) in A register (void* return)
#
# BFILL register setup:
#   A bits 0-7 = fill byte
#   X = destination word address
#   T bit 15   = start byte position (0=MSB, 1=LSB)
#   T bits 11-0 = byte count
#   BFILL has skip return (always succeeds)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memset
_memset:
	lda ,b -073	# A = n (byte count)
	jaz ms3		# if n == 0, skip fill
	copy sa dt	# T = n (field descriptor: bit15=0=MSB start)
	# Set byte position bit in T based on s.X
	lda ,b -075	# A = s.X (byte index)
	jaz ms1		# if s.X == 0, start at MSB (bit15=0), T is correct
	# s.X != 0: start at LSB (bit15=1)
	saa 01
	sha zin 017	# A = 0x8000
	rora sa dt	# T = T | 0x8000 (set bit 15)
ms1:
	lda ,b -076	# A = s.T (word address)
	copy sa dx	# X = dest word address (for BFILL)
	lda ,b -074	# A = c (fill byte, bits 0-7 used)
	bfill		# fill n bytes starting at byte position
	saa 0		# skipped by BFILL (skip return)
ms3:
	lda ,b -076	# A = s.T (word address, void* return)
	exit		# return s in A
