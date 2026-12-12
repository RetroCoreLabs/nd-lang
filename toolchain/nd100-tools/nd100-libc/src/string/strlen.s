# strlen.s - String length (leaf, hand-optimized)
#
# unsigned int strlen(char *s)
#
# Leaf function using LBYT + RINC DX running counter.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (s): s.T at arg_base+0, s.X at arg_base+1
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns: length in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _strlen
_strlen:
	# Dynamic arg access: compute arg base
	lda ,b -1	# A = caller's NNN
	rinc da		# A = NNN + 1
	copy sa dt	# T = NNN + 1
	copy sb da	# A = B
	rsub st da	# A = B - (NNN + 1) = arg base
	copy sa dx	# X = arg base
	# Load char* arg into T:X
	lda ,x 0	# A = s.T (word address)
	copy sa dt	# T = s.T
	lda ,x 1	# A = s.X (byte index)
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
