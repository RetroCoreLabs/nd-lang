#
# t_ovgrp_ov1.s -- overlay-group 1 functions.
#
# Two TEXT|EXT functions that will be placed at VA 050000+ by
# --overlay-group 1.  Each gets a thunk auto-generated in BASE.
# The second function also calls the first (intra-overlay call);
# that call must ALSO go through the thunk, matching PDP-11 ld -Z
# semantics where every overlay call is mediated by a BASE thunk.
#
	.text
	.globl _ov1_func
_ov1_func:
	saa	0x11
	exit

	.globl _ov1_func2
_ov1_func2:
	jpl	i [.word _ov1_func ]      # intra-overlay call -- must thunk
	saa	0x22
	exit
