# strcmp.s - Compare strings (leaf, hand-optimized)
#
# int strcmp(char *s1, char *s2)
# int strncmp(char *s1, char *s2, size_t n)
#
# Leaf functions using LBYT with alternating pointer loads.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   strcmp:
#     arg0 (s1): s1.T at arg_base+0, s1.X at arg_base+1
#     arg1 (s2): s2.T at arg_base+2, s2.X at arg_base+3
#   strncmp:
#     arg0 (s1): s1.T at arg_base+0, s1.X at arg_base+1
#     arg1 (s2): s2.T at arg_base+2, s2.X at arg_base+3
#     arg2 (n):  at arg_base+4
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns: difference in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strcmp ---

	.globl _strcmp
_strcmp:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load all args to .data scratch
	lda ,x 0	# s1.T
	sta i Leq_s1T
	lda ,x 1	# s1.X
	sta i Leq_s1X
	lda ,x 2	# s2.T
	sta i Leq_s2T
	lda ,x 3	# s2.X
	sta i Leq_s2X
eq1:
	# Read s1 byte
	lda i Leq_s1T
	copy sa dt	# T = s1.T
	lda i Leq_s1X
	copy sa dx	# X = s1.X
	lbyt		# A = *s1
	copy sa dd	# D = *s1
	jaz eq3		# s1 null byte? go to end check
	# Read s2 byte
	lda i Leq_s2T
	copy sa dt	# T = s2.T
	lda i Leq_s2X
	copy sa dx	# X = s2.X
	lbyt		# A = *s2
	# Compare: D = *s1, A = *s2
	skp dd ueq sa	# skip if *s1 != *s2 (unequal)
	jmp eq2		# not skipped: *s1 == *s2, continue
	# Not equal: return *s1 - *s2
	rsub sa dd	# D = D - A = *s1 - *s2
	copy sd da	# A = *s1 - *s2
	exit
eq2:
	# Equal non-null: advance both counters
	lda i Leq_s1X
	rinc da
	sta i Leq_s1X	# s1.X++
	lda i Leq_s2X
	rinc da
	sta i Leq_s2X	# s2.X++
	jmp eq1		# next character
eq3:
	# *s1 == 0 (null). Load *s2 for final comparison.
	lda i Leq_s2T
	copy sa dt	# T = s2.T
	lda i Leq_s2X
	copy sa dx	# X = s2.X
	lbyt		# A = *s2
	# Return 0 - *s2 = -*s2
	radd cm1 cld ad1 sa da	# A = -A (negate *s2)
	exit		# return 0 if both null, negative if s2 not null

Leq_s1T: .word eq_s1T
Leq_s1X: .word eq_s1X
Leq_s2T: .word eq_s2T
Leq_s2X: .word eq_s2X

	# --- strncmp ---

	.globl _strncmp
_strncmp:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load all args to .data scratch
	lda ,x 0	# s1.T
	sta i Lnc_s1T
	lda ,x 1	# s1.X
	sta i Lnc_s1X
	lda ,x 2	# s2.T
	sta i Lnc_s2T
	lda ,x 3	# s2.X
	sta i Lnc_s2X
	lda ,x 4	# n
	sta i Lnc_n
	jaz nc_eq	# if n == 0, return 0
nc1:
	# Read s1 byte
	lda i Lnc_s1T
	copy sa dt
	lda i Lnc_s1X
	copy sa dx
	lbyt		# A = *s1
	copy sa dd	# D = *s1
	jaz nc2		# s1 null?
	# Read s2 byte
	lda i Lnc_s2T
	copy sa dt
	lda i Lnc_s2X
	copy sa dx
	lbyt		# A = *s2
	# Compare
	skp dd ueq sa	# skip if *s1 != *s2
	jmp nc4		# equal, continue
	# Not equal: return *s1 - *s2
	rsub sa dd
	copy sd da
	exit
nc4:
	# Equal: advance counters, check n
	lda i Lnc_s1X
	rinc da
	sta i Lnc_s1X	# s1.X++
	lda i Lnc_s2X
	rinc da
	sta i Lnc_s2X	# s2.X++
	lda i Lnc_n
	aaa -1
	sta i Lnc_n	# n--
	jaz nc_eq	# n exhausted, all compared equal
	jmp nc1
nc2:
	# *s1 == 0. Load *s2.
	lda i Lnc_s2T
	copy sa dt
	lda i Lnc_s2X
	copy sa dx
	lbyt		# A = *s2
	radd cm1 cld ad1 sa da	# A = -*s2
	exit
nc_eq:
	saa 0		# A = 0
	exit

Lnc_s1T: .word nc_s1T
Lnc_s1X: .word nc_s1X
Lnc_s2T: .word nc_s2T
Lnc_s2X: .word nc_s2X
Lnc_n:   .word nc_n

	.data
eq_s1T:	.word 0
eq_s1X:	.word 0
eq_s2T:	.word 0
eq_s2X:	.word 0
nc_s1T:	.word 0
nc_s1X:	.word 0
nc_s2T:	.word 0
nc_s2X:	.word 0
nc_n:	.word 0
