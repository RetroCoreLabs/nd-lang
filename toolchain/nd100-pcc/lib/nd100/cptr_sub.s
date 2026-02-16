# cptr_sub - subtract bytes from char pointer
#
# Called via:
#   jpl i [.word cptr_sub ]
#
# On entry:
#   TX = char pointer (T = word base, X = byte index)
#        LBYT/SBYT address: word = T + X/2, byte = X & 1
#        Byte address = T*2 + X
#   A  = number of bytes to subtract
#   L  = return address
#
# On exit:
#   TX = adjusted char pointer
#
# Clobbers: A, D
#
# Algorithm: delta = X - A; new_T = T + floor(delta/2); new_X = delta & 1
# Uses arithmetic right shift to handle negative delta correctly.
# This avoids the T*2 overflow that occurs when T >= 0x8000 (upper
# half of address space, e.g. stack-relative char pointers).

	.text
	.globl cptr_sub
cptr_sub:
	copy sa dd		# D = subtract amount
	copy sx da		# A = X (byte index)
	rsub sd da		# A = X - D = delta (signed)
	copy sa dd		# D = delta (save for & 1)
	sha -1			# A = floor(delta / 2) arithmetic right shift
	radd st da		# A = T + floor(delta / 2) = new T
	copy sa dt		# T = new word address
	saa 01			# A = 1
	rand sa dd		# D = delta & 1 = byte select
	copy sd dx		# X = byte select
	exit			# return (PC = L)
