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
#   Both can now be compared word-by-word via twolcomp
#
# Uses scratch: ,b -62 (one word in caller's outgoing arg area)
# Clobbers: A, D, T, X (all updated to normalized values)

	.text
	.globl cptr_norm
cptr_norm:
	sta ,b -62		# save A (word addr 1)
	# Normalize TX: T' = (T*2+X)/2, X' = (T*2+X)&1
	copy st da		# A = T
	sha zin 1		# A = T*2
	radd sx da		# A = T*2 + X = byte addr 2
	copy sa dx		# X = byte addr 2
	sha zin -1		# A = byte addr >> 1
	copy sa dt		# T = normalized word addr
	saa 01			# A = 1
	rand sx da		# A = byte addr & 1
	copy sa dx		# X = normalized byte offset
	# Normalize AD: D still has original byte offset 1
	lda ,b -62		# A = original word addr 1
	sha zin 1		# A = A*2
	radd sd da		# A = A*2 + D = byte addr 1
	copy sa dd		# D = byte addr 1
	sha zin -1		# A = byte addr >> 1
	sta ,b -62		# save normalized A
	saa 01			# A = 1
	rand sd da		# A = byte addr & 1
	copy sa dd		# D = normalized byte offset
	lda ,b -62		# A = normalized word addr
	exit			# return to caller
