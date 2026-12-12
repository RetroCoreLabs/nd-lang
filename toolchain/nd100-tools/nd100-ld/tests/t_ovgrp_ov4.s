#
# t_ovgrp_ov4.s -- overlay-group 4 functions.
#
# Two TEXT|EXT functions for multi-group SAT verification.
# Used to confirm SAT 4 is emitted for overlay group 4.
#
	.text
	.globl _ov4_func
_ov4_func:
	saa	0x51
	exit

	.globl _ov4_func2
_ov4_func2:
	saa	0x52
	exit
