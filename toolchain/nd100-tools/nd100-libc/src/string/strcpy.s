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
#   strcpy:
#     arg0 (dst): dst.T at B-076, dst.X at B-075
#     arg1 (src): src.T at B-074, src.X at B-073
#   strncpy:
#     arg0 (dst): dst.T at B-076, dst.X at B-075
#     arg1 (src): src.T at B-074, src.X at B-073
#     arg2 (n):   at B-072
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
	# Phase 1: find length of src (strlen)
	lda ,b -074	# A = src.T
	copy sa dt	# T = src.T
	lda ,b -073	# A = src.X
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
	# But we need dst.T and src.T as word addresses
	# For MOVBF: A = src word addr, X = dst word addr
	# Since char ptrs may have non-zero X offsets, convert to word+byte
	# For simplicity, use the T part (word address) directly
	# and set bit15 of descriptors based on X part
	lda ,b -073	# A = src.X (byte index)
	jaz cp3		# if src.X == 0, src starts at MSB (bit15=0)
	# src starts at LSB (bit15=1): set bit 15 of src descriptor (D)
	saa 01		# A = 1
	sha zin 017	# A <<= 15, A = 0x8000
	rora sa dd	# D = D | 0x8000 (set bit 15)
cp3:
	lda ,b -075	# A = dst.X (byte index)
	jaz cp4		# if dst.X == 0, dst starts at MSB (bit15=0)
	# dst starts at LSB (bit15=1): set bit 15 of dst descriptor (T)
	saa 01		# A = 1
	sha zin 017	# A <<= 15, A = 0x8000
	rora sa dt	# T = T | 0x8000 (set bit 15)
cp4:
	lda ,b -076	# A = dst.T (word address)
	copy sa dx	# X = dst word address
	lda ,b -074	# A = src.T (word address)
	movbf		# block copy!
	saa 0		# overlap filler (skipped on success)
	# Return original dst in A:D (A=word addr, D=byte index)
	lda ,b -075	# A = dst.X
	copy sa dd	# D = dst.X (byte index)
	lda ,b -076	# A = dst.T (word addr)
	exit		# return dst in A:D

	# --- strncpy ---
	# Copy up to n chars from src to dst, zero-pad if src < n

	.globl _strncpy
_strncpy:
	# Phase 1: find length of src (up to n)
	lda ,b -074	# A = src.T
	copy sa dt	# T = src.T
	lda ,b -073	# A = src.X
	copy sa dx	# X = src.X
	copy sx dd	# D = src.X_initial
	lda ,b -072	# A = n
	sta ,b -071	# save n to scratch
np1:
	lda ,b -071	# A = remaining count
	jaz np2		# count exhausted? stop scanning
	lbyt		# A = byte at (T, X)
	jaz np2		# null? stop scanning
	rinc dx		# X++
	lda ,b -071
	aaa -1
	sta ,b -071	# count--
	jmp np1
np2:
	# Compute actual chars to copy (may be less than n)
	copy sx da	# A = X_current
	rsub sd da	# A = X_current - X_initial = chars found
	sta ,b -070	# save copy_len to scratch

	# Phase 2: MOVBF copy the found portion
	lda ,b -070	# A = copy_len
	jaz np4		# nothing to copy? skip to zero pad
	copy sa dt	# T = copy_len (dst descriptor)
	copy sa dd	# D = copy_len (src descriptor)
	# Set byte position bits
	lda ,b -073	# src.X
	jaz np2a
	saa 01
	sha zin 017
	rora sa dd	# set bit 15 of src descriptor
np2a:
	lda ,b -075	# dst.X
	jaz np2b
	saa 01
	sha zin 017
	rora sa dt	# set bit 15 of dst descriptor
np2b:
	lda ,b -076	# dst.T
	copy sa dx	# X = dst word addr
	lda ,b -074	# A = src.T
	movbf
	saa 0		# skip filler

np4:
	# Phase 3: Zero-pad remainder (n - copy_len bytes)
	lda ,b -072	# A = n (original)
	copy sa dd	# D = n
	lda ,b -070	# A = copy_len
	rsub sa dd	# D = n - copy_len = pad_len
	copy sd da	# A = pad_len
	jaz np5		# no padding needed
	# BFILL to zero-pad
	# Need dst + copy_len as start address
	# dst starts at dst.T, dst.X. After copying copy_len bytes,
	# position is dst.T + (dst.X + copy_len)/2, byte (dst.X + copy_len) & 1
	copy sa dt	# T = pad_len (BFILL descriptor)
	# Compute destination word addr for padding
	lda ,b -075	# A = dst.X
	copy sa dx	# X = dst.X
	lda ,b -070	# A = copy_len
	radd sx da	# A = dst.X + copy_len
	copy sa dx	# X = dst.X + copy_len (running byte counter)
	# Convert to word addr + byte pos for BFILL
	sha zin -1	# A = (dst.X + copy_len) / 2 = word offset
	radd sa dd	# D = ... (scratch)
	lda ,b -076	# A = dst.T
	radd sd da	# A = dst.T + word_offset
	copy sa dx	# X = pad start word addr (for BFILL)
	# Set byte position in T
	lda ,b -075	# A = dst.X
	copy sa dd	# D = dst.X
	lda ,b -070	# A = copy_len
	radd sd da	# A = dst.X + copy_len
	saa 01		# ... actually this is getting too complex
	# Simpler: just use SBYT loop for zero padding
	lda ,b -076	# dst.T
	copy sa dt
	lda ,b -075	# dst.X
	copy sa dx	# X = dst.X
	lda ,b -070	# copy_len
	radd sx da	# A = dst.X + copy_len
	copy sa dx	# X = start of padding region
	lda ,b -072	# n
	copy sa dd	# D = n
	lda ,b -070	# copy_len
	rsub sa dd	# D = n - copy_len = pad_count
np4a:
	copy sd da	# A = pad_count
	jaz np5		# done padding
	saa 0		# A = 0 (null byte)
	sbyt		# store null at (T, X)
	rinc dx		# X++
	rdcr dd		# pad_count--
	jmp np4a
np5:
	# Return original dst in A:D (A=word addr, D=byte index)
	lda ,b -075
	copy sa dd	# D = dst.X (byte index)
	lda ,b -076
	exit		# A = dst.T (word addr)
