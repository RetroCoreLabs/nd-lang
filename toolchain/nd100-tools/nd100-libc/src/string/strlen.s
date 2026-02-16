# strlen.s - String length (leaf, hand-optimized)
#
# unsigned int strlen(char *s)
#
# Leaf function using LBYT + RINC DX running counter.
# 4 instructions per byte (vs compiler's 11).
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (s): s.T at B-076, s.X at B-075
#
# Returns: length in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _strlen
_strlen:
	lda ,b -076	# A = s.T (word address)
	copy sa dt	# T = s.T
	lda ,b -075	# A = s.X (byte index)
	copy sa dx	# X = s.X
	copy sx dd	# D = X_initial (save start position)
sl1:
	lbyt		# A = byte at (T + X/2)[X & 1]
	jaz sl2		# null terminator? done
	rinc dx		# X++ (advance to next byte)
	jmp sl1		# continue scanning
sl2:
	copy sx da	# A = X_final
	rsub sd da	# A = X_final - X_initial = length
	exit		# return length in A
