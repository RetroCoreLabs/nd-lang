# strcpy.s - Copy strings (split I/D safe)
#
# char *strcpy(char *dst, char *src)
# char *strncpy(char *dst, char *src, size_t n)
#
# strcpy: Phase 1 strlen scan + Phase 2 MOVBF block copy.
# strncpy: bounded copy + zero pad remainder.
#
# Uses csav/cret frame to access args and scratch via B-indexed
# addressing (D-space), avoiding indirect literal pool references
# to data section variables which break in split I/D mode (PTM=1)
# because LDA/STA indirect fetches go through D-space, not I-space.
#
# On entry (csav convention):
#   B+2 = dst.T (word address)
#   B+3 = dst.X (byte index)
#   B+4 = src.T (word address)
#   B+5 = src.X (byte index)
#   strncpy: B+6 = n (max bytes)
#
# Returns char*: A = dst.T (word addr), D = dst.X (byte index)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strcpy ---
	# Strategy: scan src for length, then use MOVBF to block copy

	.globl _strcpy
	.globl csav
	.globl cret
_strcpy:
	ldt [.word 06 ]
	copy sl da
	jpl i [.word csav ]
	.word 06
	jmp cp_body
cp_body:
	# B+2=dst.T  B+3=dst.X  B+4=src.T  B+5=src.X
	# B-2=scratch(byte_count)

	# Phase 1: find length of src (strlen)
	lda ,b 4	# src.T
	copy sa dt	# T = src.T
	lda ,b 5	# src.X
	copy sa dx	# X = src.X
	copy sx dd	# D = src.X_initial
cp1:
	lbyt		# A = byte at (T, X)
	jaz cp2		# null? found end
	rinc dx		# X++
	jmp cp1
cp2:
	# X points at the null byte
	rinc dx		# X++ past null (include null in copy count)
	copy sx da	# A = X_final + 1
	rsub sd da	# A = byte_count = (X_final+1) - X_initial
	sta ,b -2	# save byte_count

	# Phase 2: MOVBF block copy (byte_count bytes including null)
	lda ,b -2	# byte_count
	copy sa dt	# T = byte_count (dst descriptor)
	copy sa dd	# D = byte_count (src descriptor)
	# Set APT bit (bit 14) so MOVBF routes through D-space.
	# Safe for both 0407 (ignored) and 0411 (required).
	saa 01
	sha zin 016	# A = 040000 (bit 14)
	rora sa dd	# D |= 040000 (src APT)
	rora sa dt	# T |= 040000 (dst APT)
	# Set byte position bits
	lda ,b 5	# src.X (byte index)
	jaz cp3		# if src.X == 0, src starts at MSB (bit15=0)
	# src starts at LSB (bit15=1): set bit 15 of src descriptor (D)
	saa 01		# A = 1
	sha zin 017	# A <<= 15, A = 0x8000
	rora sa dd	# D = D | 0x8000 (set bit 15)
cp3:
	lda ,b 3	# dst.X (byte index)
	jaz cp4		# if dst.X == 0, dst starts at MSB (bit15=0)
	# dst starts at LSB (bit15=1): set bit 15 of dst descriptor (T)
	saa 01		# A = 1
	sha zin 017	# A <<= 15, A = 0x8000
	rora sa dt	# T = T | 0x8000 (set bit 15)
cp4:
	lda ,b 2	# dst.T (word address)
	copy sa dx	# X = dst word address
	lda ,b 4	# src.T (word address)
	movbf		# block copy!
	saa 0		# overlap filler (skipped on success)
	# Return original dst in A:D (A=word addr, D=byte index)
	lda ,b 3	# dst.X
	copy sa dd	# D = dst.X (byte index)
	lda ,b 2	# dst.T (word addr)
	jmp i [.word cret ]

	# --- strncpy ---
	# Copy up to n chars from src to dst, zero-pad if src < n

	.globl _strncpy
_strncpy:
	ldt [.word 010 ]
	copy sl da
	jpl i [.word csav ]
	.word 010
	jmp np_body
np_body:
	# B+2=dst.T  B+3=dst.X  B+4=src.T  B+5=src.X  B+6=n
	# B-2=scratch(n_remaining)  B-3=scratch(copy_len)

	# Copy n to scratch (we decrement it during scan)
	lda ,b 6	# n
	sta ,b -2	# n_remaining

	# Phase 1: find length of src (up to n)
	lda ,b 4	# src.T
	copy sa dt	# T = src.T
	lda ,b 5	# src.X
	copy sa dx	# X = src.X
	copy sx dd	# D = src.X_initial
np1:
	lda ,b -2	# remaining count
	jaz np2		# count exhausted? stop scanning
	lbyt		# A = byte at (T, X)
	jaz np2		# null? stop scanning
	rinc dx		# X++
	lda ,b -2
	aaa -1
	sta ,b -2	# count--
	jmp np1
np2:
	# Compute actual chars to copy
	copy sx da	# A = X_current
	rsub sd da	# A = X_current - X_initial = chars found
	sta ,b -3	# save copy_len

	# Phase 2: MOVBF copy the found portion
	lda ,b -3	# copy_len
	jaz np4		# nothing to copy? skip to zero pad
	copy sa dt	# T = copy_len (dst descriptor)
	copy sa dd	# D = copy_len (src descriptor)
	# Set APT bit (bit 14) for D-space routing
	saa 01
	sha zin 016	# A = 040000 (bit 14)
	rora sa dd	# D |= 040000 (src APT)
	rora sa dt	# T |= 040000 (dst APT)
	# Set byte position bits
	lda ,b 5	# src.X
	jaz np2a
	saa 01
	sha zin 017
	rora sa dd	# set bit 15 of src descriptor
np2a:
	lda ,b 3	# dst.X
	jaz np2b
	saa 01
	sha zin 017
	rora sa dt	# set bit 15 of dst descriptor
np2b:
	lda ,b 2	# dst.T
	copy sa dx	# X = dst word addr
	lda ,b 4	# A = src.T
	movbf
	saa 0		# skip filler

np4:
	# Phase 3: Zero-pad remainder
	# n_remaining (B-2) holds the count left after Phase 1 scan
	lda ,b -2	# remaining n
	jaz np5		# no padding needed
	# Use SBYT loop for zero padding
	lda ,b 2	# dst.T
	copy sa dt
	lda ,b 3	# dst.X
	copy sa dx	# X = dst.X
	lda ,b -3	# copy_len
	radd sx da	# A = dst.X + copy_len
	copy sa dx	# X = start of padding region
np4a:
	lda ,b -2	# pad_count
	jaz np5		# done padding
	saa 0		# A = 0 (null byte)
	sbyt		# store null at (T, X)
	rinc dx		# X++
	lda ,b -2
	aaa -1
	sta ,b -2	# pad_count--
	jmp np4a
np5:
	# Return original dst in A:D (A=word addr, D=byte index)
	lda ,b 3	# dst.X
	copy sa dd	# D = dst.X (byte index)
	lda ,b 2	# dst.T (word addr)
	jmp i [.word cret ]
