# __rsh - arithmetic right shift by variable amount
#
# Called via:
#   jpl i [.word __rsh ]
#
# On entry:
#   A = value to shift (signed)
#   T = shift count
#   L = return address
#
# On exit:
#   A = value >> count (sign-preserving)
#
# Clobbers: D, T

	.text
	.globl __rsh
__rsh:
	copy sa dd		# D = value (save)
__rsh_test:
	copy st da		# A = count
	jaz __rsh_done		# if count == 0, done
	rdcr da			# A = count - 1
	copy sa dt		# T = count - 1
	copy sd da		# A = value (restore)
	sha -1			# A >>= 1 (arithmetic, sign preserved)
	copy sa dd		# D = shifted value (save)
	jmp __rsh_test
__rsh_done:
	copy sd da		# A = value (final result)
	exit			# return (PC = L)
