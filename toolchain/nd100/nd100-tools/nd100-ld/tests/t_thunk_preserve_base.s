#
# t_thunk_preserve_base.s -- BASE with leaf assembly functions.
#
# Simulates a kernel BASE with leaf functions (no csav/cret).
# These functions must NOT be overwritten by thunk generation.
# The first word of each function is a known signature that the
# test can verify in the output.
#
	.text
	.globl start
start:
	jpl	i [.word _leaf_spl0 ]
	jpl	i [.word _leaf_spl7 ]
	jpl	i [.word _ov1_func ]
	jpl	i [.word _ov2_func ]
	saa	0
	exit

	.globl _ovhndlr
_ovhndlr:
	exit

	# Leaf function 1: signature word = 0150007 (tra pie)
	.globl _leaf_spl0
_leaf_spl0:
	.word	0150007		# tra pie -- unique signature
	.word	0146156		# copy sa dt
	exit

	# Leaf function 2: signature word = 0150003 (tra *+3)
	.globl _leaf_spl7
_leaf_spl7:
	.word	0150003		# tra *+3 -- different signature
	.word	0150007		# tra pie
	exit

	# A non-leaf C-style function for contrast
	.globl _base_cfunc
_base_cfunc:
	.word	0044764		# LDA ,B -14 (csav prologue signature)
	.word	0140005		# STD instruction
	exit
