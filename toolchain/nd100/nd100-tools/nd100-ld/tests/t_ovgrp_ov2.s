#
# t_ovgrp_ov2.s -- overlay-group 2 functions.
#
# One TEXT|EXT function that calls BOTH into overlay 1 AND back into
# BASE.  Used to verify:
#   - cross-overlay call (_ov1_func) resolves to BASE thunk
#   - overlay -> BASE call (_base_helper) resolves directly (no thunk)
#
	.text
	.globl _ov2_func
_ov2_func:
	jpl	i [.word _ov1_func ]       # OV2 -> OV1, via thunk
	jpl	i [.word _base_helper ]    # OV2 -> BASE, direct
	saa	0x33
	exit
