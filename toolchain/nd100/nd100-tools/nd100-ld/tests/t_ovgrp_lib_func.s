#
# t_ovgrp_lib_func.s -- library member for overlay library test.
#
# Defines _lib_ov_func, intended to be archived and then linked
# via -l within an --overlay-group context.
#
	.text
	.globl _lib_ov_func
_lib_ov_func:
	saa	0x77
	exit
