# abs.s - Absolute value (leaf, hand-optimized)
#
# int abs(int n)
#
# Leaf function. 4 instructions.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (n): at B-076
#
# Returns: |n| in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _abs
_abs:
	lda ,b -076	# A = n
	skp da geq 0	# skip if A >= 0 (positive or zero)
	radd cm1 cld ad1 sa da	# A = -A (negate: two's complement)
	exit		# return |n| in A
