# __lrsh - long (32-bit) arithmetic right shift by variable amount
#
# Called via:
#   jpl i [.word __lrsh ]
#
# On entry:
#   AD = value (signed, A=MSW, D=LSW)
#   T  = shift count
#   L  = return address
#
# On exit:
#   AD = value >> count (sign-preserving)
#
# Clobbers: T

	.text
	.globl __lrsh
__lrsh:
__lrsh_loop:
	skp dt ueq 0		# if count != 0, skip (continue)
	  exit			# count == 0, done
	sad -1			# AD >>= 1 (arithmetic, sign extends)
	rdcr dt			# count--
	jmp __lrsh_loop
