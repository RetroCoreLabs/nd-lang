#
# t_thunk_preserve_ov1.s -- Overlay group 1 functions.
#
	.text
	.globl _ov1_func
_ov1_func:
	saa	0x11
	exit

	.globl _ov1_func2
_ov1_func2:
	saa	0x12
	exit
