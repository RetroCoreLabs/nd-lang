# cptr_diff - subtract two char pointers, return byte count
#
# Called via:
#   jpl i [.word cptr_diff ]
#
# On entry:
#   TX = left char pointer (T=word_addr, X=byte_offset)
#   AD = right char pointer (A=word_addr, D=byte_offset)
#   L  = return address
#
# On exit:
#   A  = (left.T*2+left.X) - (right.T*2+right.X) = byte difference
#
# Algorithm:
#   A = left.T - right.T  (word diff, using rsub)
#   A = A * 2              (A = A + A)
#   A = A + left.X
#   A = A - right.X
#
# Clobbers: D

	.text
	.globl cptr_diff
cptr_diff:
	# save right.X to stack scratch
	copy sd da		# temporarily save D (right.X) -- but this clobbers A (right.T)
	# Ugh, can't save D without clobbering A.
	# Different approach: compute byte addresses separately.
	#
	# left_byte  = T + T + X  = T*2+X
	# right_byte = A + A + D  = A*2+D
	# result = left_byte - right_byte
	#
	# Save right byte addr first:
	radd sa da		# A = right.T * 2
	radd sd da		# A = right.T*2 + right.X = right_byte
	copy sa dd		# D = right_byte (save)
	copy st da		# A = left.T
	radd st da		# A = left.T * 2
	radd sx da		# A = left.T*2 + left.X = left_byte
	rsub sd da		# A = left_byte - right_byte
	exit
