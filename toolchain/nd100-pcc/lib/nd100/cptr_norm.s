# cptr_norm - normalize two byte pointers for comparison
#
# Called via:
#   jpl i [.word cptr_norm ]
#
# On entry:
#   AD = byte pointer 1 (A = word addr, D = byte offset)
#   TX = byte pointer 2 (T = word addr, X = byte offset)
#   L  = return address
#
# On exit:
#   AD = normalized byte pointer 1 (D is 0 or 1)
#   TX = normalized byte pointer 2 (X is 0 or 1)
#
# Algorithm:
#   For each pointer (W, B): new_W = W + (B >> 1), new_B = B & 1
#   This avoids W*2 which overflows 16 bits for high addresses.
#
# Uses scratch: ,b -62, ,b -61, ,b -60
# Clobbers: A, D, T, X (all updated to normalized values)

	.text
	.globl cptr_norm
cptr_norm:
	sta ,b -62		# save word addr 1 (A)
	std ,b -61		# save byte offset 1 (D)
	# Normalize TX: T' = T + X/2, X' = X & 1
	copy sx da		# A = X
	sha -1			# A = X >> 1
	radd st da		# A = T + X/2
	copy sa dt		# T = normalized T
	saa 01			# A = 1
	rand sx da		# A = X & 1
	copy sa dx		# X = normalized X
	# Normalize AD: A' = saved_A + saved_D/2, D' = saved_D & 1
	ldd ,b -61		# D = original byte offset 1
	saa 01			# A = 1
	rand sd da		# A = D & 1 = new byte offset 1
	sta ,b -60		# save new byte offset 1
	lda ,b -61		# A = original byte offset 1
	sha -1			# A = byte_offset_1 / 2
	ldd ,b -62		# D = original word addr 1
	radd sd da		# A = word_addr_1 + byte_offset_1/2 = new A
	ldd ,b -60		# D = normalized byte offset 1
	exit			# return (PC = L)
