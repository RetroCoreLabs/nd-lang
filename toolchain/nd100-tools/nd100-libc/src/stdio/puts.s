# puts.s - Write string to console (leaf, hand-optimized)
#
# int puts(char *s)
#
# Leaf function with inline IOX polling (no csav/cret).
# Uses LBYT + RINC DX for string iteration.
# Saves char in D register during IOX poll (no scratch memory needed).
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (s): s.T at arg_base+0, s.X at arg_base+1
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns: 0 in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _puts
_puts:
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
ps1:
	lbyt		# A = byte at (T, X)
	jaz ps_nl	# null byte? go print newline
	copy sa dd	# D = char (save in D, preserved across IOX)
ps2:
	iox 0306	# A = output status
	sha zin 014	# bit 3 -> bit 15 (sign)
	skp da lst 0	# skip if ready (bit 15 set)
	  jmp ps2	# not ready, poll again
	copy sd da	# A = char (restore from D)
	iox 0305	# write char to terminal
	rinc dx		# X++ (advance to next byte)
	jmp ps1		# next character
ps_nl:
	# Print newline
	saa 012		# A = '\n' (012 octal = 10 decimal)
	copy sa dd	# D = '\n'
ps3:
	iox 0306	# A = output status
	sha zin 014	# bit 3 -> bit 15 (sign)
	skp da lst 0	# skip if ready
	  jmp ps3	# not ready, poll again
	copy sd da	# A = '\n'
	iox 0305	# write newline
	saa 0		# A = 0 (return value)
	exit		# return 0
