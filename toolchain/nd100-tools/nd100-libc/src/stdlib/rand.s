# rand.s - Pseudo-random number generator (split I/D safe)
#
# int rand(void)
# void srand(unsigned int seed)
#
# xorshift16 PRNG. Period 65535.
# Uses csav/cret for split I/D compatibility.
# _seed is a persistent global in .data, accessed via indirect
# literal pool (same pattern PCC generates for global variables).
#
# rand returns: random value (0-32767) in A register
# srand returns: void
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- rand ---

	.globl _rand
	.globl csav
	.globl cret
_rand:
	ldt [.word 02 ]
	copy sl da
	jpl i [.word csav ]
	.word 02
	jmp rnd_body
rnd_body:
	lda i [.word _seed]	# A = _seed
	# xorshift16: seed ^= seed << 7
	copy sa dd	# D = seed
	sha zin 07	# A <<= 7
	rexo sd da	# A = seed ^ (seed << 7)
	# seed ^= seed >> 9
	copy sa dd
	sha zin -011	# A >>= 9
	rexo sd da	# A = seed ^ (seed >> 9)
	# seed ^= seed << 8
	copy sa dd
	sha zin 010	# A <<= 8
	rexo sd da	# A = seed ^ (seed << 8)
	# Store back and mask to 0-32767
	sta i [.word _seed]	# _seed = A
	copy sa dd	# D = seed (save)
	lda Lmask	# A = 0x7FFF
	copy sa dt	# T = 0x7FFF
	copy sd da	# A = seed (restore)
	rand st da	# A = A & 0x7FFF
	jmp i [.word cret ]

	# --- srand ---

	.globl _srand
_srand:
	ldt [.word 02 ]
	copy sl da
	jpl i [.word csav ]
	.word 02
	jmp srd_body
srd_body:
	lda ,b 2	# seed argument
	jaz srd1	# if seed == 0, use 1 instead
	sta i [.word _seed]
	jmp i [.word cret ]
srd1:
	saa 01		# A = 1 (avoid zero seed)
	sta i [.word _seed]
	jmp i [.word cret ]

Lmask:	.word 077777

	.data
	.globl _seed
_seed:	.word 1
