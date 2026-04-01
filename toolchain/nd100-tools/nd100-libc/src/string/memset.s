# memset.s - Fill memory with constant byte (split I/D safe)
#
# void *memset(void *s, int c, size_t n)
#
# Uses csav/cret frame to access args via B-indexed addressing
# (D-space), avoiding indirect literal pool references to data
# section variables which break in split I/D mode (PTM=1).
#
# On entry (csav convention):
#   B+2 = s.T (word address)
#   B+3 = s.X (byte index)
#   B+4 = c (fill byte)
#   B+5 = n (byte count)
#
# Returns: s.T (word address) in A register (void* return)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memset
	.globl csav
	.globl cret
_memset:
	ldt [.word 02 ]
	copy sl da
	jpl i [.word csav ]
	.word 02
	jmp ms_body
ms_body:
	lda ,b 5	# n
	jaz ms3		# if n == 0, skip fill
	copy sa dt	# T = n (field descriptor)
	# Set APT bit (bit 14) for D-space routing under split I/D
	saa 01
	sha zin 016	# A = 040000 (bit 14)
	rora sa dt	# T |= 040000 (dest APT)
	# Set byte position bit in T based on s.X
	lda ,b 3	# s.X (byte index)
	jaz ms1		# if s.X == 0, start at MSB (bit15=0), T is correct
	saa 01
	sha zin 017	# A = 0x8000
	rora sa dt	# T = T | 0x8000 (set bit 15)
ms1:
	lda ,b 2	# s.T (word address)
	copy sa dx	# X = dest word address (for BFILL)
	lda ,b 4	# c (fill byte, bits 0-7 used)
	bfill		# fill n bytes starting at byte position
	saa 0		# skipped by BFILL (skip return)
ms3:
	lda ,b 2	# s.T (word address, void* return)
	jmp i [.word cret ]
