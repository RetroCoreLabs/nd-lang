# t_lib_rescan_cross_alpha.s - archive member for cross-archive rescan
# Defines _alpha (in liba), references _beta (in libb)
	.text
	.globl _alpha
	.globl _beta
_alpha:
	jmp [.word _beta]
	halt
