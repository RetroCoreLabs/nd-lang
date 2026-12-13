#
# t_ovgrp_ov3.s -- overlay-group 3 function.
#
# Single TEXT|EXT function for multi-group SAT verification.
# Used to confirm SAT 3 is emitted for overlay group 3.
#
	.text
	.globl _ov3_func
_ov3_func:
	saa	0x44
	saa	0x45
	exit
