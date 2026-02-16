# strchr.s - Find character in string (leaf, hand-optimized)
#
# char *strchr(char *s, int c)
# char *strrchr(char *s, int c)
#
# Leaf functions using LBYT + RINC DX running counter.
# 5 instructions per byte for strchr (vs compiler's ~24).
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (s): s.T at B-076, s.X at B-075
#   arg1 (c): at B-074
#
# Returns char*: D = word address, X = byte index
# Returns NULL: D = 0, X = 0
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strchr ---

	.globl _strchr
_strchr:
	lda ,b -076	# A = s.T (word address)
	copy sa dt	# T = s.T
	lda ,b -075	# A = s.X (byte index)
	copy sa dx	# X = s.X
	lda ,b -074	# A = c (search character)
	copy sa dd	# D = c
sc1:
	lbyt		# A = byte at (T, X)
	jaz sc3		# null terminator? go check if c == '\0'
	skp dd ueq sa	# skip if D(c) != A(byte) -- no match
	jmp sc2		# not skipped: D == A, match found!
	rinc dx		# X++ (advance to next byte)
	jmp sc1		# continue scanning
sc2:
	# Found match: return char* in A:D (A=word addr, D=byte index)
	copy sx dd	# D = X (byte index)
	copy st da	# A = T (word address)
	exit		# return char* in A:D
sc3:
	# Hit null terminator. If c == '\0', return pointer to it
	copy sd da	# A = c
	jaz sc2		# if c == 0, the null IS the match
	# Not found: return NULL (A=0, D=0)
	saa 0		# A = 0 (NULL word addr)
	copy sa dd	# D = 0 (NULL byte index)
	exit		# return NULL

	# --- strrchr ---

	.globl _strrchr
_strrchr:
	lda ,b -076	# A = s.T (word address)
	copy sa dt	# T = s.T
	lda ,b -075	# A = s.X (byte index)
	copy sa dx	# X = s.X
	lda ,b -074	# A = c (search character)
	copy sa dd	# D = c
	# Initialize last match to NULL
	stz ,b -073	# last.T = 0
	stz ,b -072	# last.X = 0
sr1:
	lbyt		# A = byte at (T, X)
	jaz sr3		# null terminator?
	skp dd ueq sa	# skip if D(c) != A(byte)
	jmp sr2		# match found
	rinc dx		# X++ (advance)
	jmp sr1		# continue scanning
sr2:
	# Save current position as last match
	copy st da
	sta ,b -073	# last.T = current T
	copy sx da
	sta ,b -072	# last.X = current X
	rinc dx		# X++ (advance past match)
	jmp sr1		# continue scanning
sr3:
	# Hit null. If c == '\0', return pointer to the null byte
	copy sd da	# A = c
	jaz sr4		# c == 0: return pointer to null terminator
	# Return last match (or NULL if never matched)
	lda ,b -072	# A = last.X
	copy sa dd	# D = last.X (byte index)
	lda ,b -073	# A = last.T (word addr)
	exit		# return char* in A:D (or NULL if 0:0)
sr4:
	# c == '\0': return pointer to the null terminator
	copy sx dd	# D = X (byte index of null)
	copy st da	# A = T (word address of null)
	exit		# return char* in A:D
