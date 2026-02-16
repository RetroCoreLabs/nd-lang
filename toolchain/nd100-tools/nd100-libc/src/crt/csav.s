# csav - C function prologue for ND100
#
# Called via:
#   copy sl da            # save caller's return addr in A
#   jpl i [.word csav ]   # L = addr of .word NNN, jump here
#   .word NNN             # frame size (locals + max outgoing args)
#
# On entry:
#   A = caller's return address (where to go when function returns)
#   L = address of the .word NNN (frame size parameter)
#   B = caller's frame pointer (old B)
#
# Stack frame layout (after csav completes):
#   B+N:  argN-1 (placed by caller before jpl)
#   ...
#   B+3:  arg1
#   B+2:  arg0
#   B+1:  saved return address
#   B+0:  saved old B (previous frame pointer)
#   B-1:  local 0
#   B-2:  local 1
#   ...
#   B-NNN: last local / outgoing args area
#
# new_B = old_B - NNN - 2
#
# Registers clobbered: D, T, X (all caller-saved)

	.text
	.globl csav
csav:
	copy sa dd	# D = return address (save A)
	copy sl dx	# X = L (address of .word NNN)
	lda ,x 0	# A = MEM[L] = NNN (frame size)
	rinc da		# A = NNN + 1
	rinc da		# A = NNN + 2
	copy sa dt	# T = NNN + 2
	copy sb da	# A = old B
	rsub st da	# A = old_B - (NNN + 2) = new_B
	copy sa dx	# X = new_B
	copy sb da	# A = old B (for saving)
	sta ,x 0	# MEM[new_B + 0] = old B
	copy sd da	# A = return address
	sta ,x 1	# MEM[new_B + 1] = return address
	copy sx db	# B = new_B (set new frame pointer)
	# Jump to L+1 (skip over .word NNN, continue execution)
	copy sl da	# A = L
	rinc da		# A = L + 1
	copy sa dl	# L = L + 1
	exit		# PC = L (jump to first instruction after .word)
