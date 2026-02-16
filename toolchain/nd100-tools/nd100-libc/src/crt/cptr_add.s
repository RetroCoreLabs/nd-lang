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
# Algorithm: delta = X + A; new_T = T + delta/2; new_X = delta & 1
# This avoids the T*2 overflow that occurs when T >= 0x8000 (upper
# half of address space, e.g. stack-relative char pointers).

	.text
	.globl cptr_add
cptr_add:
	copy sa dd		# D = add amount
	copy sx da		# A = X (byte index)
	radd sd da		# A = X + D = delta (always >= 0)
	copy sa dd		# D = delta (save for & 1)
	sha zin -1		# A = delta / 2 (logical shift ok, delta >= 0)
	radd st da		# A = T + delta / 2 = new T
	copy sa dt		# T = new word address
	saa 01			# A = 1
	rand sa dd		# D = delta & 1 = byte select
	copy sd dx		# X = byte select
	exit			# return (PC = L)
