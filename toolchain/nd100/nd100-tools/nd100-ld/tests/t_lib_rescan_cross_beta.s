# t_lib_rescan_cross_beta.s - archive member for cross-archive rescan
# Defines _beta (in libb), references _gamma (in liba)
	.text
	.globl _beta
	.globl _gamma
_beta:
	jmp [.word _gamma]
	halt
