# toupper.s - Case conversion (leaf, hand-optimized)
#
# int toupper(int c)
# int tolower(int c)
#
# Leaf functions. Uses dynamic arg access.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   arg0 (c): at arg_base+0
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# Returns: converted character in A register
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- toupper ---
	# If c is 'a'-'z' (0141-0172), subtract 040 to get 'A'-'Z'

	.globl _toupper
_toupper:
	# Dynamic arg access
	lda ,b -1	# A = NNN
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	lda ,x 0	# A = c
	copy sa dd	# D = c (save)
	# Check c >= 'a' (0141)
	sat 0141	# T = 'a'
	skp da mgre st	# skip if A >= T (unsigned: c >= 'a')
	jmp tu_ret	# c < 'a', return unchanged
	# Check c <= 'z' (0172)
	sat 0172	# T = 'z'
	skp dt mgre sa	# skip if T >= A (unsigned: 'z' >= c)
	jmp tu_ret	# c > 'z', return unchanged
	# In range: convert to uppercase
	copy sd da	# A = c (original)
	aaa -040	# A = c - 32 (convert to uppercase)
	exit
tu_ret:
	copy sd da	# A = c (unchanged)
	exit

	# --- tolower ---
	# If c is 'A'-'Z' (0101-0132), add 040 to get 'a'-'z'

	.globl _tolower
_tolower:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	lda ,x 0	# A = c
	copy sa dd	# D = c (save)
	# Check c >= 'A' (0101)
	sat 0101	# T = 'A'
	skp da mgre st	# skip if A >= T (unsigned: c >= 'A')
	jmp tl_ret	# c < 'A', return unchanged
	# Check c <= 'Z' (0132)
	sat 0132	# T = 'Z'
	skp dt mgre sa	# skip if T >= A (unsigned: 'Z' >= c)
	jmp tl_ret	# c > 'Z', return unchanged
	# In range: convert to lowercase
	copy sd da	# A = c (original)
	aaa 040		# A = c + 32 (convert to lowercase)
	exit
tl_ret:
	copy sd da	# A = c (unchanged)
	exit
