# strcmp.s - Compare strings (split I/D safe)
#
# int strcmp(char *s1, char *s2)
# int strncmp(char *s1, char *s2, size_t n)
#
# Uses csav/cret frame to access args and scratch via B-indexed
# addressing (D-space), avoiding indirect literal pool references
# to data section variables which break in split I/D mode (PTM=1).
#
# On entry (csav convention):
#   strcmp:
#     B+2 = s1.T, B+3 = s1.X, B+4 = s2.T, B+5 = s2.X
#   strncmp:
#     B+2 = s1.T, B+3 = s1.X, B+4 = s2.T, B+5 = s2.X, B+6 = n
#
# Returns: difference in A register (0 if equal)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strcmp ---

	.globl _strcmp
	.globl csav
	.globl cret
_strcmp:
	ldt [.word 04 ]
	copy sl da
	jpl i [.word csav ]
	.word 04
	jmp eq_body
eq_body:
	# B-2=s1.X running  B-3=s2.X running
	lda ,b 3	# s1.X
	sta ,b -2	# s1.X running
	lda ,b 5	# s2.X
	sta ,b -3	# s2.X running
eq1:
	# Read s1 byte
	lda ,b 2	# s1.T
	copy sa dt
	lda ,b -2	# s1.X running
	copy sa dx
	lbyt		# A = *s1
	copy sa dd	# D = *s1
	jaz eq3		# s1 null byte? go to end check
	# Read s2 byte
	lda ,b 4	# s2.T
	copy sa dt
	lda ,b -3	# s2.X running
	copy sa dx
	lbyt		# A = *s2
	# Compare: D = *s1, A = *s2
	skp dd ueq sa	# skip if *s1 != *s2
	jmp eq2		# *s1 == *s2, continue
	# Not equal: return *s1 - *s2
	rsub sa dd	# D = *s1 - *s2
	copy sd da
	jmp i [.word cret ]
eq2:
	# Equal non-null: advance both counters
	lda ,b -2
	rinc da
	sta ,b -2	# s1.X++
	lda ,b -3
	rinc da
	sta ,b -3	# s2.X++
	jmp eq1
eq3:
	# *s1 == 0. Load *s2 for final comparison.
	lda ,b 4	# s2.T
	copy sa dt
	lda ,b -3	# s2.X running
	copy sa dx
	lbyt		# A = *s2
	radd cm1 cld ad1 sa da	# A = -*s2
	jmp i [.word cret ]

	# --- strncmp ---

	.globl _strncmp
_strncmp:
	ldt [.word 06 ]
	copy sl da
	jpl i [.word csav ]
	.word 06
	jmp nc_body
nc_body:
	# B-2=s1.X running  B-3=s2.X running  B-4=n remaining
	lda ,b 3
	sta ,b -2	# s1.X running
	lda ,b 5
	sta ,b -3	# s2.X running
	lda ,b 6
	sta ,b -4	# n remaining
	jaz nc_eq	# if n == 0, return 0
nc1:
	lda ,b 2	# s1.T
	copy sa dt
	lda ,b -2
	copy sa dx
	lbyt		# A = *s1
	copy sa dd	# D = *s1
	jaz nc2		# s1 null?
	lda ,b 4	# s2.T
	copy sa dt
	lda ,b -3
	copy sa dx
	lbyt		# A = *s2
	skp dd ueq sa
	jmp nc4		# equal, continue
	rsub sa dd
	copy sd da
	jmp i [.word cret ]
nc4:
	lda ,b -2
	rinc da
	sta ,b -2	# s1.X++
	lda ,b -3
	rinc da
	sta ,b -3	# s2.X++
	lda ,b -4
	aaa -1
	sta ,b -4	# n--
	jaz nc_eq
	jmp nc1
nc2:
	lda ,b 4	# s2.T
	copy sa dt
	lda ,b -3
	copy sa dx
	lbyt		# A = *s2
	radd cm1 cld ad1 sa da
	jmp i [.word cret ]
nc_eq:
	saa 0
	jmp i [.word cret ]
