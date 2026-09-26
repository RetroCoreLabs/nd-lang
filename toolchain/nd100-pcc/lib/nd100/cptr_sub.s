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
# Algorithm: the amount A is a signed 16-bit int (C ptr - int).
#   A = 2*h + b with h = A >> 1 (arithmetic) and b = A & 1, so
#   new_T = T - h + ((X - b) >> 1), new_X = (X - b) & 1.
# X - b is -1..1, so no intermediate value can overflow; the old
# delta = X - A overflowed for A = -32768.  Arithmetic right shifts
# keep negative values correct.  It also avoids the T*2 overflow that
# occurs when T >= 0x8000 (upper half of address space, e.g.
# stack-relative char pointers).

	.text
	.globl cptr_sub
cptr_sub:
	copy sa dd		# D = subtract amount
	sha -1			# A = amount >> 1 (arithmetic) = h
	rsub sa dt		# T = T - h
	saa 01			# A = 1
	rand sa dd		# D = amount & 1 = b
	copy sx da		# A = X
	rsub sd da		# A = X - b (-1..1)
	copy sa dd		# D = X - b (save for & 1)
	sha -1			# A = (X - b) >> 1 (arithmetic: -1 or 0)
	radd sa dt		# T = T + borrow = new T
	saa 01			# A = 1
	rand sa dd		# D = (X - b) & 1 = byte select
	copy sd dx		# X = byte select
	exit			# return (PC = L)
