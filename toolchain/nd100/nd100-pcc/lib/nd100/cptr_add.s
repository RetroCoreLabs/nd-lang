# cptr_add - add bytes to char pointer
#
# Called via:
#   jpl i [.word cptr_add ]
#
# On entry:
#   TX = char pointer (T = word base, X = byte index)
#        LBYT/SBYT address: word = T + X/2, byte = X & 1
#        Byte address = T*2 + X
#   A  = number of bytes to add
#   L  = return address
#
# On exit:
#   TX = adjusted char pointer
#
# Clobbers: A, D
#
# Algorithm: the amount A is a signed 16-bit int (C ptr + int).
#   A = 2*h + b with h = A >> 1 (arithmetic) and b = A & 1, so
#   new_T = T + h + ((X + b) >> 1), new_X = (X + b) & 1.
# X + b is 0..2, so no intermediate value can overflow; this is correct
# for negative amounts (q[-i]) and for amounts up to 32767.  The old
# code halved X + A with a logical shift, which gave a huge positive
# word offset for a negative amount.  It also avoids the T*2 overflow
# that occurs when T >= 0x8000 (upper half of address space, e.g.
# stack-relative char pointers).

	.text
	.globl cptr_add
cptr_add:
	copy sa dd		# D = add amount
	sha -1			# A = amount >> 1 (arithmetic) = h
	radd sa dt		# T = T + h
	saa 01			# A = 1
	rand sa dd		# D = amount & 1 = b
	radd sx dd		# D = X + b (0..2)
	copy sd da		# A = X + b
	sha -1			# A = (X + b) >> 1 (0 or 1)
	radd sa dt		# T = T + carry = new T
	saa 01			# A = 1
	rand sa dd		# D = (X + b) & 1 = byte select
	copy sd dx		# X = byte select
	exit			# return (PC = L)
