#
# t_ovgrp_base_multi4.s -- BASE for 4-group overlay test.
#
# References functions from overlay groups 1-4 to verify
# each group's thunks get the correct SAT immediate.
#
	.text
	.globl start
start:
	jpl	i [.word _ov1_func ]
	jpl	i [.word _ov2_func ]
	jpl	i [.word _ov3_func ]
	jpl	i [.word _ov4_func ]
	jpl	i [.word _ov4_func2 ]
	saa	0
	exit

	.globl _ovhndlr
_ovhndlr:
	exit

	.globl _base_helper
_base_helper:
	saa	0x55
	exit
