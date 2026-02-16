# strcmp.s - Compare strings (leaf, hand-optimized)
#
# int strcmp(char *s1, char *s2)
# int strncmp(char *s1, char *s2, size_t n)
#
# Leaf functions using LBYT with alternating pointer loads.
# ~21 instructions per byte (vs compiler's ~24).
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   strcmp:
#     arg0 (s1): s1.T at B-076, s1.X at B-075
#     arg1 (s2): s2.T at B-074, s2.X at B-073
#   strncmp:
#     arg0 (s1): s1.T at B-076, s1.X at B-075
#     arg1 (s2): s2.T at B-074, s2.X at B-073
#     arg2 (n):  at B-072
#
# Returns: difference in A register
#
# Uses scratch: B-072 for s1.X running counter
#               B-073 is s2.X (modified in place as running counter)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- strcmp ---

	.globl _strcmp
_strcmp:
	lda ,b -075	# A = s1.X (byte index)
	sta ,b -072	# save s1.X to scratch (running counter)
eq1:
	# Read s1 byte
	lda ,b -076	# A = s1.T (word addr, constant)
	copy sa dt	# T = s1.T
	lda ,b -072	# A = s1.X (running counter)
	copy sa dx	# X = s1.X
	lbyt		# A = *s1
	copy sa dd	# D = *s1
	jaz eq3		# s1 null byte? go to end check
	# Read s2 byte
	lda ,b -074	# A = s2.T (word addr, constant)
	copy sa dt	# T = s2.T
	lda ,b -073	# A = s2.X (running counter)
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
	lda ,b -072
	rinc da
	sta ,b -072	# s1.X++
	lda ,b -073
	rinc da
	sta ,b -073	# s2.X++
	jmp eq1		# next character
eq3:
	# *s1 == 0 (null). Load *s2 for final comparison.
	# D = 0 (from *s1)
	lda ,b -074	# A = s2.T
	copy sa dt	# T = s2.T
	lda ,b -073	# A = s2.X
	copy sa dx	# X = s2.X
	lbyt		# A = *s2
	# Return 0 - *s2 = -*s2
	radd cm1 cld ad1 sa da	# A = -A (negate *s2)
	exit		# return 0 if both null, negative if s2 not null

	# --- strncmp ---

	.globl _strncmp
_strncmp:
	lda ,b -072	# A = n
	jaz nc_eq	# if n == 0, return 0
	lda ,b -075	# A = s1.X
	sta ,b -071	# save s1.X to scratch (running counter)
	lda ,b -073	# s2.X
	sta ,b -070	# save s2.X to scratch (running counter)
nc1:
	# Read s1 byte
	lda ,b -076	# s1.T
	copy sa dt
	lda ,b -071	# s1.X running
	copy sa dx
	lbyt		# A = *s1
	copy sa dd	# D = *s1
	jaz nc2		# s1 null?
	# Read s2 byte
	lda ,b -074	# s2.T
	copy sa dt
	lda ,b -070	# s2.X running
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
	lda ,b -071
	rinc da
	sta ,b -071	# s1.X++
	lda ,b -070
	rinc da
	sta ,b -070	# s2.X++
	lda ,b -072	# n
	aaa -1
	sta ,b -072	# n--
	jaz nc_eq	# n exhausted, all compared equal
	jmp nc1
nc2:
	# *s1 == 0. Load *s2.
	lda ,b -074
	copy sa dt
	lda ,b -070
	copy sa dx
	lbyt		# A = *s2
	radd cm1 cld ad1 sa da	# A = -*s2
	exit
nc_eq:
	saa 0		# A = 0
	exit
