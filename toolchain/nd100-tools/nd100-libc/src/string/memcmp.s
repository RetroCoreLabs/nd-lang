# memcmp.s - Compare memory (leaf, hand-optimized)
#
# int memcmp(void *s1, void *s2, size_t n)
#
# Leaf function using LBYT for byte-by-byte comparison.
#
# Note: Compiler passes char* (2 words) for pointer args in K&R C.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (s1): s1.T at B-076, s1.X at B-075
#   arg1 (s2): s2.T at B-074, s2.X at B-073
#   arg2 (n):  size_t (byte count) at B-072
#
# Returns: difference in A register (0 if equal, <0 or >0 if different)
#
# Uses scratch: B-071 for s1.X running counter
#               B-070 for s2.X running counter
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memcmp
_memcmp:
	lda ,b -072	# A = n (byte count)
	jaz mc_eq	# if n == 0, equal
	# Initialize running byte counters from char* args
	lda ,b -075	# A = s1.X
	sta ,b -071	# s1.X running counter
	lda ,b -073	# A = s2.X
	sta ,b -070	# s2.X running counter
mc1:
	# Read byte from s1
	lda ,b -076	# A = s1.T (word address, constant)
	copy sa dt	# T = s1.T
	lda ,b -071	# A = s1.X (running byte counter)
	copy sa dx	# X = s1.X
	lbyt		# A = *s1 byte
	copy sa dd	# D = *s1 byte (save)
	# Read byte from s2
	lda ,b -074	# A = s2.T (word address, constant)
	copy sa dt	# T = s2.T
	lda ,b -070	# A = s2.X (running byte counter)
	copy sa dx	# X = s2.X
	lbyt		# A = *s2 byte
	# Compare D (*s1) vs A (*s2)
	skp dd ueq sa	# skip if *s1 != *s2
	jmp mc2		# equal: decrement count and continue
	# Not equal: return *s1 - *s2
	rsub sa dd	# D = *s1 - *s2
	copy sd da	# A = *s1 - *s2
	exit		# return difference
mc2:
	# Bytes equal: advance both counters, decrement n
	lda ,b -071
	rinc da
	sta ,b -071	# s1.X++
	lda ,b -070
	rinc da
	sta ,b -070	# s2.X++
	lda ,b -072	# A = n
	aaa -1		# A = n - 1
	sta ,b -072	# save n
	jaz mc_eq	# if n == 0, all bytes equal
	jmp mc1		# compare next byte
mc_eq:
	saa 0		# A = 0 (equal)
	exit		# return 0
