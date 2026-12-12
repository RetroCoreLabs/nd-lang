# memcpy.s - Copy memory (csav/cret, split I/D safe)
#
# void *memcpy(void *dst, void *src, size_t n)
#
# Non-leaf function using MOVBF hardware instruction.
# Uses csav/cret prologue/epilogue for split I/D compatibility.
#
# On entry (PCC convention via csav):
#   B+2: dst.T (word address)
#   B+3: dst.X (byte index)
#   B+4: src.T (word address)
#   B+5: src.X (byte index)
#   B+6: n (byte count)
#
# Returns: dst.T (word address) in A register (void* return)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memcpy
	.globl csav
	.globl cret
_memcpy:
	ldt [.word 02 ]
	copy sl da
	jpl i [.word csav ]
	.word 02
	jmp mc0
mc0:
	lda ,b 6	# A = n (byte count)
	jaz mc3		# if n == 0, skip copy
	copy sa dt	# T = n (dst descriptor)
	copy sa dd	# D = n (src descriptor)
	# Set APT bit (bit 14) for D-space routing under split I/D
	saa 01
	sha zin 016	# A = 040000 (bit 14)
	rora sa dd	# D |= 040000 (src APT)
	rora sa dt	# T |= 040000 (dst APT)
	# Set byte position bit for dst
	lda ,b 3	# A = dst.X (byte index)
	jaz mc1		# if dst.X == 0, MSB start, T is correct
	saa 01
	sha zin 017	# A = 0x8000
	rora sa dt	# T = T | 0x8000 (set bit 15 for LSB start)
mc1:
	# Set byte position bit for src
	lda ,b 5	# A = src.X (byte index)
	jaz mc2		# if src.X == 0, MSB start, D is correct
	saa 01
	sha zin 017	# A = 0x8000
	rora sa dd	# D = D | 0x8000 (set bit 15 for LSB start)
mc2:
	lda ,b 2	# A = dst.T (word address)
	copy sa dx	# X = dst word address (for MOVBF)
	lda ,b 4	# A = src.T (word address, stays in A for MOVBF)
	movbf		# copy n bytes from src to dst
	saa 0		# overlap: should not happen for memcpy
mc3:
	lda ,b 2	# A = dst.T (word address, void* return)
	jmp i [.word cret ]
