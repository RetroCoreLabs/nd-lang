#
# t_ovgrp_big_base.s -- deliberately oversized BASE file.
#
# Fills >040000 words with `.space` to force BASE + any thunks to
# overflow the overlay window start.  Expected to trigger the
# "BASE + thunks overflows overlay window" error when linked with
# --overlay-group.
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
	.space	040000      # 040000 words of zero text = 16K words
