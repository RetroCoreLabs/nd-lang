#
# t_ovgrp_lib_base.s -- BASE for library-in-overlay test.
#
# References _lib_ov_func which is in a library archive linked
# under --overlay-group 1.
#
	.text
	.globl start
start:
	jpl	i [.word _lib_ov_func ]
	saa	0
	exit

	.globl _ovhndlr
_ovhndlr:
	exit
