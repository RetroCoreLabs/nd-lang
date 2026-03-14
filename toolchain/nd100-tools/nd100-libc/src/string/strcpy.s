# strcpy.s - Copy strings (leaf, hand-optimized)
#
# char *strcpy(char *dst, char *src)
# char *strncpy(char *dst, char *src, size_t n)
#
# strcpy: Phase 1 strlen scan + Phase 2 MOVBF block copy.
# strncpy: bounded copy + zero pad remainder.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (dst): dst.T at arg_base+0, dst.X at arg_base+1
#   arg1 (src): src.T at arg_base+2, src.X at arg_base+3
#   strncpy also: arg2 (n): at arg_base+4
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns char*: A = dst.T (word addr), D = dst.X (byte index)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strcpy ---
	# Strategy: scan src for length, then use MOVBF to block copy

	.globl _strcpy
_strcpy:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load all args to .data scratch
	lda ,x 0	# dst.T
	sta i Lcp_dT
	lda ,x 1	# dst.X
	sta i Lcp_dX
	lda ,x 2	# src.T
	sta i Lcp_sT
	lda ,x 3	# src.X
	sta i Lcp_sX
	# Phase 1: find length of src (strlen)
	lda i Lcp_sT
	copy sa dt	# T = src.T
	lda i Lcp_sX
	copy sa dx	# X = src.X
	copy sx dd	# D = src.X_initial
cp1:
	lbyt		# A = byte at (T, X)
	jaz cp2		# null? found end
	rinc dx		# X++
	jmp cp1
cp2:
	# X_final points at the null byte
	# length = X_final - X_initial (not including null)
	rinc dx		# X++ past null (include null in copy count)
	copy sx da	# A = X_final + 1
	rsub sd da	# A = (X_final + 1) - X_initial = length + 1

	# Phase 2: MOVBF block copy (length+1 bytes including null)
	# A = byte count
	copy sa dt	# T = byte count (dst descriptor: bit15=0=MSB)
	copy sa dd	# D = byte count (src descriptor: bit15=0=MSB)
	# Set byte position bits
	lda i Lcp_sX	# A = src.X (byte index)
	jaz cp3		# if src.X == 0, src starts at MSB (bit15=0)
	# src starts at LSB (bit15=1): set bit 15 of src descriptor (D)
	saa 01		# A = 1
	sha zin 017	# A <<= 15, A = 0x8000
	rora sa dd	# D = D | 0x8000 (set bit 15)
cp3:
	lda i Lcp_dX	# A = dst.X (byte index)
	jaz cp4		# if dst.X == 0, dst starts at MSB (bit15=0)
	# dst starts at LSB (bit15=1): set bit 15 of dst descriptor (T)
	saa 01		# A = 1
	sha zin 017	# A <<= 15, A = 0x8000
	rora sa dt	# T = T | 0x8000 (set bit 15)
cp4:
	lda i Lcp_dT	# A = dst.T (word address)
	copy sa dx	# X = dst word address
	lda i Lcp_sT	# A = src.T (word address)
	movbf		# block copy!
	saa 0		# overlap filler (skipped on success)
	# Return original dst in A:D (A=word addr, D=byte index)
	lda i Lcp_dX	# A = dst.X
	copy sa dd	# D = dst.X (byte index)
	lda i Lcp_dT	# A = dst.T (word addr)
	exit		# return dst in A:D

Lcp_dT:	.word cp_dT
Lcp_dX:	.word cp_dX
Lcp_sT:	.word cp_sT
Lcp_sX:	.word cp_sX

	# --- strncpy ---
	# Copy up to n chars from src to dst, zero-pad if src < n

	.globl _strncpy
_strncpy:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load all args to .data scratch
	lda ,x 0	# dst.T
	sta i Lnp_dT
	lda ,x 1	# dst.X
	sta i Lnp_dX
	lda ,x 2	# src.T
	sta i Lnp_sT
	lda ,x 3	# src.X
	sta i Lnp_sX
	lda ,x 4	# n
	sta i Lnp_n
	# Phase 1: find length of src (up to n)
	lda i Lnp_sT
	copy sa dt	# T = src.T
	lda i Lnp_sX
	copy sa dx	# X = src.X
	copy sx dd	# D = src.X_initial
np1:
	lda i Lnp_n	# A = remaining count
	jaz np2		# count exhausted? stop scanning
	lbyt		# A = byte at (T, X)
	jaz np2		# null? stop scanning
	rinc dx		# X++
	lda i Lnp_n
	aaa -1
	sta i Lnp_n	# count--
	jmp np1
np2:
	# Compute actual chars to copy (may be less than n)
	copy sx da	# A = X_current
	rsub sd da	# A = X_current - X_initial = chars found
	sta i Lnp_clen	# save copy_len

	# Phase 2: MOVBF copy the found portion
	lda i Lnp_clen	# A = copy_len
	jaz np4		# nothing to copy? skip to zero pad
	copy sa dt	# T = copy_len (dst descriptor)
	copy sa dd	# D = copy_len (src descriptor)
	# Set byte position bits
	lda i Lnp_sX	# src.X
	jaz np2a
	saa 01
	sha zin 017
	rora sa dd	# set bit 15 of src descriptor
np2a:
	lda i Lnp_dX	# dst.X
	jaz np2b
	saa 01
	sha zin 017
	rora sa dt	# set bit 15 of dst descriptor
np2b:
	lda i Lnp_dT	# dst.T
	copy sa dx	# X = dst word addr
	lda i Lnp_sT	# A = src.T
	movbf
	saa 0		# skip filler

np4:
	# Phase 3: Zero-pad remainder (n_orig - copy_len bytes)
	# Reload n from args (we consumed it during scan, need original)
	# Actually n was decremented during scan. pad_len = current n value
	# Wait - n was decremented by copy_len chars during Phase 1.
	# The remaining n IS the pad count.
	lda i Lnp_n	# A = remaining n (after scan)
	jaz np5		# no padding needed
	# Use SBYT loop for zero padding
	lda i Lnp_dT	# dst.T
	copy sa dt
	lda i Lnp_dX	# dst.X
	copy sa dx	# X = dst.X
	lda i Lnp_clen	# copy_len
	radd sx da	# A = dst.X + copy_len
	copy sa dx	# X = start of padding region
np4a:
	lda i Lnp_n	# A = pad_count
	jaz np5		# done padding
	saa 0		# A = 0 (null byte)
	sbyt		# store null at (T, X)
	rinc dx		# X++
	lda i Lnp_n
	aaa -1
	sta i Lnp_n	# pad_count--
	jmp np4a
np5:
	# Return original dst in A:D (A=word addr, D=byte index)
	lda i Lnp_dX
	copy sa dd	# D = dst.X (byte index)
	lda i Lnp_dT
	exit		# A = dst.T (word addr)

Lnp_dT:	.word np_dT
Lnp_dX:	.word np_dX
Lnp_sT:	.word np_sT
Lnp_sX:	.word np_sX
Lnp_n:		.word np_n
Lnp_clen:	.word np_clen

	.data
cp_dT:	.word 0
cp_dX:	.word 0
cp_sT:	.word 0
cp_sX:	.word 0
np_dT:	.word 0
np_dX:	.word 0
np_sT:	.word 0
np_sX:	.word 0
np_n:	.word 0
np_clen: .word 0
