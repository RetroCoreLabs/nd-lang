# cret - C function epilogue for ND100
#
# Called via:
#   jmp i [.word cret ]
#
# On entry:
#   A = return value (int, pointer; undefined for void functions)
#   B = current frame pointer
#   MEM[B+0] = saved old B (caller's frame pointer)
#   MEM[B+1] = saved return address (where to resume in caller)
#
# Must preserve A (return value) while restoring frame.
#
# Registers clobbered: T (caller-saved, OK to use as scratch)

	.text
	.globl cret
cret:
	copy sa dt	# T = return value (save A)
	lda ,b 1	# A = saved return address
	copy sa dl	# L = return address
	lda ,b 0	# A = saved old B
	copy sa db	# B = old B (restore caller's frame pointer)
	copy st da	# A = return value (restore)
	exit		# PC = L (return to caller)
