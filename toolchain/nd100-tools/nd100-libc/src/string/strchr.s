# strchr.s - Find character in string (leaf, hand-optimized)
#
# char *strchr(char *s, int c)
# char *strrchr(char *s, int c)
#
# Leaf functions using LBYT + RINC DX running counter.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (s): s.T at arg_base+0, s.X at arg_base+1
#   arg1 (c): at arg_base+2
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns char*: A = word address, D = byte index
# Returns NULL: A = 0, D = 0
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strchr ---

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
	# Uses .data scratch for last match position

	.globl _strrchr
_strrchr:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	lda ,x 2	# A = c
	copy sa dd	# D = c
	lda ,x 0	# A = s.T
	sta i Lsr_sT	# save s.T
	lda ,x 1	# A = s.X
	sta i Lsr_sX	# save s.X (needed for return)
	# Initialize last match to NULL
	saa 0
	sta i Lsr_lT	# last.T = 0
	sta i Lsr_lX	# last.X = 0
	# Load T:X for scanning
	lda i Lsr_sT
	copy sa dt
	lda i Lsr_sX
	copy sa dx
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
	sta i Lsr_lT	# last.T = current T
	copy sx da
	sta i Lsr_lX	# last.X = current X
	rinc dx		# X++ (advance past match)
	jmp sr1		# continue scanning
sr3:
	# Hit null. If c == '\0', return pointer to the null byte
	copy sd da	# A = c
	jaz sr4		# c == 0: return pointer to null terminator
	# Return last match (or NULL if never matched)
	lda i Lsr_lX	# A = last.X
	copy sa dd	# D = last.X (byte index)
	lda i Lsr_lT	# A = last.T (word addr)
	exit		# return char* in A:D (or NULL if 0:0)
sr4:
	# c == '\0': return pointer to the null terminator
	copy sx dd	# D = X (byte index of null)
	copy st da	# A = T (word address of null)
	exit		# return char* in A:D

Lsr_sT:	.word sr_sT
Lsr_sX:	.word sr_sX
Lsr_lT:	.word sr_lT
Lsr_lX:	.word sr_lX

	.data
sr_sT:	.word 0
sr_sX:	.word 0
sr_lT:	.word 0
sr_lX:	.word 0
