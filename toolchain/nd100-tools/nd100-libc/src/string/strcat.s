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
#   arg0 (dst): dst.T at arg_base+0, dst.X at arg_base+1
#   arg1 (src): src.T at arg_base+2, src.X at arg_base+3
#   strncat also: arg2 (n): at arg_base+4
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns char*: A = dst.T (word addr), D = dst.X (byte index)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strcat ---

	.globl _strcat
_strcat:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load all args to .data scratch
	lda ,x 0	# dst.T
	sta i Lca_dT
	lda ,x 1	# dst.X
	sta i Lca_dX
	lda ,x 2	# src.T
	sta i Lca_sT
	lda ,x 3	# src.X
	sta i Lca_sX
	# Phase 1: find end of dst (scan for null)
	lda i Lca_dT
	copy sa dt	# T = dst.T
	lda i Lca_dX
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
	sta i Lca_deT	# dst_end.T
	copy sx da
	sta i Lca_deX	# dst_end.X

	# Phase 2: copy src to dst end using LBYT/SBYT
	lda i Lca_sX
	sta i Lca_srX	# src.X running counter
ca3:
	# Read src byte
	lda i Lca_sT
	copy sa dt
	lda i Lca_srX	# src.X running
	copy sa dx
	lbyt		# A = src byte
	jaz ca4		# null? done copying
	copy sa dd	# D = src byte
	# Write to dst end
	lda i Lca_deT
	copy sa dt
	lda i Lca_deX
	copy sa dx
	copy sd da	# A = src byte
	sbyt		# store byte at dst end
	# Advance both pointers
	lda i Lca_srX
	rinc da
	sta i Lca_srX	# src.X++
	lda i Lca_deX
	rinc da
	sta i Lca_deX	# dst_end.X++
	jmp ca3
ca4:
	# Write null terminator
	lda i Lca_deT
	copy sa dt
	lda i Lca_deX
	copy sa dx
	saa 0		# A = 0 (null)
	sbyt		# store null terminator
	# Return original dst in A:D (A=word addr, D=byte index)
	lda i Lca_dX
	copy sa dd	# D = dst.X (byte index)
	lda i Lca_dT	# A = dst.T (word addr)
	exit

Lca_dT:	 .word ca_dT
Lca_dX:	 .word ca_dX
Lca_sT:	 .word ca_sT
Lca_sX:	 .word ca_sX
Lca_deT: .word ca_deT
Lca_deX: .word ca_deX
Lca_srX: .word ca_srX

	# --- strncat ---

	.globl _strncat
_strncat:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load all args to .data scratch
	lda ,x 0	# dst.T
	sta i Lna_dT
	lda ,x 1	# dst.X
	sta i Lna_dX
	lda ,x 2	# src.T
	sta i Lna_sT
	lda ,x 3	# src.X
	sta i Lna_sX
	lda ,x 4	# n
	sta i Lna_n
	# Phase 1: find end of dst
	lda i Lna_dT
	copy sa dt
	lda i Lna_dX
	copy sa dx
na1:
	lbyt
	jaz na2
	rinc dx
	jmp na1
na2:
	# Save dst end position
	copy st da
	sta i Lna_deT	# dst_end.T
	copy sx da
	sta i Lna_deX	# dst_end.X

	# Phase 2: copy up to n bytes from src
	lda i Lna_sX
	sta i Lna_srX	# src.X running counter
na3:
	lda i Lna_n	# n
	jaz na4		# count exhausted
	# Read src byte
	lda i Lna_sT
	copy sa dt
	lda i Lna_srX	# src.X running
	copy sa dx
	lbyt
	jaz na4		# src null? stop
	copy sa dd	# D = byte
	# Write to dst end
	lda i Lna_deT
	copy sa dt
	lda i Lna_deX
	copy sa dx
	copy sd da
	sbyt
	# Advance pointers and decrement n
	lda i Lna_srX
	rinc da
	sta i Lna_srX	# src.X++
	lda i Lna_deX
	rinc da
	sta i Lna_deX	# dst_end.X++
	lda i Lna_n
	aaa -1
	sta i Lna_n	# n--
	jmp na3
na4:
	# Write null terminator
	lda i Lna_deT
	copy sa dt
	lda i Lna_deX
	copy sa dx
	saa 0
	sbyt
	# Return original dst in A:D (A=word addr, D=byte index)
	lda i Lna_dX
	copy sa dd	# D = dst.X (byte index)
	lda i Lna_dT	# A = dst.T (word addr)
	exit

Lna_dT:	 .word na_dT
Lna_dX:	 .word na_dX
Lna_sT:	 .word na_sT
Lna_sX:	 .word na_sX
Lna_deT: .word na_deT
Lna_deX: .word na_deX
Lna_srX: .word na_srX
Lna_n:	 .word na_n

	.data
ca_dT:	.word 0
ca_dX:	.word 0
ca_sT:	.word 0
ca_sX:	.word 0
ca_deT:	.word 0
ca_deX:	.word 0
ca_srX:	.word 0
na_dT:	.word 0
na_dX:	.word 0
na_sT:	.word 0
na_sX:	.word 0
na_deT:	.word 0
na_deX:	.word 0
na_srX:	.word 0
na_n:	.word 0
