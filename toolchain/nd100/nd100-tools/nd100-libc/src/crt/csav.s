# csav - C function prologue for ND100 (variable frame size)
#
# Called via:
#   ldt [.word NNN ]      # NNN via P-relative (I-space safe)
#   copy sl da            # save caller's return addr in A
#   jpl i [.word csav ]   # L = addr of .word NNN, jump here
#   .word NNN             # callee's frame size (kept for compat)
#
# On entry:
#   T = callee's NNN (frame size, loaded by prologue via P-relative)
#   A = caller's return address (where to go when function returns)
#   L = address of the .word NNN (after JPL)
#   B = caller's frame pointer (old B)
#
# Stack frame layout (after csav completes):
#   B+N:  argN-1 (placed by caller before jpl)
#   ...
#   B+3:  arg1
#   B+2:  arg0
#   B+1:  saved return address
#   B+0:  saved old B (previous frame pointer)
#   B-1:  callee NNN (frame size, stored by csav)
#   B-2:  local 0
#   B-3:  local 1
#   ...
#   B-(NNN+1): last local / outgoing args area
#
# Frame placement uses CALLER's NNN stored at [old_B - 1]:
#   callee_B = old_B - caller_NNN - 3
#
# This ensures callee_B + 2 = old_B - caller_NNN - 1,
# which is where the caller stored outgoing args.
#
# Registers clobbered: D, T, X (all caller-saved)

	.text
	.globl csav
	.globl _stacklim
csav:
	copy sa dd	# D = return address (save A)
	# T = callee_NNN (loaded by prologue via P-relative,
	# I-space safe for split I/D with PTM=1)
	lda ,b -1	# A = caller_NNN (from caller's B-1)
	rinc da		# A = caller_NNN + 1
	rinc da		# A = caller_NNN + 2
	rinc da		# A = caller_NNN + 3
	copy sb dx	# X = old_B
	rsub sa dx	# X = old_B - (caller_NNN + 3) = callee_B
	# Stack limit check: if callee_B < _stacklim, overflow
	jmp csav_chk
Kcsav_lim:	.word _stacklim
csav_chk:
	lda i Kcsav_lim	# A = [_stacklim] (limit value)
	skp dx mgre sa	# skip if X >= A (unsigned: B above limit)
	jmp csav_ovfl	# B below limit -> stack overflow
	# Normal path continues
	copy sb da	# A = old_B
	sta ,x 0	# callee_B[0] = old_B (save frame pointer)
	copy sd da	# A = return address
	sta ,x 1	# callee_B[1] = return address
	copy st da	# A = callee_NNN
	sta ,x -1	# callee_B[-1] = callee_NNN (frame size)
	copy sx db	# B = callee_B (set new frame pointer)
	# Skip over .word NNN: jump to L+1
	copy sl da	# A = L
	rinc da		# A = L + 1
	copy sa dl	# L = L + 1
	exit		# PC = L (continue after .word)
csav_ovfl:
	# Stack overflow: halt immediately.
	# Registers at halt: X = callee_B (faulting frame),
	# D = return address, B = caller's frame.
	halt
