# crt0 - C runtime startup for ND100
#
# Entry point for C programs. Sets up the initial stack frame
# and calls _main(). On return from main, halts the processor.
#
# The linker or loader must set B to the initial stack base
# (top of available stack memory) before jumping to 'start'.
#
# After setup:
#   Establishes initial frame at B-2
#   Calls _main via standard C calling convention
#   Halts on return from main

	.text
	.globl start
	.globl _main
start:
	# Set up a minimal frame for main.
	# Save dummy values at B-2, B-1 so cret has valid frame to restore.
	stz ,b -2	# MEM[B-2] = 0 (no previous frame)
	stz ,b -1	# MEM[B-1] = 0 (return addr: will come back here)
	sab -2		# A = B - 2
	copy sa db	# B = B - 2 (initial frame pointer for main)
	# Call main
	copy sl da	# A = L (save link, overwritten by csav anyway)
	jpl i Lmain
	# main() returned, A = exit code
	wait
Lmain:	.word _main		# halt the processor
