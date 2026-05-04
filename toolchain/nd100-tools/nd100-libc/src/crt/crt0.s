# crt0 - C runtime startup for ND100
#
# Entry point for C programs. Sets up the initial stack frame
# and calls _main(). On return from main, calls exit() to flush
# stdio buffers before terminating.
#
# Stack is placed at 0xFE00 (octal 0177000), below the shadow
# memory region (0xFF00-0xFFFF) which is reserved for MMU page
# tables and must not be used for program data.
#
# Split I/D safe: uses _start2() helper compiled by PCC which
# gets a csav prologue, making all [.word] refs work with PTM=1.
# For non-split (0407), _start2 works identically.
#
# After setup:
#   B = 0xFDFE (initial frame pointer)
#   B-1 = 62 (NNN for startup frame)
#   Calls _start2(initial_b) which calls exit(main(argc, argv, 0))
	.text
	.globl start
	.globl _start2
start:
	# Save initial B (kernel passes argc/argv here).
	copy sb dt		# T = initial B (saved for _start2)
	# Initialize B to top of usable RAM, below shadow memory.
	# Shadow memory starts at 0xFF00 (octal 0177400).
	# B = 0xFE00 (octal 0177000): safe stack top.
	saa 0177		# A = 0x7F (127)
	sha zin 011		# A <<= 9, A = 0xFE00
	copy sa db		# B = 0xFE00
	# Zero BSS (_edata.._end). K&R C requires uninitialized
	# globals to start at 0. Without this, _stacklim in csav
	# contains garbage and the stack overflow check halts.
	lda [.word _edata]
	copy sa dx		# X = cursor (start of BSS)
	lda [.word _end]
	copy sa dt		# T = end of BSS
Lbss:
	skp dx mlst st		# X < T?
	jmp Lbss_done		# done
	stz ,x 0		# zero word
	rinc dx
	jmp Lbss
Lbss_done:
	# Set up a minimal frame for _start2.
	stz ,b -2		# MEM[B-2] = 0 (no previous frame)
	stz ,b -1		# MEM[B-1] = 0 (return addr)
	aab -2			# B = B - 2 = 0xFDFE (initial frame)
	# Store NNN=62 at B-1 for the startup frame.
	# csav reads [B-1] to compute callee frame placement.
	saa 076			# A = 62 (minimum NNN)
	sta ,b -1		# MEM[B-1] = 62
	# Pass initial B as arg to _start2.
	copy st da		# A = initial B
	sta ,b -077		# arg 0 = initial_b at B[-(NNN+1)]
	# Call _start2(initial_b).
	# _start2 is PCC-compiled, gets csav prologue (split I/D safe).
	copy sl da		# save L
	jpl i Lstart2
	# _start2 calls exit() which does not return.
	halt
Lstart2: .word _start2
