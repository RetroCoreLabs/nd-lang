#
# t_ovgrp_multi_obj_base.s -- BASE for multi-obj overlay test.
#
# Calls functions from both overlay .o files to verify that thunk
# sovalue matches the actual position in the overlay blob.
#
	.text
	.globl start
start:
	jpl	i [.word _ov1_alpha ]
	jpl	i [.word _ov1_beta_early ]
	jpl	i [.word _ov1_beta ]
	saa	0
	exit

	.globl _ovhndlr
_ovhndlr:
	exit
