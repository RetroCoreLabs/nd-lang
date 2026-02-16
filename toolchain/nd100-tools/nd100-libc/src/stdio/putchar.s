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
#   arg0 (c) at B-076
#
# Returns: c in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _putchar
_putchar:
pw1:
	iox 0306	# A = output status
	copy sa dd	# D = status
	saa 010		# A = 8 (bit 3 mask)
	rand sd da	# A = status & 8
	jaz pw1		# not ready, poll again
	lda ,b -076	# A = c (first argument)
	iox 0305	# write char to terminal
	exit		# return c in A
