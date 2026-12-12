# strcat.s - Concatenate strings (split I/D safe)
#
# char *strcat(char *dst, char *src)
# char *strncat(char *dst, char *src, size_t n)
#
# Uses csav/cret frame to access args and scratch via B-indexed
# addressing (D-space), avoiding indirect literal pool references
# to data section variables which break in split I/D mode (PTM=1).
#
# On entry (csav convention):
#   B+2 = dst.T, B+3 = dst.X, B+4 = src.T, B+5 = src.X
#   strncat: B+6 = n
#
# Returns char*: A = dst.T (word addr), D = dst.X (byte index)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strcat ---

	.globl _strcat
	.globl csav
	.globl cret
_strcat:
	ldt [.word 06 ]
	copy sl da
	jpl i [.word csav ]
	.word 06
	jmp ca_body
ca_body:
	# B-2=dst_end.T  B-3=dst_end.X  B-4=src.X_running

	# Phase 1: find end of dst
	lda ,b 2	# dst.T
	copy sa dt
	lda ,b 3	# dst.X
	copy sa dx
ca1:
	lbyt
	jaz ca2
	rinc dx
	jmp ca1
ca2:
	# Save dst end position
	copy st da
	sta ,b -2	# dst_end.T
	copy sx da
	sta ,b -3	# dst_end.X

	# Phase 2: copy src byte by byte
	lda ,b 5	# src.X
	sta ,b -4	# src.X_running
ca3:
	lda ,b 4	# src.T
	copy sa dt
	lda ,b -4	# src.X_running
	copy sa dx
	lbyt
	jaz ca4		# null? done
	copy sa dd	# D = src byte
	# Write to dst end
	lda ,b -2	# dst_end.T
	copy sa dt
	lda ,b -3	# dst_end.X
	copy sa dx
	copy sd da
	sbyt
	# Advance both pointers
	lda ,b -4
	rinc da
	sta ,b -4	# src.X++
	lda ,b -3
	rinc da
	sta ,b -3	# dst_end.X++
	jmp ca3
ca4:
	# Write null terminator
	lda ,b -2
	copy sa dt
	lda ,b -3
	copy sa dx
	saa 0
	sbyt
	# Return original dst
	lda ,b 3	# dst.X
	copy sa dd
	lda ,b 2	# dst.T
	jmp i [.word cret ]

	# --- strncat ---

	.globl _strncat
_strncat:
	ldt [.word 010 ]
	copy sl da
	jpl i [.word csav ]
	.word 010
	jmp na_body
na_body:
	# B-2=dst_end.T  B-3=dst_end.X  B-4=src.X_running  B-5=n_remaining
	lda ,b 6
	sta ,b -5	# n_remaining

	# Phase 1: find end of dst
	lda ,b 2
	copy sa dt
	lda ,b 3
	copy sa dx
na1:
	lbyt
	jaz na2
	rinc dx
	jmp na1
na2:
	copy st da
	sta ,b -2	# dst_end.T
	copy sx da
	sta ,b -3	# dst_end.X

	# Phase 2: copy up to n bytes
	lda ,b 5
	sta ,b -4	# src.X_running
na3:
	lda ,b -5	# n_remaining
	jaz na4
	lda ,b 4	# src.T
	copy sa dt
	lda ,b -4
	copy sa dx
	lbyt
	jaz na4		# src null? stop
	copy sa dd
	lda ,b -2
	copy sa dt
	lda ,b -3
	copy sa dx
	copy sd da
	sbyt
	lda ,b -4
	rinc da
	sta ,b -4	# src.X++
	lda ,b -3
	rinc da
	sta ,b -3	# dst_end.X++
	lda ,b -5
	aaa -1
	sta ,b -5	# n--
	jmp na3
na4:
	# Null terminate
	lda ,b -2
	copy sa dt
	lda ,b -3
	copy sa dx
	saa 0
	sbyt
	# Return original dst
	lda ,b 3
	copy sa dd
	lda ,b 2
	jmp i [.word cret ]
