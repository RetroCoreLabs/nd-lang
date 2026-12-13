# memcmp.s - Compare memory (split I/D safe)
#
# int memcmp(void *s1, void *s2, size_t n)
#
# Uses csav/cret frame to access args and scratch via B-indexed
# addressing. Byte-by-byte comparison using LBYT.
#
# On entry (csav convention):
#   B+2 = s1.T, B+3 = s1.X, B+4 = s2.T, B+5 = s2.X, B+6 = n
#
# Returns: difference in A (0 if equal, <0 or >0 if different)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _memcmp
	.globl csav
	.globl cret
_memcmp:
	ldt [.word 06 ]
	copy sl da
	jpl i [.word csav ]
	.word 06
	jmp mc_body
mc_body:
	# B-2=s1.X running  B-3=s2.X running  B-4=n remaining
	lda ,b 3
	sta ,b -2	# s1.X running
	lda ,b 5
	sta ,b -3	# s2.X running
	lda ,b 6
	sta ,b -4	# n remaining
	jaz mc_eq	# if n == 0, equal
mc1:
	# Read byte from s1
	lda ,b 2	# s1.T
	copy sa dt
	lda ,b -2	# s1.X running
	copy sa dx
	lbyt		# A = *s1
	copy sa dd	# D = *s1
	# Read byte from s2
	lda ,b 4	# s2.T
	copy sa dt
	lda ,b -3	# s2.X running
	copy sa dx
	lbyt		# A = *s2
	# Compare D (*s1) vs A (*s2)
	skp dd ueq sa	# skip if *s1 != *s2
	jmp mc2		# equal: continue
	# Not equal: return *s1 - *s2
	rsub sa dd	# D = *s1 - *s2
	copy sd da
	jmp i [.word cret ]
mc2:
	# Bytes equal: advance counters, decrement n
	lda ,b -2
	rinc da
	sta ,b -2	# s1.X++
	lda ,b -3
	rinc da
	sta ,b -3	# s2.X++
	lda ,b -4
	aaa -1
	sta ,b -4	# n--
	jaz mc_eq
	jmp mc1
mc_eq:
	saa 0		# A = 0
	jmp i [.word cret ]
