# __lursh - long (32-bit) logical right shift by variable amount
#
# Called via:
#   jpl i [.word __lursh ]
#
# On entry:
#   AD = value (unsigned, A=MSW, D=LSW)
#   T  = shift count
#   L  = return address
#
# On exit:
#   AD = value >> count (zero fill)
#
# Clobbers: T

	.text
	.globl __lursh
__lursh:
__lursh_loop:
	skp dt ueq 0		# if count != 0, skip (continue)
	  exit			# count == 0, done
	sad zin -1		# AD >>= 1 (logical, zero fill)
	rdcr dt			# count--
	jmp __lursh_loop
