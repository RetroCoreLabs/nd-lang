#
# t_ovgrp_multi_obj_a.s -- first .o in OV1, defines _ov1_alpha.
#
# 10 words of text to create a measurable offset for the next .o.
#
	.text
	.globl _ov1_alpha
_ov1_alpha:
	saa	0x11
	saa	0x12
	saa	0x13
	saa	0x14
	saa	0x15
	saa	0x16
	saa	0x17
	saa	0x18
	saa	0x19
	exit
