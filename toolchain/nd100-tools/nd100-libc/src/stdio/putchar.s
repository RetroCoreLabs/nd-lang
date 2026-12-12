# putchar.s - Write character to console (leaf, hand-optimized)
#
# int putchar(int c)
#
# Leaf function - no csav/cret overhead.
# Polls IOX 0306 for output ready, then sends via IOX 0305.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (c) at B-(NNN+1), where NNN = MEM[B-1]
#
# Returns: c in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _putchar
_putchar:
	# Dynamic arg access: compute arg base
	lda ,b -1	# A = caller's NNN
	rinc da		# A = NNN + 1
	copy sa dt	# T = NNN + 1
	copy sb da	# A = B
	rsub st da	# A = B - (NNN + 1) = arg base
	copy sa dx	# X = arg base
	lda ,x 0	# A = c (first argument)
	copy sa dd	# D = c (save, IOX won't clobber D)
pw1:
	iox 0306	# A = output status
	sha zin 014	# bit 3 -> bit 15 (sign)
	skp da lst 0	# skip if ready (bit 15 set)
	  jmp pw1	# not ready, poll again
	copy sd da	# A = c (restore from D)
	iox 0305	# write char to terminal
	exit		# return c in A
