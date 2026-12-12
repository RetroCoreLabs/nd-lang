#
# t_thunk_preserve_ov2.s -- Overlay group 2 functions.
#
	.text
	.globl _ov2_func
_ov2_func:
	saa	0x21
	exit

	.globl _ov2_func3
_ov2_func3:
	saa	0x23
	exit
