#
# t_ovgrp_data_base.s -- BASE for data-sharing overlay test.
#
	.text
	.globl start
start:
	jpl	i [.word _ov_with_data ]
	saa	0
	exit

	.globl _ovhndlr
_ovhndlr:
	exit

	.data
	.globl _base_data_val
_base_data_val:
	.word	0xABCD
