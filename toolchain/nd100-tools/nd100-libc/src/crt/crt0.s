# crt0 - C runtime startup for ND100
#
# Entry point for C programs. Sets up the initial stack frame
# and calls _main(). On return from main, halts the processor.
#
# Stack is placed at 0xFE00 (octal 0177000), below the shadow
# memory region (0xFF00-0xFFFF) which is reserved for MMU page
# tables and must not be used for program data.
#
# After setup:
#   B = 0xFDFE (initial frame pointer for main)
#   B-1 = 0 (NNN=0 for startup frame)
#   Calls _main via standard C calling convention
#   Halts on return from main

	.text
	.globl start
	.globl _main
start:
	# Initialize B to top of usable RAM, below shadow memory.
	# Shadow memory starts at 0xFF00 (octal 0177400).
	# B = 0xFE00 (octal 0177000): safe stack top.
	saa 0177	# A = 0x7F (127)
	sha zin 011	# A <<= 9, A = 0xFE00
	copy sa db	# B = 0xFE00
	# Set up a minimal frame for main.
	# Save dummy values at B-2, B-1 so cret has valid frame to restore.
	stz ,b -2	# MEM[B-2] = 0 (no previous frame)
	stz ,b -1	# MEM[B-1] = 0 (return addr: will come back here)
	aab -2		# B = B - 2 = 0xFDFE (initial frame pointer)
	# Store NNN=0 at B-1 for the startup frame.
	# csav reads [B-1] to compute callee frame placement.
	stz ,b -1	# MEM[B-1] = 0 (NNN for startup frame)
	# Call main
	copy sl da	# A = L (save link, overwritten by csav anyway)
	jpl i Lmain
	# main() returned, A = exit code
	halt
Lmain:	.word _main
