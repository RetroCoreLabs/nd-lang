#
# t_ovgrp_no_ovhndlr_base.s -- BASE without _ovhndlr.
#
# Used to test that the linker emits a clear error when
# _ovhndlr is missing from BASE.
#
	.text
	.globl start
start:
	jpl	i [.word _ov1_func ]
	exit
