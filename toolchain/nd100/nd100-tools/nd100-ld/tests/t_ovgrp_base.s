#
# t_ovgrp_base.s -- BASE code for --overlay-group tests.
#
# Calls a function defined in an overlay group.  When linked with
# --overlay-group, the reference to _ov1_func must resolve to a THUNK
# in BASE text, not to the raw overlay VA.
#
	.text
	.globl start
start:
	jpl	i [.word _ov1_func ]
	jpl	i [.word _ov1_func2 ]
	saa	0
	exit

	# Fake _ovhndlr so the link resolves -- tests don't execute.
	.globl _ovhndlr
_ovhndlr:
	exit
