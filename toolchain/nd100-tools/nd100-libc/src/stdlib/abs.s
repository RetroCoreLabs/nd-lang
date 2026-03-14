# abs.s - Absolute value (leaf, hand-optimized)
#
# int abs(int n)
#
# Leaf function. Uses dynamic arg access.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (n): at arg_base+0
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns: |n| in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _abs
_abs:
	# Dynamic arg access: compute arg base
	lda ,b -1	# A = caller's NNN
	rinc da		# A = NNN + 1
	copy sa dt	# T = NNN + 1
	copy sb da	# A = B
	rsub st da	# A = B - (NNN + 1) = arg base
	copy sa dx	# X = arg base
	lda ,x 0	# A = n
	skp da geq 0	# skip if A >= 0 (positive or zero)
	radd cm1 cld ad1 sa da	# A = -A (negate: two's complement)
	exit		# return |n| in A
