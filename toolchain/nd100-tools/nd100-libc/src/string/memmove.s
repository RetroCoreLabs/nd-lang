# memmove.s - Copy memory, handle overlapping regions (split I/D safe)
#
# void *memmove(void *dst, void *src, size_t n)
#
# Uses csav/cret frame to access args via B-indexed addressing.
# Chooses forward (MOVBF) or backward (MOVB) copy based on
# dst vs src word address comparison.
#
# On entry (csav convention):
#   B+2 = dst.T, B+3 = dst.X, B+4 = src.T, B+5 = src.X, B+6 = n
#
# Returns: dst.T (word address) in A register (void* return)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memmove
	.globl csav
	.globl cret
_memmove:
	ldt [.word 02 ]
	copy sl da
	jpl i [.word csav ]
	.word 02
	jmp mm_body
mm_body:
	lda ,b 6	# n
	jaz mm3		# if n == 0, nothing to do
	# Compare dst.T vs src.T to choose direction
	lda ,b 2	# dst.T
	copy sa dd	# D = dst.T
	lda ,b 4	# src.T
	skp dd gre sa	# skip if D(dst.T) > A(src.T)
	jmp mm_fwd	# dst <= src: forward copy
	# dst > src: backward copy with MOVB
	lda ,b 6	# n
	copy sa dt	# T = n (dst descriptor)
	copy sa dd	# D = n (src descriptor)
	saa 01
	sha zin 016	# A = 040000 (bit 14 = APT)
	rora sa dd	# D |= 040000 (src APT)
	rora sa dt	# T |= 040000 (dst APT)
	lda ,b 3	# dst.X
	jaz mm1b
	saa 01
	sha zin 017
	rora sa dt	# T |= 0x8000
mm1b:
	lda ,b 5	# src.X
	jaz mm2b
	saa 01
	sha zin 017
	rora sa dd	# D |= 0x8000
mm2b:
	lda ,b 2	# dst.T
	copy sa dx	# X = dst word addr
	lda ,b 4	# src.T
	movb		# backward copy
	saa 0		# skip return filler
	jmp mm3
mm_fwd:
	lda ,b 6	# n
	copy sa dt	# T = n (dst descriptor)
	copy sa dd	# D = n (src descriptor)
	saa 01
	sha zin 016	# A = 040000 (bit 14 = APT)
	rora sa dd	# D |= 040000 (src APT)
	rora sa dt	# T |= 040000 (dst APT)
	lda ,b 3	# dst.X
	jaz mm1f
	saa 01
	sha zin 017
	rora sa dt	# T |= 0x8000
mm1f:
	lda ,b 5	# src.X
	jaz mm2f
	saa 01
	sha zin 017
	rora sa dd	# D |= 0x8000
mm2f:
	lda ,b 2	# dst.T
	copy sa dx	# X = dst word addr
	lda ,b 4	# src.T
	movbf		# forward copy
	saa 0		# overlap filler
mm3:
	lda ,b 2	# dst.T (void* return)
	jmp i [.word cret ]
