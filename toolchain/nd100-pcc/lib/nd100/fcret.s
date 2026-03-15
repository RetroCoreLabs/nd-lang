# fcret - C function epilogue for FP-returning functions on ND100
#
# Same as cret but preserves TAD (FP return value).
# Uses X as scratch (X is not part of TAD).
# char* returns use TX, so they must NOT use fcret.
#
# Called via:
#   jmp i [.word fcret ]

	.text
	.globl fcret
fcret:
	copy sa dx	# X = A (save)
	lda ,b 1	# A = saved return address
	copy sa dl	# L = return address
	lda ,b 0	# A = saved old B
	copy sa db	# B = old B (restore caller frame)
	copy sx da	# A = return value (restore from X)
	exit		# PC = L (return to caller)
