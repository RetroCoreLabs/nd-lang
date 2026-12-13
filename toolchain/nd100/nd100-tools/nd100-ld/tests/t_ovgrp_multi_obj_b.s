#
# t_ovgrp_multi_obj_b.s -- second .o in OV1, defines _ov1_beta.
#
# _ov1_beta is the LAST function in the SECOND .o file.
# This tests that sovalue = OVBASE + first_obj_text + offset_in_this_obj
# matches the actual byte position in the overlay blob.
#
	.text
	.globl _ov1_beta_early
_ov1_beta_early:
	saa	0x21
	saa	0x22
	saa	0x23
	exit

	.globl _ov1_beta
_ov1_beta:
	saa	0x31
	saa	0x32
	exit
