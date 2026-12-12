#
# t_ovgrp_big_base.s -- deliberately oversized BASE file.
#
# Fills >0120000 words with `.space` to force BASE + any thunks to
# overflow the overlay window start (OVBASE = 0130000).  Expected to
# trigger the "BASE + thunks overflows overlay window" error when
# linked with --overlay-group and -T 010000.
#
	.text
	.globl start
start:
	exit
	.globl _ovhndlr
_ovhndlr:
	exit
	.globl _ov1_func
	# Not defined here -- the overlay provides it.  But we need a
	# reference so a thunk is allocated.
big_pad:
	.space	0120000     # 0120000 words = 40960 words (fills to OVBASE)
