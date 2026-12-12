#
# t_ovgrp_data_ov.s -- overlay .o with both text and data.
#
# Verifies that data from overlay .o files is merged into the
# shared data segment (not placed in the overlay window).
#
	.text
	.globl _ov_with_data
_ov_with_data:
	saa	0x66
	exit

	.data
	.globl _ov_data_val
_ov_data_val:
	.word	0x1234
