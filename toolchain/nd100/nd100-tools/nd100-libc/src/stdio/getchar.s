# getchar.s - Read character from console (leaf, hand-optimized)
#
# int getchar(void)
#
# Leaf function - no csav/cret overhead.
# Polls IOX 0302 for input ready, then reads via IOX 0300.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   No arguments
#
# Returns: character (0-255) in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _getchar
_getchar:
gc1:
	iox 0302	# A = input status
	copy sa dd	# D = status
	saa 010		# A = 8 (bit 3 mask)
	rand sd da	# A = status & 8
	jaz gc1		# not ready, poll again
	iox 0300	# A = char from terminal
	sha zin 010	# A <<= 8 (isolate lower byte)
	sha zin -010	# A >>= 8 (mask to 8 bits)
	exit		# return masked char in A
