# strcat.s - Concatenate strings (leaf, hand-optimized)
#
# char *strcat(char *dst, char *src)
# char *strncat(char *dst, char *src, size_t n)
#
# strcat: find end of dst, then copy src using LBYT/SBYT loop.
# strncat: bounded copy, always null-terminates.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   strcat:
#     arg0 (dst): dst.T at B-076, dst.X at B-075
#     arg1 (src): src.T at B-074, src.X at B-073
#   strncat:
#     arg0 (dst): dst.T at B-076, dst.X at B-075
#     arg1 (src): src.T at B-074, src.X at B-073
#     arg2 (n):   at B-072
#
# Returns char*: A = dst.T (word addr), D = dst.X (byte index)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strcat ---

	.globl _strcat
_strcat:
	# Phase 1: find end of dst (scan for null)
	lda ,b -076	# A = dst.T
	copy sa dt	# T = dst.T
	lda ,b -075	# A = dst.X
	copy sa dx	# X = dst.X
ca1:
	lbyt		# A = byte at dst
	jaz ca2		# null? found end of dst
	rinc dx		# X++
	jmp ca1
ca2:
	# T:X now points to null terminator of dst
	# Save dst end position
	copy st da
	sta ,b -072	# save dst_end.T
	copy sx da
	sta ,b -071	# save dst_end.X

	# Phase 2: copy src to dst end using LBYT/SBYT
	lda ,b -073	# A = src.X
	sta ,b -070	# save src.X running counter
ca3:
	# Read src byte
	lda ,b -074	# src.T
	copy sa dt
	lda ,b -070	# src.X running
	copy sa dx
	lbyt		# A = src byte
	jaz ca4		# null? done copying
	copy sa dd	# D = src byte
	# Write to dst end
	lda ,b -072	# dst_end.T
	copy sa dt
	lda ,b -071	# dst_end.X
	copy sa dx
	copy sd da	# A = src byte
	sbyt		# store byte at dst end
	# Advance both pointers
	lda ,b -070
	rinc da
	sta ,b -070	# src.X++
	lda ,b -071
	rinc da
	sta ,b -071	# dst_end.X++
	jmp ca3
ca4:
	# Write null terminator
	lda ,b -072	# dst_end.T
	copy sa dt
	lda ,b -071	# dst_end.X
	copy sa dx
	saa 0		# A = 0 (null)
	sbyt		# store null terminator
	# Return original dst in A:D (A=word addr, D=byte index)
	lda ,b -075
	copy sa dd	# D = dst.X (byte index)
	lda ,b -076	# A = dst.T (word addr)
	exit

	# --- strncat ---

	.globl _strncat
_strncat:
	# Phase 1: find end of dst
	lda ,b -076
	copy sa dt
	lda ,b -075
	copy sa dx
na1:
	lbyt
	jaz na2
	rinc dx
	jmp na1
na2:
	# Save dst end position
	copy st da
	sta ,b -071	# dst_end.T
	copy sx da
	sta ,b -070	# dst_end.X

	# Phase 2: copy up to n bytes from src
	lda ,b -073	# src.X
	sta ,b -067	# src.X running counter
na3:
	lda ,b -072	# n
	jaz na4		# count exhausted
	# Read src byte
	lda ,b -074
	copy sa dt
	lda ,b -067	# src.X running
	copy sa dx
	lbyt
	jaz na4		# src null? stop
	copy sa dd	# D = byte
	# Write to dst end
	lda ,b -071
	copy sa dt
	lda ,b -070
	copy sa dx
	copy sd da
	sbyt
	# Advance pointers and decrement n
	lda ,b -067
	rinc da
	sta ,b -067	# src.X++
	lda ,b -070
	rinc da
	sta ,b -070	# dst_end.X++
	lda ,b -072
	aaa -1
	sta ,b -072	# n--
	jmp na3
na4:
	# Write null terminator
	lda ,b -071
	copy sa dt
	lda ,b -070
	copy sa dx
	saa 0
	sbyt
	# Return original dst in A:D (A=word addr, D=byte index)
	lda ,b -075
	copy sa dd	# D = dst.X (byte index)
	lda ,b -076	# A = dst.T (word addr)
	exit
