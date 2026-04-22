#
# t_ovgrp_multi_obj_b_ext.s -- second .o in OV1 with external ref.
#
# _ov1_beta calls _ov1_alpha (UNDEXT -> thunk).  This tests that
# relocation of the overlay text doesn't corrupt the blob alignment.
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
	jpl	i [.word _ov1_alpha ]
	saa	0x32
	exit
