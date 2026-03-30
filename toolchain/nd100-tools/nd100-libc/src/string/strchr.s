# strchr.s - Find character in string (split I/D safe)
#
# char *strchr(char *s, int c)
# char *strrchr(char *s, int c)
#
# strchr: leaf function, pure register ops (already split I/D safe).
# strrchr: csav/cret with B-indexed scratch for last match position.
#
# Returns char*: A = word address, D = byte index
# Returns NULL: A = 0, D = 0
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strchr ---
	# Leaf function: no data section access, split I/D safe as-is.

	.globl _strchr
_strchr:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	lda ,x 2	# A = c (search character)
	copy sa dd	# D = c (stays in D throughout)
	lda ,x 0	# A = s.T
	copy sa dt	# T = s.T
	lda ,x 1	# A = s.X
	copy sa dx	# X = s.X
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
	# Uses csav/cret for split I/D safe scratch access.

	.globl _strrchr
	.globl csav
	.globl cret
_strrchr:
	ldt [.word 04 ]
	copy sl da
	jpl i [.word csav ]
	.word 04
	jmp sr_body
sr_body:
	# B+2=s.T  B+3=s.X  B+4=c
	# B-2=last.T  B-3=last.X

	lda ,b 4	# c
	copy sa dd	# D = c (stays in D throughout scan)
	# Initialize last match to NULL
	saa 0
	sta ,b -2	# last.T = 0
	sta ,b -3	# last.X = 0
	# Load T:X for scanning
	lda ,b 2	# s.T
	copy sa dt
	lda ,b 3	# s.X
	copy sa dx
sr1:
	lbyt		# A = byte at (T, X)
	jaz sr3		# null terminator?
	skp dd ueq sa	# skip if D(c) != A(byte)
	jmp sr2		# match found
	rinc dx		# X++ (advance)
	jmp sr1
sr2:
	# Save current position as last match
	copy st da
	sta ,b -2	# last.T = current T
	copy sx da
	sta ,b -3	# last.X = current X
	rinc dx		# X++ (advance past match)
	jmp sr1
sr3:
	# Hit null. If c == '\0', return pointer to the null byte
	copy sd da	# A = c
	jaz sr4		# c == 0: return pointer to null terminator
	# Return last match (or NULL if never matched)
	lda ,b -3	# last.X
	copy sa dd	# D = last.X (byte index)
	lda ,b -2	# last.T (word addr)
	jmp i [.word cret ]
sr4:
	# c == '\0': return pointer to the null terminator
	copy sx dd	# D = X (byte index of null)
	copy st da	# A = T (word address of null)
	jmp i [.word cret ]
