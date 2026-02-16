# puts.s - Write string to console (leaf, hand-optimized)
#
# int puts(char *s)
#
# Leaf function with inline IOX polling (no csav/cret).
# Uses LBYT + RINC DX for string iteration.
# Saves char to caller scratch area during IOX poll.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (s): s.T at B-076, s.X at B-075
#
# Returns: 0 in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _puts
_puts:
	lda ,b -076	# A = s.T (word address)
	copy sa dt	# T = s.T
	lda ,b -075	# A = s.X (byte index)
	copy sa dx	# X = s.X
ps1:
	lbyt		# A = byte at (T, X)
	jaz ps_nl	# null byte? go print newline
	sta ,b -074	# save char to scratch (unused arg slot)
ps2:
	iox 0306	# A = output status
	copy sa dd	# D = status
	saa 010		# A = 8 (bit 3 mask)
	rand sd da	# A = status & 8
	jaz ps2		# not ready, poll again
	lda ,b -074	# A = char (restore)
	iox 0305	# write char to terminal
	rinc dx		# X++ (advance to next byte)
	jmp ps1		# next character
ps_nl:
	# Print newline
	saa 012		# A = '\n' (012 octal = 10 decimal)
	sta ,b -074	# save newline to scratch
ps3:
	iox 0306	# A = output status
	copy sa dd	# D = status
	saa 010		# A = 8 (bit 3 mask)
	rand sd da	# A = status & 8
	jaz ps3		# not ready, poll again
	lda ,b -074	# A = '\n'
	iox 0305	# write newline
	saa 0		# A = 0 (return value)
	exit		# return 0
