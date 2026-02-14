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

	.text
	.globl cptr_sub
cptr_sub:
	copy sa dd		# D = subtract amount
	copy st da		# A = T (word base)
	sha zin 1		# A = T * 2
	radd sx da		# A = T*2 + X = byte address
	rsub sd da		# A = byte_addr - D = new byte address
	copy sa dd		# D = new byte address (save)
	sha zin -1		# A = new_byte_addr >> 1 = new word addr
	copy sa dt		# T = new word address
	saa 01			# A = 1
	rand sa dd		# D = new_byte_addr & 1 = byte select
	copy sd dx		# X = byte select
	exit			# return (PC = L)
