# rand.s - Pseudo-random number generator (hand-optimized)
#
# int rand(void)
# void srand(unsigned int seed)
#
# xorshift16 PRNG. Period 65535.
# rand is a leaf function (no args). srand is a leaf function (1 arg).
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   srand: arg0 (seed) at arg_base+0
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# rand returns: random value (0-32767) in A register
# srand returns: void
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- rand ---

	.globl _rand
_rand:
	lda i Lseed	# A = _seed (load from data)
	# xorshift16: seed ^= seed << 7
	copy sa dd	# D = seed
	sha zin 07	# A <<= 7
	rexo sd da	# A = seed ^ (seed << 7)
	# seed ^= seed >> 9
	copy sa dd	# D = new seed
	sha zin -011	# A >>= 9
	rexo sd da	# A = seed ^ (seed >> 9)
	# seed ^= seed << 8
	copy sa dd	# D = new seed
	sha zin 010	# A <<= 8
	rexo sd da	# A = seed ^ (seed << 8)
	# Store back and mask to 0-32767
	sta i Lseed	# _seed = A
	copy sa dd	# D = seed (save)
	lda Lmask	# A = 0x7FFF (from constant)
	copy sa dt	# T = 0x7FFF
	copy sd da	# A = seed (restore)
	rand st da	# A = A & 0x7FFF
	exit		# return random value in A

	# --- srand ---

	.globl _srand
_srand:
	# Dynamic arg access
	lda ,b -1	# A = NNN
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	lda ,x 0	# A = seed argument
	jaz srd1	# if seed == 0, use 1 instead
	sta i Lseed	# _seed = seed
	exit
srd1:
	saa 01		# A = 1 (avoid zero seed)
	sta i Lseed	# _seed = 1
	exit

Lseed:	.word _seed
Lmask:	.word 077777

	.data
	.globl _seed
_seed:	.word 1
