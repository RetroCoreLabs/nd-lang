# __ursh - logical right shift by variable amount
#
# Called via:
#   jpl i [.word __ursh ]
#
# On entry:
#   A = value to shift (unsigned)
#   T = shift count
#   L = return address
#
# On exit:
#   A = value >> count (zero fill)
#
# Clobbers: D, T

	.text
	.globl __ursh
__ursh:
	copy sa dd		# D = value (save)
__ursh_test:
	copy st da		# A = count
	jaz __ursh_done		# if count == 0, done
	rdcr da			# A = count - 1
	copy sa dt		# T = count - 1
	copy sd da		# A = value (restore)
	sha zin -1		# A >>= 1 (logical, zero fill)
	copy sa dd		# D = shifted value (save)
	jmp __ursh_test
__ursh_done:
	copy sd da		# A = value (final result)
	exit			# return (PC = L)
