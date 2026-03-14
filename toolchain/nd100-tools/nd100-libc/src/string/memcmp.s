# memcmp.s - Compare memory (leaf, hand-optimized)
#
# int memcmp(void *s1, void *s2, size_t n)
#
# Leaf function using LBYT for byte-by-byte comparison.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (s1): s1.T at arg_base+0, s1.X at arg_base+1
#   arg1 (s2): s2.T at arg_base+2, s2.X at arg_base+3
#   arg2 (n):  size_t (byte count) at arg_base+4
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns: difference in A register (0 if equal, <0 or >0 if different)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memcmp
_memcmp:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load all args to .data scratch
	lda ,x 0	# s1.T
	sta i Lcm_s1T
	lda ,x 1	# s1.X
	sta i Lcm_s1X
	lda ,x 2	# s2.T
	sta i Lcm_s2T
	lda ,x 3	# s2.X
	sta i Lcm_s2X
	lda ,x 4	# n
	sta i Lcm_n
	jaz mc_eq	# if n == 0, equal
mc1:
	# Read byte from s1
	lda i Lcm_s1T
	copy sa dt	# T = s1.T
	lda i Lcm_s1X
	copy sa dx	# X = s1.X
	lbyt		# A = *s1 byte
	copy sa dd	# D = *s1 byte (save)
	# Read byte from s2
	lda i Lcm_s2T
	copy sa dt	# T = s2.T
	lda i Lcm_s2X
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
	lda i Lcm_s1X
	rinc da
	sta i Lcm_s1X	# s1.X++
	lda i Lcm_s2X
	rinc da
	sta i Lcm_s2X	# s2.X++
	lda i Lcm_n
	aaa -1		# A = n - 1
	sta i Lcm_n	# save n
	jaz mc_eq	# if n == 0, all bytes equal
	jmp mc1		# compare next byte
mc_eq:
	saa 0		# A = 0 (equal)
	exit		# return 0

Lcm_s1T: .word cm_s1T
Lcm_s1X: .word cm_s1X
Lcm_s2T: .word cm_s2T
Lcm_s2X: .word cm_s2X
Lcm_n:   .word cm_n

	.data
cm_s1T:	.word 0
cm_s1X:	.word 0
cm_s2T:	.word 0
cm_s2X:	.word 0
cm_n:	.word 0
