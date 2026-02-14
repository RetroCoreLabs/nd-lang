# __lsh - left shift by variable amount
#
# Called via:
#   jpl i [.word __lsh ]
#
# On entry:
#   A = value to shift
#   T = shift count
#   L = return address
#
# On exit:
#   A = value << count
#
# Clobbers: D, T

	.text
	.globl __lsh
__lsh:
	copy sa dd		# D = value (save)
__lsh_test:
	copy st da		# A = count
	jaz __lsh_done		# if count == 0, done
	rdcr da			# A = count - 1
	copy sa dt		# T = count - 1
	copy sd da		# A = value (restore)
	sha zin 1		# A <<= 1
	copy sa dd		# D = shifted value (save)
	jmp __lsh_test
__lsh_done:
	copy sd da		# A = value (final result)
	exit			# return (PC = L)
