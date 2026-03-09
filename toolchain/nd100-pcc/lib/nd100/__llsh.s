# __llsh - long (32-bit) left shift by variable amount
#
# Called via:
#   jpl i [.word __llsh ]
#
# On entry:
#   AD = value (A=MSW, D=LSW)
#   T  = shift count
#   L  = return address
#
# On exit:
#   AD = value << count
#
# Clobbers: T

	.text
	.globl __llsh
__llsh:
__llsh_loop:
	skp dt ueq 0		# if count != 0, skip (continue)
	  exit			# count == 0, done
	sad zin 1		# AD <<= 1
	rdcr dt			# count--
	jmp __llsh_loop
